# Niflang v0.7 → x64
.intel_syntax noprefix
.section .text

.global _nif_is_alpha
_nif_is_alpha:
    push rbp
    mov rbp, rsp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1024
    mov [rbp-40], rdi
    mov rax, 97
    push rax
    mov rax, [rbp-40]
    pop rbx
    cmp rax, rbx
    setge al
    movzx rax, al
    test rax, rax
    jz .L1
    mov rax, 122
    push rax
    mov rax, [rbp-40]
    pop rbx
    cmp rax, rbx
    setle al
    movzx rax, al
    test rax, rax
    jz .L3
    mov rax, 1
    jmp .L4
.L3:
    mov rax, 0
.L4:
    jmp .L2
.L1:
    mov rax, 65
    push rax
    mov rax, [rbp-40]
    pop rbx
    cmp rax, rbx
    setge al
    movzx rax, al
    test rax, rax
    jz .L5
    mov rax, 90
    push rax
    mov rax, [rbp-40]
    pop rbx
    cmp rax, rbx
    setle al
    movzx rax, al
    test rax, rax
    jz .L7
    mov rax, 1
    jmp .L8
.L7:
    mov rax, 0
.L8:
    jmp .L6
.L5:
    mov rax, 95
    push rax
    mov rax, [rbp-40]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L9
    mov rax, 1
    jmp .L10
.L9:
    mov rax, 0
.L10:
.L6:
.L2:
    add rsp, 1024
    pop r15
    pop r14
    pop r13
    pop r12
    leave
    ret
.global _nif_is_digit
_nif_is_digit:
    push rbp
    mov rbp, rsp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1024
    mov [rbp-40], rdi
    mov rax, 48
    push rax
    mov rax, [rbp-40]
    pop rbx
    cmp rax, rbx
    setge al
    movzx rax, al
    test rax, rax
    jz .L11
    mov rax, 57
    push rax
    mov rax, [rbp-40]
    pop rbx
    cmp rax, rbx
    setle al
    movzx rax, al
    test rax, rax
    jz .L13
    mov rax, 1
    jmp .L14
.L13:
    mov rax, 0
.L14:
    jmp .L12
.L11:
    mov rax, 0
.L12:
    add rsp, 1024
    pop r15
    pop r14
    pop r13
    pop r12
    leave
    ret
.global _nif_is_alnum
_nif_is_alnum:
    push rbp
    mov rbp, rsp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1024
    mov [rbp-40], rdi
    mov rax, 1
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    xor rax, rax
    call _nif_is_alpha
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L15
    mov rax, 1
    jmp .L16
.L15:
    mov rax, [rbp-40]
    push rax
    pop rdi
    xor rax, rax
    call _nif_is_digit
.L16:
    add rsp, 1024
    pop r15
    pop r14
    pop r13
    pop r12
    leave
    ret
.global _nif_is_kw
_nif_is_kw:
    push rbp
    mov rbp, rsp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1024
    mov [rbp-40], rdi
    mov [rbp-48], rsi
    mov rax, 2
    push rax
    mov rax, [rbp-48]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L17
    mov rax, 0
    push rax
    mov rax, 2
    push rax
    lea rax, [rip + .str1]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L19
    mov rax, 1
    jmp .L20
.L19:
    mov rax, 0
    push rax
    mov rax, 2
    push rax
    lea rax, [rip + .str2]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L21
    mov rax, 1
    jmp .L22
.L21:
    mov rax, 0
.L22:
.L20:
    jmp .L18
.L17:
    mov rax, 3
    push rax
    mov rax, [rbp-48]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L23
    mov rax, 0
    push rax
    mov rax, 3
    push rax
    lea rax, [rip + .str3]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L25
    mov rax, 1
    jmp .L26
.L25:
    mov rax, 0
    push rax
    mov rax, 3
    push rax
    lea rax, [rip + .str4]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L27
    mov rax, 1
    jmp .L28
.L27:
    mov rax, 0
    push rax
    mov rax, 3
    push rax
    lea rax, [rip + .str5]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L29
    mov rax, 1
    jmp .L30
.L29:
    mov rax, 0
.L30:
.L28:
.L26:
    jmp .L24
.L23:
    mov rax, 4
    push rax
    mov rax, [rbp-48]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L31
    mov rax, 0
    push rax
    mov rax, 4
    push rax
    lea rax, [rip + .str6]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L33
    mov rax, 1
    jmp .L34
.L33:
    mov rax, 0
    push rax
    mov rax, 4
    push rax
    lea rax, [rip + .str7]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L35
    mov rax, 1
    jmp .L36
.L35:
    mov rax, 0
    push rax
    mov rax, 4
    push rax
    lea rax, [rip + .str8]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L37
    mov rax, 1
    jmp .L38
.L37:
    mov rax, 0
.L38:
.L36:
.L34:
    jmp .L32
.L31:
    mov rax, 5
    push rax
    mov rax, [rbp-48]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L39
    mov rax, 0
    push rax
    mov rax, 5
    push rax
    lea rax, [rip + .str9]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L41
    mov rax, 1
    jmp .L42
