# Niflang -> x64
.intel_syntax noprefix
.section .text

.global main
main:
    push rbp
    mov rbp, rsp
    sub rsp, 256
    mov rax, 100000000
    mov [rbp-24], rax
    mov rax, 0x0
    mov [rbp-32], rax
    mov rax, 0x3ff0000000000000
    mov [rbp-40], rax
    mov rax, 0
    mov [rbp-48], rax
.L1:
    mov rax, [rbp-24]
    push rax
    mov rax, [rbp-48]
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    # BIN_EXIT sp=0
    test rax, rax
    jz .L2
    mov rax, 0x3ff0000000000000
    push rax
    mov rax, [rbp-48]
    push rax
    mov rax, 0x4000000000000000
    pop rbx
    movq xmm0, rax
    cvtsi2sd xmm1, rbx
    mulsd xmm0, xmm1
    movq rax, xmm0
    # BIN_EXIT sp=0
    pop rbx
    movq xmm0, rax
    movq xmm1, rbx
    addsd xmm0, xmm1
    movq rax, xmm0
    # BIN_EXIT sp=0
    push rax
    mov rax, [rbp-40]
    pop rbx
    movq xmm0, rax
    movq xmm1, rbx
    divsd xmm0, xmm1
    movq rax, xmm0
    # BIN_EXIT sp=0
    push rax
    mov rax, [rbp-32]
    pop rbx
    movq xmm0, rax
    movq xmm1, rbx
    addsd xmm0, xmm1
    movq rax, xmm0
    # BIN_EXIT sp=0
    mov [rbp-32], rax
    mov rax, 0x3ff0000000000000
    movq xmm0, rax
    mov rax, 0x8000000000000000
    movq xmm1, rax
    xorpd xmm0, xmm1
    movq rax, xmm0
    push rax
    mov rax, [rbp-40]
    pop rbx
    movq xmm0, rax
    movq xmm1, rbx
    mulsd xmm0, xmm1
    movq rax, xmm0
    # BIN_EXIT sp=0
    mov [rbp-40], rax
    mov rax, 1
    push rax
    mov rax, [rbp-48]
    pop rbx
    add rax, rbx
    # BIN_EXIT sp=0
    mov [rbp-48], rax
    jmp .L1
.L2:
    lea rax, [rip + .str1]
    mov rdi, rax
    mov rax, [rbp-32]
    push rax
    mov rax, 0x4010000000000000
    pop rbx
    movq xmm0, rax
    movq xmm1, rbx
    mulsd xmm0, xmm1
    movq rax, xmm0
    # BIN_EXIT sp=0
    movq xmm0, rax
    mov rax, [rbp-24]
    mov rsi, rax
    mov eax, 1
    call printf
    mov rax, 0
    leave
    ret
.section .rodata
.str1: .asciz "pi = %.10f (%d terms)\n"
.section .text
