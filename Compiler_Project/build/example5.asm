section .data
data.newline: db 10

section .text
global _start

_start:
    call main
    mov rdi, rax
    mov rax, 60
    syscall

print:
    mov rdx, [rdi]
    lea rsi, [rdi + 8]
    jmp runtime.write_stdout

print_nl:
    lea rsi, [rel data.newline]
    mov edx, 1
    jmp runtime.write_stdout

print_int:
    sub rsp, 40
    lea rsi, [rsp + 32]
    mov rax, rdi
    mov ecx, 10
    test rax, rax
    jns .digits
    neg rax
.digits:
    xor edx, edx
    div rcx
    add dl, 48
    dec rsi
    mov [rsi], dl
    test rax, rax
    jnz .digits
    test rdi, rdi
    jns .ready
    dec rsi
    mov byte [rsi], 45
.ready:
    lea rdx, [rsp + 32]
    sub rdx, rsi
    call runtime.write_stdout
    add rsp, 40
    ret

runtime.write_stdout:
    mov edi, 1
.more:
    mov eax, 1
    syscall
    cmp rax, -4
    je .more
    test rax, rax
    jle .done
    add rsi, rax
    sub rdx, rax
    jnz .more
.done:
    ret

square:
    push rbp
    mov rbp, rsp
    sub rsp, 16
    mov [rbp - 8], rdi
    push qword [rbp - 8]
    push qword [rbp - 8]
    pop rcx
    pop rax
    imul rcx
    push rax
    pop rax
    mov rsp, rbp
    pop rbp
    ret
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

len_sq:
    push rbp
    mov rbp, rsp
    sub rsp, 16
    mov [rbp - 8], rdi
    mov [rbp - 16], rsi
    push qword [rbp - 8]
    mov r11, rsp
    mov rdi, [r11 + 0]
    sub rsp, 8
    call square
    add rsp, 16
    push rax
    push qword [rbp - 16]
    mov r11, rsp
    mov rdi, [r11 + 0]
    call square
    add rsp, 8
    push rax
    pop rcx
    pop rax
    add rax, rcx
    push rax
    pop rax
    mov rsp, rbp
    pop rbp
    ret
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

main:
    push rbp
    mov rbp, rsp
    sub rsp, 0
    push 3
    push 4
    mov r11, rsp
    mov rdi, [r11 + 8]
    mov rsi, [r11 + 0]
    call len_sq
    add rsp, 16
    push rax
    pop rax
    mov rsp, rbp
    pop rbp
    ret
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