.L41:
    mov rax, 0
    push rax
    mov rax, 5
    push rax
    lea rax, [rip + .str10]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L43
    mov rax, 1
    jmp .L44
.L43:
    mov rax, 0
.L44:
.L42:
    jmp .L40
.L39:
    mov rax, 6
    push rax
    mov rax, [rbp-48]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L45
    mov rax, 0
    push rax
    mov rax, 6
    push rax
    lea rax, [rip + .str11]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L47
    mov rax, 1
    jmp .L48
.L47:
    mov rax, 0
    push rax
    mov rax, 6
    push rax
    lea rax, [rip + .str12]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L49
    mov rax, 1
    jmp .L50
.L49:
    mov rax, 0
    push rax
    mov rax, 6
    push rax
    lea rax, [rip + .str13]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L51
    mov rax, 1
    jmp .L52
.L51:
    mov rax, 0
    push rax
    mov rax, 6
    push rax
    lea rax, [rip + .str14]
    push rax
    mov rax, [rbp-40]
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_str_ncmp
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L53
    mov rax, 1
    jmp .L54
.L53:
    mov rax, 0
.L54:
.L52:
.L50:
.L48:
    jmp .L46
.L45:
    mov rax, 0
.L46:
.L40:
.L32:
.L24:
.L18:
    add rsp, 1024
    pop r15
    pop r14
    pop r13
    pop r12
    leave
    ret
.global main
main:
    push rbp
    mov rbp, rsp
    push r12
    push r13
    push r14
    push r15
    sub rsp, 1024
    lea rax, [rip + .str15]
    push rax
    pop rdi
    xor rax, rax
    call nif_read_file
    mov [rbp-40], rax
    mov r12, rax
    mov rax, r12
    push rax
    pop rdi
    xor rax, rax
    call nif_str_len
    mov [rbp-48], rax
    mov r13, rax
    mov rax, 0
    mov [rbp-56], rax
    mov r14, rax
    mov rax, 0
    mov [rbp-64], rax
    mov r15, rax
    mov rax, 0
    mov [rbp-72], rax
    mov rax, 0
    mov [rbp-80], rax
    mov rax, 0
    mov [rbp-88], rax
    mov rax, 0
    mov [rbp-96], rax
.L55:
    mov rax, [rbp-48]
    push rax
    mov rax, [rbp-96]
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    test rax, rax
    jz .L56
    mov rax, [rbp-96]
    push rax
    mov rax, r12
    push rax
    pop rdi
    pop rsi
    xor rax, rax
    call nif_str_at
    mov [rbp-104], rax
    mov rax, 9
    push rax
    mov rax, [rbp-104]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    push rax
    mov rax, 13
    push rax
    mov rax, [rbp-104]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    push rax
    mov rax, 10
    push rax
    mov rax, [rbp-104]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    push rax
    mov rax, 32
    push rax
    mov rax, [rbp-104]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    pop rbx
    pop rbx
    pop rbx
    test rax, rax
    jz .L57
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
    jmp .L58
.L57:
    mov rax, 47
    push rax
    mov rax, [rbp-104]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L59
    mov rax, r13
    push rax
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    test rax, rax
    jz .L61
    mov rax, 47
    push rax
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    push rax
    mov rax, r12
    push rax
    pop rdi
    pop rsi
    xor rax, rax
    call nif_str_at
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L63
    mov rax, 2
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
.L65:
    mov rax, [rbp-48]
    push rax
    mov rax, [rbp-96]
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    test rax, rax
    jz .L66
    mov rax, 10
    push rax
    mov rax, [rbp-96]
    push rax
    mov rax, r12
    push rax
    pop rdi
    pop rsi
    xor rax, rax
    call nif_str_at
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L67
    jmp .L66
    jmp .L68
.L67:
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
.L68:
    jmp .L65
.L66:
    jmp .L64
.L63:
    mov rax, 1
    push rax
    mov rax, [rbp-80]
    pop rbx
    add rax, rbx
    mov [rbp-80], rax
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
.L64:
    jmp .L62
.L61:
    mov rax, 1
    push rax
    mov rax, [rbp-80]
    pop rbx
    add rax, rbx
    mov [rbp-80], rax
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
.L62:
    jmp .L60
.L59:
    mov rax, 34
    push rax
    mov rax, [rbp-104]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L69
    mov rax, 1
    push rax
    mov rax, [rbp-88]
    pop rbx
    add rax, rbx
    mov [rbp-88], rax
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
.L71:
    mov rax, [rbp-48]
    push rax
    mov rax, [rbp-96]
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    test rax, rax
    jz .L72
    mov rax, 34
    push rax
    mov rax, [rbp-96]
    push rax
    mov rax, r12
    push rax
    pop rdi
    pop rsi
    xor rax, rax
    call nif_str_at
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L73
    jmp .L72
    jmp .L74
