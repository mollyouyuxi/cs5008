section .data
data.newline: db 10

data.str0:
    dq 13
    db "Hello, World!"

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
    sub rsp, 32
    lea rax, [rel data.str0]
    push rax
    pop rax
    mov [rbp - 8], rax
    push 0
    pop rax
    mov [rbp - 16], rax
    push 0
    pop rax
    mov [rbp - 24], rax
.L1:
    push qword [rbp - 24]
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
    push qword [rbp - 16]
    push qword [rbp - 24]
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
    mov [rbp - 16], rax
    push qword [rbp - 24]
    push 1
    pop rcx
    pop rax
    add rax, rcx
    push rax
    pop rax
    mov [rbp - 24], rax
    jmp .L1
.L2:
    push qword [rbp - 16]
    pop rax
    mov rsp, rbp
    pop rbp
    ret
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

