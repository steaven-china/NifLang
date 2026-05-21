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
    lea rax, [rip + .str1]
    push rax
    pop rdi
    mov eax, 0
    call printf
    mov rax, 100000000
    mov [rbp-40], rax
    mov r12, rax
    mov rax, 0x0
    mov [rbp-48], rax
    movq xmm8, rax
    mov rax, 0x3ff0000000000000
    mov [rbp-56], rax
    movq xmm9, rax
    mov rax, 0
    mov [rbp-64], rax
    mov r13, rax
.L1:
    mov rax, [rbp-40]
    push rax
    mov rax, [rbp-64]
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    test rax, rax
    jz .L2
    mov rax, 0x3ff0000000000000
    movq xmm14, rax
    mov rax, r13
    cvtsi2sd xmm15, rax
    mov rax, 0x4000000000000000
    movq xmm0, rax
    mulsd xmm0, xmm15
    movq rax, xmm0
    movq xmm0, rax
    addsd xmm0, xmm14
    movq rax, xmm0
    movq xmm13, rax
    movq rax, xmm9
    movq xmm0, rax
    divsd xmm0, xmm13
    movq rax, xmm0
    movq xmm12, rax
    movq rax, xmm8
    movq xmm0, rax
    addsd xmm0, xmm12
    movq rax, xmm0
    mov [rbp-48], rax
    movq xmm8, rax
    mov rax, 0x3ff0000000000000
    movq xmm0, rax
    mov rax, 0x8000000000000000
    movq xmm1, rax
    xorpd xmm0, xmm1
    movq rax, xmm0
    movq xmm12, rax
    movq rax, xmm9
    movq xmm0, rax
    mulsd xmm0, xmm12
    movq rax, xmm0
    mov [rbp-56], rax
    movq xmm9, rax
    mov rax, 1
    push rax
    mov rax, r13
    pop rbx
    add rax, rbx
    mov [rbp-64], rax
    mov r13, rax
    jmp .L1
.L2:
    movsd [rbp-48], xmm8
    movsd [rbp-56], xmm9
    mov rax, r12
    push rax
    mov rax, [rbp-48]
    movq xmm12, rax
    mov rax, 0x4010000000000000
    movq xmm0, rax
    mulsd xmm0, xmm12
    movq rax, xmm0
    push rax
    lea rax, [rip + .str2]
    push rax
    pop rdi
    pop rax
    movq xmm0, rax
    pop rsi
    mov eax, 1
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
.str1: .asciz "\n"
.str2: .asciz "pi = %.10f (%d terms)\n"
.section .text