.L73:
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
.L74:
    jmp .L71
.L72:
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
    jmp .L70
.L69:
    mov rax, 95
    push rax
    mov rax, [rbp-104]
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    push rax
    mov rax, 1
    push rax
    mov rax, [rbp-104]
    push rax
    pop rdi
    xor rax, rax
    call _nif_is_alpha
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    pop rbx
    test rax, rax
    jz .L75
    mov rax, [rbp-96]
    mov [rbp-112], rax
    mov rax, 0
    mov [rbp-120], rax
.L77:
    mov rax, [rbp-48]
    push rax
    mov rax, [rbp-96]
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    test rax, rax
    jz .L78
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    push rax
    mov rax, r12
    push rax
    pop rdi
    pop rsi
    xor rax, rax
    call nif_str_at
    push rax
    pop rdi
    xor rax, rax
    call _nif_is_alnum
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L79
    mov rax, 1
    push rax
    mov rax, [rbp-120]
    pop rbx
    add rax, rbx
    mov [rbp-120], rax
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
    jmp .L80
.L79:
    jmp .L78
.L80:
    jmp .L77
.L78:
    mov rax, [rbp-120]
    push rax
    mov rax, [rbp-112]
    push rax
    mov rax, r12
    push rax
    pop rdi
    pop rsi
    pop rdx
    xor rax, rax
    call nif_substr
    mov [rbp-128], rax
    mov rax, 1
    push rax
    mov rax, [rbp-120]
    push rax
    mov rax, [rbp-128]
    push rax
    pop rdi
    pop rsi
    xor rax, rax
    call _nif_is_kw
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L81
    mov rax, 1
    push rax
    mov rax, r14
    pop rbx
    add rax, rbx
    mov [rbp-56], rax
    mov r14, rax
    jmp .L82
.L81:
    mov rax, 1
    push rax
    mov rax, r15
    pop rbx
    add rax, rbx
    mov [rbp-64], rax
    mov r15, rax
.L82:
    jmp .L76
.L75:
    mov rax, 1
    push rax
    mov rax, [rbp-104]
    push rax
    pop rdi
    xor rax, rax
    call _nif_is_digit
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L83
    mov rax, 1
    push rax
    mov rax, [rbp-72]
    pop rbx
    add rax, rbx
    mov [rbp-72], rax
.L85:
    mov rax, [rbp-48]
    push rax
    mov rax, [rbp-96]
    pop rbx
    cmp rax, rbx
    setl al
    movzx rax, al
    test rax, rax
    jz .L86
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    push rax
    mov rax, r12
    push rax
    pop rdi
    pop rsi
    xor rax, rax
    call nif_str_at
    push rax
    pop rdi
    xor rax, rax
    call _nif_is_digit
    pop rbx
    cmp rax, rbx
    sete al
    movzx rax, al
    test rax, rax
    jz .L87
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
    jmp .L88
.L87:
    jmp .L86
.L88:
    jmp .L85
.L86:
    jmp .L84
.L83:
    mov rax, 1
    push rax
    mov rax, [rbp-80]
    pop rbx
    add rax, rbx
    mov [rbp-80], rax
    mov rax, 1
    push rax
    mov rax, [rbp-96]
    pop rbx
    add rax, rbx
    mov [rbp-96], rax
.L84:
.L76:
.L70:
.L60:
.L58:
    jmp .L55
.L56:
    lea rax, [rip + .str16]
    push rax
    pop rdi
    mov eax, 0
    call printf
    mov rax, r14
    push rax
    lea rax, [rip + .str17]
    push rax
    pop rdi
    pop rsi
    mov eax, 0
    call printf
    mov rax, r15
    push rax
    lea rax, [rip + .str18]
    push rax
    pop rdi
    pop rsi
    mov eax, 0
    call printf
    mov rax, [rbp-72]
    push rax
    lea rax, [rip + .str19]
    push rax
    pop rdi
    pop rsi
    mov eax, 0
    call printf
    mov rax, [rbp-88]
    push rax
    lea rax, [rip + .str20]
    push rax
    pop rdi
    pop rsi
    mov eax, 0
    call printf
    mov rax, [rbp-80]
    push rax
    lea rax, [rip + .str21]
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
.str1: .asciz "fn"
.str2: .asciz "if"
.str3: .asciz "i32"
.str4: .asciz "f64"
.str5: .asciz "for"
.str6: .asciz "impl"
.str7: .asciz "else"
.str8: .asciz "void"
.str9: .asciz "while"
.str10: .asciz "extern"
.str11: .asciz "struct"
.str12: .asciz "return"
.str13: .asciz "string"
.str14: .asciz "import"
.str15: .asciz "examples/01_basic.nif"
.str16: .asciz "=== Self-hosting Parser ===\n"
.str17: .asciz "keywords: %d\n"
.str18: .asciz "identifiers: %d\n"
.str19: .asciz "numbers: %d\n"
.str20: .asciz "strings: %d\n"
.str21: .asciz "operators: %d\n"
.section .text
