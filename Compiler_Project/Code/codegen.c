#include <stdint.h>
void generate_preamble(FILE *out_file)
{
	fprintf(out_file, "global _start\n");
	fprintf(out_file, "\n");
	fprintf(out_file, "_start:\n");
	fprintf(out_file, "    call main\n");
	fprintf(out_file, "    mov rdi, rax\n");
	fprintf(out_file, "    mov rax, 60\n");
	fprintf(out_file, "    syscall\n");
	fprintf(out_file, "\n");
}

bool generate_asm_for_expr(AST_Node *expr_node, FILE *out_file){
    if(expr_node == NULL || expr_node->kind != AST_INTEGER){
        printf("Error: Unsupported expression kind.\n");
        return false;
    }
    long expr = expr_node->int_value;
    fprintf(out_file, "mov rax, %ld\n", expr);
    return true;

}

bool generate_asm_for_fn(AST_Node *fn_node, FILE *out_file)
{
    if(fn_node == NULL || fn_node->kind != AST_FN){
        printf("Error: Node is not a function kind");
        return false;
    }
    String fn_name = fn_node->fn.name;
    fprintf(out_file, "%.*s:\n", Print_String(fn_name));
    AST_Node *stmt = fn_node->fn.body.head;
    while (stmt != NULL){
        if(stmt->kind == AST_RETURN){
            bool expr_gen_result = generate_asm_for_expr(stmt->return_expr, out_file);
            if(expr_gen_result == false) return false;
            fprintf(out_file, "ret\n");
        }else{
            printf("Unsupported statement kind\n");
            return false;
        }  
    
        stmt = stmt->next;
    }
    

	return true;
}



typedef struct ASM_State {
    // Save the stack depth expected at each label
    long string_index;
    long *label_depths;
    long stack_depth;
    long call_cleanup_bytes;
    bool args_pending;
} ASM_State;

