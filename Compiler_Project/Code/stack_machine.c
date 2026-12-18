typedef enum SM_Kind{
    SM_FN,
    SM_END_FN,
    SM_RETURN,
    SM_PUSH,
    SM_PUSH_STRING,
    SM_LOAD_LOCAL,  // Push the value stored in a local slot.
    SM_STORE_LOCAL, // Pop a value into a local slot.
    SM_ADD,
    SM_SUB,
    SM_MUL,
    SM_DIV,
    SM_MOD,
    SM_EQUAL,
    SM_NOT_EQUAL,
    SM_LESS_THAN,
    SM_LESS_THAN_OR_EQUAL,
    SM_GREATER_THAN,
    SM_GREATER_THAN_OR_EQUAL,
    SM_LABEL,
    SM_JUMP,
    SM_JUMP_IF_FALSE,
    SM_ARGS,
    SM_CALL,
    SM_DROP
}SM_Kind;

typedef struct SM_Instr{
    SM_Kind kind;
    int local_var_count; // Used by SM_FN to reserve local storage.
    long param_count; // Function parameter count.

    union{
    String fn_name;
    long int_value;
    String string_value;
    int var_slot;
    long arg_count;
    long label_id;
    };

}SM_Instr;

typedef struct SM_Instr_List{
    // Give each label a different number, including nested statements
    long next_label_id;
    SM_Instr *items;
    long count;
    long capacity;
}SM_Instr_List;

void SM_Instr_Append(SM_Instr_List *list, SM_Instr sm_instr){
    if (list->capacity <= list->count){
        if(list->capacity == 0){
            list->capacity = 16;
        } else{
            list->capacity *= 2;
        }    

        SM_Instr *new_items = realloc(list->items, list->capacity*sizeof(sm_instr));

        if(new_items == NULL){
            fprintf(stderr, "Error: Failed to allocate memory for instruction.\n");
            exit(1);
        }
        
    list->items = new_items;
    }

    list->items[list->count] = sm_instr;
    list->count++; 
}

void Print_SM_Instr(SM_Instr sm_instr){
    switch(sm_instr.kind){
        case SM_FN:
            printf("BEGIN_FN %.*s\n", Print_String(sm_instr.fn_name));
            printf("LOCALS %d\n", sm_instr.local_var_count);
            printf("PARAMS %ld\n", sm_instr.param_count);
            break;
        case SM_END_FN:
            printf("END_FN %.*s\n", Print_String(sm_instr.fn_name));
            break;
        case SM_RETURN:
            printf("RET\n");
            break;
        case SM_PUSH_STRING:
            printf("PUSH_STRING \"%.*s\"\n", Print_String(sm_instr.string_value));
            break;
        case SM_PUSH:
            printf("PUSH %ld\n", sm_instr.int_value);
            break;
        case SM_ADD:
            printf("ADD\n");
            break;
        case SM_LOAD_LOCAL:
            printf("LOAD %d\n", sm_instr.var_slot + 1);
            break;
        case SM_STORE_LOCAL:
            printf("STORE %d\n", sm_instr.var_slot + 1);
            break;
        case SM_SUB:
            printf("SUB\n");
            break;
        case SM_MUL:
            printf("MUL\n");
            break;
        case SM_DIV:
            printf("DIV\n");
            break;
        case SM_MOD:
            printf("MOD\n");
            break;
        case SM_EQUAL:
            printf("EQUAL\n");
            break;
        case SM_NOT_EQUAL:
            printf("NOT_EQUAL\n");
            break;
        case SM_LESS_THAN:
            printf("LESS_THAN\n");
            break;
        case SM_LESS_THAN_OR_EQUAL:
            printf("LESS_THAN_OR_EQUAL\n");
            break;
        case SM_GREATER_THAN:
            printf("GREATER_THAN\n");
            break;
        case SM_GREATER_THAN_OR_EQUAL:
            printf("GREATER_THAN_OR_EQUAL\n");
            break;
        case SM_LABEL:
            printf("LABEL L%ld\n", sm_instr.label_id);
            break;
        case SM_JUMP:
            printf("JUMP L%ld\n", sm_instr.label_id);
            break;
        case SM_JUMP_IF_FALSE:
            printf("JUMP_IF_FALSE L%ld\n", sm_instr.label_id);
            break;
        case SM_ARGS:
            printf("ARGS %ld\n", sm_instr.arg_count);
            break;
        case SM_CALL:
            printf("CALL %.*s\n", Print_String(sm_instr.fn_name));
            break;
        case SM_DROP:
            printf("DROP\n");
            break;
        default:
            fprintf(stderr, "Error: Unknown stack-machine instruction kind %d.\n",
                    sm_instr.kind);
            break;
    }
}

