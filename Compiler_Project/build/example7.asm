global _start

_start:
    call main
    mov rdi, rax
    mov rax, 60
    syscall

fib:
    push rbp
    mov rbp, rsp
    sub rsp, 16
    mov [rbp - 8], rdi
    push qword [rbp - 8]
    push 1
    pop rcx
    pop rax
    cmp rax, rcx
    setle al
    movzx rax, al
    push rax
    pop rax
    test rax, rax
    jz .L0
    push qword [rbp - 8]
    pop rax
    mov rsp, rbp
    pop rbp
    ret
.L0:
    push qword [rbp - 8]
    push 1
    pop rcx
    pop rax
    sub rax, rcx
    push rax
    mov r11, rsp
    mov rdi, [r11 + 0]
    sub rsp, 8
    call fib
    add rsp, 16
    push rax
    push qword [rbp - 8]
    push 2
    pop rcx
    pop rax
    sub rax, rcx
    push rax
    mov r11, rsp
    mov rdi, [r11 + 0]
    call fib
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
    sub rsp, 16
    push 0
    pop rax
    mov [rbp - 8], rax
    push 0
    pop rax
    mov [rbp - 16], rax
.L1:
    push qword [rbp - 16]
    push 10
    pop rcx
    pop rax
    cmp rax, rcx
    setl al
    movzx rax, al
    push rax
    pop rax
    test rax, rax
    jz .L2
    push qword [rbp - 8]
    push qword [rbp - 16]
    mov r11, rsp
    mov rdi, [r11 + 0]
    call fib
    add rsp, 8
    push rax
    pop rcx
    pop rax
    add rax, rcx
    push rax
    pop rax
    mov [rbp - 8], rax
    push qword [rbp - 16]
    push 1
    pop rcx
    pop rax
    add rax, rcx
    push rax
    pop rax
    mov [rbp - 16], rax
    jmp .L1
.L2:
    push qword [rbp - 8]
    pop rax
    mov rsp, rbp
    pop rbp
    ret
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

