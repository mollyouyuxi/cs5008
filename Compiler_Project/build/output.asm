section .data
data.newline: db 10

data.str0:
    dq 14
    db "The answer is "

data.str1:
    dq 21
    db "What is the question?"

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

main:
    push rbp
    mov rbp, rsp
    sub rsp, 0
    lea rax, [rel data.str0]
    push rax
    mov r11, rsp
    mov rdi, [r11 + 0]
    sub rsp, 8
    call print
    add rsp, 16
    push rax
    add rsp, 8
    push 42
    mov r11, rsp
    mov rdi, [r11 + 0]
    sub rsp, 8
    call print_int
    add rsp, 16
    push rax
    add rsp, 8
    mov r11, rsp
    call print_nl
    push rax
    add rsp, 8
    lea rax, [rel data.str1]
    push rax
    mov r11, rsp
    mov rdi, [r11 + 0]
    sub rsp, 8
    call print
    add rsp, 16
    push rax
    add rsp, 8
    mov r11, rsp
    call print_nl
    push rax
    add rsp, 8
    push 0
    pop rax
    mov rsp, rbp
    pop rbp
    ret
    xor eax, eax
    mov rsp, rbp
    pop rbp
    ret