bool generate_asm_for_sm_instr(SM_Instr instr, FILE *out_file, ASM_State *state)
{
    const char *arg_registers[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
    if(state->args_pending && instr.kind != SM_CALL){
        fprintf(stderr, "ERROR: Expected CALL after ARGS.\n");
        return false;
    }
    switch(instr.kind){
        case SM_FN:
            fprintf(out_file, "%.*s:\n", Print_String(instr.fn_name));
            fprintf(out_file, "    push rbp\n    mov rbp, rsp\n");
            state->stack_depth = 0;
            // Round the frame size up to a multiple of 16 bytes.
            long frame_bytes = ((8L * instr.local_var_count + 15) / 16) * 16;
            fprintf(out_file, "    sub rsp, %ld\n", frame_bytes);
            for(long i = 0; i < instr.param_count; i++){
                if(i < 6){
                    fprintf(out_file, "    mov [rbp - %ld], %s\n", 8 * (i + 1), arg_registers[i]);
                }else{
                    fprintf(out_file, "    mov rax, [rbp + %ld]\n", 16 + 8 * (i - 6));
                    fprintf(out_file, "    mov [rbp - %ld], rax\n", 8 * (i + 1));
                }
            }
            break;
        case SM_END_FN:
            // A function without an explicit return must not fall into the next function.
            fprintf(out_file, "    xor eax, eax\n    mov rsp, rbp\n    pop rbp\n    ret\n\n");
            state->stack_depth = 0;
            break;
        case SM_LOAD_LOCAL:
            state->stack_depth++;
            fprintf(out_file, "    push qword [rbp - %ld]\n", 8L * (instr.var_slot + 1));
            break;
        case SM_STORE_LOCAL:
            state->stack_depth--;
            fprintf(out_file, "    pop rax\n    mov [rbp - %ld], rax\n",
                    8L * (instr.var_slot + 1));
            break;
        case SM_PUSH_STRING:
            fprintf(out_file, "    lea rax, [rel data.str%ld]\n    push rax\n", state->string_index++);
            state->stack_depth++;
            break;
        case SM_PUSH:
            state->stack_depth++;
            if(instr.int_value >= INT32_MIN && instr.int_value <= INT32_MAX){
                fprintf(out_file, "    push %ld\n", instr.int_value);
            }else{
                // x86-64 push immediates are limited to signed 32-bit values.
                fprintf(out_file, "    mov rax, %ld\n    push rax\n", instr.int_value);
            }
            break;
        case SM_RETURN:
            state->stack_depth = 0;
            fprintf(out_file, "    pop rax\n    mov rsp, rbp\n    pop rbp\n    ret\n");
            break;
        // Restore the depth from the branch that reaches this label
        case SM_LABEL:
            if(state->label_depths[instr.label_id] >= 0){
                state->stack_depth = state->label_depths[instr.label_id];
            }else{
                state->label_depths[instr.label_id] = state->stack_depth;
            }
            fprintf(out_file, ".L%ld:\n", instr.label_id);
            break;
        // Save the current depth before the unconditional jump
        case SM_JUMP:
            state->label_depths[instr.label_id] = state->stack_depth;
            fprintf(out_file, "    jmp .L%ld\n", instr.label_id);
            break;
        // Pop the condition and jump if its value is zero
        case SM_JUMP_IF_FALSE:
            state->stack_depth--;
            state->label_depths[instr.label_id] = state->stack_depth;
            fprintf(out_file, "    pop rax\n    test rax, rax\n    jz .L%ld\n", instr.label_id);
            break;
        // These comparisons leave one boolean value on the stack
        case SM_EQUAL:
        case SM_NOT_EQUAL:
        case SM_LESS_THAN:
        case SM_LESS_THAN_OR_EQUAL:
        case SM_GREATER_THAN:
        case SM_GREATER_THAN_OR_EQUAL: {
            // Choose the signed comparison instruction
            const char *op = instr.kind == SM_EQUAL ? "sete" :
                             instr.kind == SM_NOT_EQUAL ? "setne" :
                             instr.kind == SM_LESS_THAN ? "setl" :
                             instr.kind == SM_LESS_THAN_OR_EQUAL ? "setle" :
                             instr.kind == SM_GREATER_THAN ? "setg" : "setge";
            state->stack_depth--;
            // Pop right first, then compare left with right
            fprintf(out_file, "    pop rcx\n    pop rax\n    cmp rax, rcx\n");
            // Extend the 0 or 1 in al before pushing the result
            fprintf(out_file, "    %s al\n    movzx rax, al\n    push rax\n", op);
            break;
        }
        case SM_ARGS: {
            long count = instr.arg_count;
            if(count < 0 || count > state->stack_depth){
                fprintf(stderr, "ERROR: Invalid argument stack depth.\n");
                return false;
            }
            long stack_args = count > 6 ? count - 6 : 0;
            long padding = ((state->stack_depth + stack_args) % 2) * 8;
            // Keep evaluated arguments in place while building the ABI call area.
            fprintf(out_file, "    mov r11, rsp\n");
            for(long i = 0; i < count && i < 6; i++){
                fprintf(out_file, "    mov %s, [r11 + %ld]\n", arg_registers[i], 8 * (count - 1 - i));
            }
            if(padding) fprintf(out_file, "    sub rsp, %ld\n", padding);
            // Argument 7 must be closest to the return address.
            for(long i = count; i > 6; i--){
                fprintf(out_file, "    push qword [r11 + %ld]\n", 8 * (count - i));
            }
            state->call_cleanup_bytes = 8 * (count + stack_args) + padding;
            state->stack_depth -= count;
            state->args_pending = true;
            break;
        }
        case SM_CALL:
            if(!state->args_pending){
                fprintf(stderr, "ERROR: CALL requires ARGS.\n");
                return false;
            }
            fprintf(out_file, "    call %.*s\n", Print_String(instr.fn_name));
            if(state->call_cleanup_bytes){
                fprintf(out_file, "    add rsp, %ld\n", state->call_cleanup_bytes);
            }
            fprintf(out_file, "    push rax\n");
            state->stack_depth++;
            state->args_pending = false;
            state->call_cleanup_bytes = 0;
            break;
        case SM_DROP:
            fprintf(out_file, "    add rsp, 8\n");
            state->stack_depth--;
            break;
        case SM_ADD:
        case SM_SUB:
        case SM_MUL:
        case SM_DIV:
        case SM_MOD:
            state->stack_depth--;
            // The right operand is on top of the stack.
            fprintf(out_file, "    pop rcx\n    pop rax\n");
            switch(instr.kind){
                case SM_ADD:
                    fprintf(out_file, "    add rax, rcx\n");
                    break;
                case SM_SUB:
                    fprintf(out_file, "    sub rax, rcx\n");
                    break;
                case SM_MUL:
                    fprintf(out_file, "    imul rcx\n");
                    break;
                case SM_DIV:
                case SM_MOD:
                    // Sign-extend rax into rdx:rax before signed division.
                    fprintf(out_file, "    cqo\n    idiv rcx\n");
                    if(instr.kind == SM_MOD){
                        fprintf(out_file, "    mov rax, rdx\n");
                    }
                    break;
                default:
                    break;
            }
            fprintf(out_file, "    push rax\n");
            break;
        default:
            fprintf(stderr, "ERROR: Unsupported stack-machine instruction %d.\n",
                    instr.kind);
            return false;
    }
    return ferror(out_file) == 0;
}

// Each string starts with its length followed by the actual bytes.
void generate_string_data(SM_Instr_List program, FILE *out_file){
    long index = 0;
    fprintf(out_file, "section .data\ndata.newline: db 10\n");
    for(long i = 0; i < program.count; i++){
        if(program.items[i].kind != SM_PUSH_STRING) continue;
        String str = program.items[i].string_value;
        fprintf(out_file, "\ndata.str%ld:\n    dq %ld\n", index++, str.length);
        // Group printable characters together. Keep other bytes as numbers.
        bool quoted = false;
        for(long j = 0; j < str.length; j++){
            unsigned char ch = str.data[j];
            if(ch >= 32 && ch <= 126 && ch != '"'){
                if(!quoted) fprintf(out_file, "    db \"");
                quoted = true;
                fputc(ch, out_file);
            }else{
                if(quoted) fprintf(out_file, "\"\n");
                quoted = false;
                fprintf(out_file, "    db %u\n", (unsigned int)ch);
            }
        }
        if(quoted) fprintf(out_file, "\"\n");
    }
}

void generate_print_functions(FILE *out_file){
    fprintf(out_file,
        "print:\n"
        "    mov rdx, [rdi]\n"
        "    lea rsi, [rdi + 8]\n"
        "    jmp runtime.write_stdout\n\n"
        "print_nl:\n"
        "    lea rsi, [rel data.newline]\n"
        "    mov edx, 1\n"
        "    jmp runtime.write_stdout\n\n");

    // Save the digits backwards, starting with the ones place.
    fprintf(out_file,
        "print_int:\n"
        "    sub rsp, 40\n"
        "    lea rsi, [rsp + 32]\n"
        "    mov rax, rdi\n"
        "    mov ecx, 10\n"
        "    test rax, rax\n"
        "    jns .digits\n"
        "    neg rax\n"
        ".digits:\n"
        "    xor edx, edx\n"
        "    div rcx\n"
        "    add dl, 48\n"
        "    dec rsi\n"
        "    mov [rsi], dl\n"
        "    test rax, rax\n"
        "    jnz .digits\n"
        "    test rdi, rdi\n"
        "    jns .ready\n"
        "    dec rsi\n"
        "    mov byte [rsi], 45\n"
        ".ready:\n"
        "    lea rdx, [rsp + 32]\n"
        "    sub rdx, rsi\n"
        "    call runtime.write_stdout\n"
        "    add rsp, 40\n"
        "    ret\n\n");

    // Linux write uses rsi for the buffer and rdx for its size.
    fprintf(out_file,
        "runtime.write_stdout:\n"
        "    mov edi, 1\n"
        ".more:\n"
        "    mov eax, 1\n"
        "    syscall\n"
        "    cmp rax, -4\n"
        "    je .more\n"
        "    test rax, rax\n"
        "    jle .done\n"
        "    add rsi, rax\n"
        "    sub rdx, rax\n"
        "    jnz .more\n"
        ".done:\n"
        "    ret\n\n");
}

bool generate_asm(SM_Instr_List sm_program, FILE *out_file)
{
    if(out_file == NULL || sm_program.items == NULL || sm_program.count <= 0){
        fprintf(stderr, "ERROR: Expected stack-machine instructions and an output file.\n");
        return false;
    }

    generate_string_data(sm_program, out_file);
    fprintf(out_file, "\nsection .text\n");
    generate_preamble(out_file);
    generate_print_functions(out_file);
    ASM_State state = {0};
    if(sm_program.next_label_id > 0){
        state.label_depths = malloc(sm_program.next_label_id * sizeof(long));
        if(state.label_depths == NULL) return false;
        // A depth of -1 means this label has not been reached yet
        for(long i = 0; i < sm_program.next_label_id; i++) state.label_depths[i] = -1;
    }

    for(long i = 0; i < sm_program.count; i++){
        if(!generate_asm_for_sm_instr(sm_program.items[i], out_file, &state)){
            free(state.label_depths);
            return false;
        }
    }
	
    // Release the label information after generating the program
    free(state.label_depths);
	return ferror(out_file) == 0;
}