void Print_SM_Instr_List(SM_Instr_List *sm_list){
    for(long i = 0; i < sm_list->count; i++){
        Print_SM_Instr(sm_list->items[i]);
    }
}


// Constructors create instruction records; they do not append or execute them.
SM_Instr Make_SM_Push(long int_value){
    SM_Instr result = {
        .kind = SM_PUSH,
        .int_value = int_value,
    };
    return result;
}

// The name borrows its storage, just like the function name in the AST.
SM_Instr Make_SM_Fn(String fn_name, int local_var_count, long param_count){
    SM_Instr result = {
        .kind = SM_FN,
        .fn_name = fn_name,
        .local_var_count = local_var_count,
        .param_count = param_count,
    };
    return result;
}

SM_Instr Make_SM_Load_Local(int var_slot){
    return (SM_Instr){.kind = SM_LOAD_LOCAL, .var_slot = var_slot};
}

SM_Instr Make_SM_Store_Local(int var_slot){
    return (SM_Instr){.kind = SM_STORE_LOCAL, .var_slot = var_slot};
}

SM_Instr Make_SM_End_Fn(String fn_name){
    SM_Instr result = {
        .kind = SM_END_FN,
        .fn_name = fn_name,
    };
    return result;
}

SM_Instr Make_SM_Return(void){
    SM_Instr result = {
        .kind = SM_RETURN,
    };
    return result;
}

SM_Instr Make_SM_Add(void){
    SM_Instr result = {
        .kind = SM_ADD,
    }; 
    return result;
}

SM_Instr Make_SM_Sub(void){
    SM_Instr result = {
        .kind = SM_SUB,
    };
    return result;
}

SM_Instr Make_SM_Mul(void){
    SM_Instr result = {
        .kind = SM_MUL,
    };
    return result;
}

SM_Instr Make_SM_Div(void){
    SM_Instr result = {
        .kind = SM_DIV,
    };
    return result;
}

SM_Instr Make_SM_Mod(void){
    SM_Instr result = {
        .kind = SM_MOD,
    };
    return result;
}

SM_Instr Make_SM_Equal(void){
    return (SM_Instr){.kind = SM_EQUAL};
}

SM_Instr Make_SM_Not_Equal(void){
    return (SM_Instr){.kind = SM_NOT_EQUAL};
}

SM_Instr Make_SM_Less_Than(void){
    return (SM_Instr){.kind = SM_LESS_THAN};
}

SM_Instr Make_SM_Less_Than_Or_Equal(void){
    return (SM_Instr){.kind = SM_LESS_THAN_OR_EQUAL};
}

SM_Instr Make_SM_Greater_Than(void){
    return (SM_Instr){.kind = SM_GREATER_THAN};
}

SM_Instr Make_SM_Greater_Than_Or_Equal(void){
    return (SM_Instr){.kind = SM_GREATER_THAN_OR_EQUAL};
}

SM_Instr Make_SM_Label(long label_id){
    return (SM_Instr){.kind = SM_LABEL, .label_id = label_id};
}

SM_Instr Make_SM_Jump(long label_id){
    return (SM_Instr){.kind = SM_JUMP, .label_id = label_id};
}

SM_Instr Make_SM_Jump_If_False(long label_id){
    return (SM_Instr){.kind = SM_JUMP_IF_FALSE, .label_id = label_id};
}

