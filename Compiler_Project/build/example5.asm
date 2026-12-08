global _start

_start:
    call main
    mov rdi, rax
    mov rax, 60
    syscall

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

