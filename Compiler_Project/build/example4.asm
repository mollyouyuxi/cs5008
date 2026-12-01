global _start

_start:
    call main
    mov rdi, rax
    mov rax, 60
    syscall

main:
    push rbp
    mov rbp, rsp
    sub rsp, 16
    push 1
    pop rax
    mov [rbp - 8], rax
    push qword [rbp - 8]
    push 5
    pop rcx
    pop rax
    add rax, rcx
    push rax
    pop rax
    mov [rbp - 16], rax
    push qword [rbp - 16]
    push 2
    pop rcx
    pop rax
    imul rcx
    push rax
    pop rax
    mov [rbp - 8], rax
    push qword [rbp - 8]
    push 3
    pop rcx
    pop rax
    imul rcx
    push rax
    pop rax
    mov [rbp - 16], rax
    push qword [rbp - 8]
    push qword [rbp - 16]
    pop rcx
    pop rax
    add rax, rcx
    push rax
    push 6
    pop rcx
    pop rax
    sub rax, rcx
    push rax
    pop rax
    mov rsp, rbp
    pop rbp
    ret