SM_Instr Make_SM_Args(long arg_count){
    return (SM_Instr){.kind = SM_ARGS, .arg_count = arg_count};
}

SM_Instr Make_SM_Call(String fn_name){
    return (SM_Instr){.kind = SM_CALL, .fn_name = fn_name};
}

SM_Instr Make_SM_Drop(void){
    return (SM_Instr){.kind = SM_DROP};
}

void Generate_SM_Expr(SM_Instr_List *list, AST_Node *expr){
    
    if(expr == NULL){
        fprintf(stderr, "Error: Expected a non-null expression.\n");
        exit(1);
    }
    // For an integer node, append the value in the instruction
    if(expr->kind == AST_INTEGER){
        SM_Instr_Append(list, Make_SM_Push(expr->int_value));
        return;
    }

    if(expr->kind == AST_STRING){
        SM_Instr_Append(list, (SM_Instr){.kind = SM_PUSH_STRING, .string_value = expr->string_value});
        return;
    }

    if(expr->kind == AST_IDENT){
        SM_Instr_Append(list, Make_SM_Load_Local(expr->ident.var_slot));
        return;
    }

    if(expr->kind == AST_CALL){
        for(AST_Node *arg = expr->call.args.head; arg != NULL; arg = arg->next){
            Generate_SM_Expr(list, arg);
        }
        SM_Instr_Append(list, Make_SM_Args(expr->call.args.count));
        SM_Instr_Append(list, Make_SM_Call(expr->call.name));
        return;
    }

    if(expr->kind != AST_BINOP){
        fprintf(stderr, "Error: Unsupported expression kind %d.\n", expr->kind);
        exit(1);
    }

    // Use jumps so the right side is only evaluated when needed
    if(expr->binop.operator == TOKEN_LOGICAL_AND || expr->binop.operator == TOKEN_LOGICAL_OR){
        // Save one label for the false branch and one for the end
        long branch = list->next_label_id++;
        long end = list->next_label_id++;
        Generate_SM_Expr(list, expr->binop.lhs);
        SM_Instr_Append(list, Make_SM_Jump_If_False(branch));
        // For OR, a true left side already gives the result
        if(expr->binop.operator == TOKEN_LOGICAL_OR){
            SM_Instr_Append(list, Make_SM_Push(1));
            SM_Instr_Append(list, Make_SM_Jump(end));
            // The left side is false, now check the right side
            SM_Instr_Append(list, Make_SM_Label(branch));
            Generate_SM_Expr(list, expr->binop.rhs);
            // Compare with zero to make the result either 0 or 1
            SM_Instr_Append(list, Make_SM_Push(0));
            SM_Instr_Append(list, Make_SM_Not_Equal());
        }else{
            Generate_SM_Expr(list, expr->binop.rhs);
            SM_Instr_Append(list, Make_SM_Push(0));
            SM_Instr_Append(list, Make_SM_Not_Equal());
            SM_Instr_Append(list, Make_SM_Jump(end));
            SM_Instr_Append(list, Make_SM_Label(branch));
            SM_Instr_Append(list, Make_SM_Push(0));
        }
        SM_Instr_Append(list, Make_SM_Label(end));
        return;
    }

    // If not integer node, generate the lhs and rhs subtree
    Generate_SM_Expr(list, expr->binop.lhs);

    Generate_SM_Expr(list, expr->binop.rhs);

    // Generate the operator
    SM_Instr instr;
    switch(expr->binop.operator){
        case TOKEN_PLUS: 
            instr = Make_SM_Add(); 
            break;
        case TOKEN_MINUS: 
            instr = Make_SM_Sub(); 
            break;
        case TOKEN_MULTIPLY: 
            instr = Make_SM_Mul(); 
            break;
        case TOKEN_DIVIDE: 
            instr = Make_SM_Div(); 
            break;
        case TOKEN_MODULO:  
            instr = Make_SM_Mod(); 
            break;
        case TOKEN_EQUAL:
            instr = Make_SM_Equal();
            break;
        case TOKEN_NOT_EQUAL:
            instr = Make_SM_Not_Equal();
            break;
        case TOKEN_LESS:
            instr = Make_SM_Less_Than();
            break;
        case TOKEN_LESS_EQUAL:
            instr = Make_SM_Less_Than_Or_Equal();
            break;
        case TOKEN_GREATER:
            instr = Make_SM_Greater_Than();
            break;
        case TOKEN_GREATER_EQUAL:
            instr = Make_SM_Greater_Than_Or_Equal();
            break;
        default:
            fprintf(stderr, "Error: Unsupported binary operator %d.\n",
                    expr->binop.operator);
            exit(1);
    }

    SM_Instr_Append(list, instr);
}

