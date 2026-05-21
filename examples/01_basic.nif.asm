# Niflang v0.7 → x64
.intel_syntax noprefix
.section .text

.global main
main:
    push rbp
    mov rbp, rsp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1024
    mov rax, 42
    mov [rbp-40], rax
    mov r12, rax
    mov rax, 10
    push rax
    mov rax, 2
    push rax
    mov rax, r12
    pop rbx
    imul rax, rbx
    pop rbx
    add rax, rbx
    mov [rbp-48], rax
    mov r13, rax
    mov rax, r13
    push rax
    mov rax, r12
    push rax
    lea rax, [rip + .str1]
    push rax
    pop rdi
    pop rsi
    pop rdx
    mov eax, 0
    call printf
    mov rax, r13
    push rax
    mov rax, r12
    pop rbx
    add rax, rbx
    push rax
    lea rax, [rip + .str2]
    push rax
    pop rdi
    pop rsi
    mov eax, 0
    call printf
    mov rax, 0
    add rsp, 1024
    pop r15
    pop r14
    pop r13
    pop r12
    leave
    ret
.section .rodata
.str1: .asciz "x = %d, y = %d\n"
.str2: .asciz "sum = %d\n"
.section .text