// Generate instructions for each statement, including nested bodies
void Generate_SM_Body(SM_Instr_List *list, AST_List body){
    for(AST_Node *stmt = body.head; stmt != NULL; stmt = stmt->next){
            switch(stmt->kind){
                case AST_LET:
                    // SM_FN reserves every slot, even without an initializer.
                    if(stmt->let.initializer != NULL){
                        Generate_SM_Expr(list, stmt->let.initializer);
                        SM_Instr_Append(list, Make_SM_Store_Local(stmt->let.var_slot));
                    }
                    break;
                case AST_SET:
                    Generate_SM_Expr(list, stmt->set.value);
                    SM_Instr_Append(list, Make_SM_Store_Local(stmt->set.var_slot));
                    break;
                case AST_RETURN:
                    Generate_SM_Expr(list, stmt->return_expr);
                    SM_Instr_Append(list, Make_SM_Return());
                    break;
                case AST_CALL_STMT:
                    Generate_SM_Expr(list, stmt->call_expr);
                    SM_Instr_Append(list, Make_SM_Drop());
                    break;
                // Skip the if body when the condition is false
                case AST_IF: {
                    long end = list->next_label_id++;
                    Generate_SM_Expr(list, stmt->if_stmt.cond);
                    SM_Instr_Append(list, Make_SM_Jump_If_False(end));
                    Generate_SM_Body(list, stmt->if_stmt.cond_Body);
                    SM_Instr_Append(list, Make_SM_Label(end));
                    break;
                }
                // Mark the start so the loop can check its condition again
                case AST_WHILE: {
                    long start = list->next_label_id++;
                    long end = list->next_label_id++;
                    SM_Instr_Append(list, Make_SM_Label(start));
                    Generate_SM_Expr(list, stmt->while_stmt.cond);
                    SM_Instr_Append(list, Make_SM_Jump_If_False(end));
                    Generate_SM_Body(list, stmt->while_stmt.cond_Body);
                    // After the body, jump back to the condition
                    SM_Instr_Append(list, Make_SM_Jump(start));
                    SM_Instr_Append(list, Make_SM_Label(end));
                    break;
                }
                default:
                    fprintf(stderr, "Error: Unsupported statement kind %d.\n", stmt->kind);
                    exit(1);
            }
    }
}

SM_Instr_List generate_Stack_Machine_Instr(AST_Node *ast){
    SM_Instr_List result = {
        .items = NULL,
        .count = 0,
        .capacity = 0,
    };

    if(ast == NULL || ast->kind != AST_PROGRAM){
        fprintf(stderr, "Error: Expected a non-null AST_PROGRAM root.\n");
        exit(1);
    }
    
    AST_Node *program = ast;

    AST_Node *fn = program->program.head;
    while(fn != NULL){
        if(fn->kind != AST_FN){
            printf("Expecting AST_FN kind node\n");
            exit(1);
        }
        
        SM_Instr_Append(&result, Make_SM_Fn(fn->fn.name, fn->fn.local_var_count,
                                         fn->fn.param.count));

        Generate_SM_Body(&result, fn->fn.body);

        SM_Instr_Append(&result, Make_SM_End_Fn(fn->fn.name));
        fn = fn->next;
    }


    return result;
}
