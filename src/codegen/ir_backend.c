/* IR backend v2 — simplified, module-level strings */
#include "niflang/core.h"
#include "niflang/ast.h"
#include "niflang/codegen.h"
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static FILE *out;
static void N(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vfprintf(out, fmt, ap); va_end(ap); }

/* ── string literals ────────────────────────────────── */
static char **strs; static int nstr;
static int str_add(const char *s) {
    strs = realloc(strs, (nstr + 1) * sizeof(char *));
    size_t l = strlen(s); strs[nstr] = malloc(l + 1); memcpy(strs[nstr], s, l + 1);
    return ++nstr;
}
static void str_emit(void) {
    if (!nstr) return;
    N(".section .rodata\n");
    for (int i = 0; i < nstr; i++) {
        N(".str%d: .asciz \"", i + 1);
        for (const char *s = strs[i]; *s; s++) {
            if (*s == '\n') N("\\n"); else if (*s == '"') N("\\\""); else if (*s == '\\') N("\\\\"); else putc(*s, out);
        }
        N("\"\n"); free(strs[i]);
    }
    free(strs); strs = NULL; nstr = 0;
    N(".section .text\n");
}

/* ── registers ─────────────────────────────────────── */
static const char *gp[] = {"r12","r13","r14","r15"};
static int gp_used[4];
static int gp_alloc(void) { for(int i=0;i<4;i++) if(!gp_used[i]){gp_used[i]=1;return i;} return -1; }

/* ── variables ─────────────────────────────────────── */
typedef struct { const char *name; int reg, off; } LV;
static LV *vars; static int nvar, frame;
static int var_reg(const char *n) { for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name,n)) return vars[i].reg; return -1; }
static int var_add(const char *n) {
    for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name,n)) return vars[i].reg;
    vars = realloc(vars, (nvar+1)*sizeof(LV));
    frame += 8; int r = gp_alloc();
    vars[nvar++] = (LV){n, r, -40 - frame};
    return r;
}

/* ── loop stack ────────────────────────────────────── */
static int loop_ls[32], loop_le[32], loop_sp;
static int L(void) { static int lbl=100; return ++lbl; }

/* forward */
static void emit_expr(NifExpr *e);
static void emit_stmt(NifStmt *s);

/* ═══════════════════════════════════════════════════════
   EXPRESSIONS
   ═══════════════════════════════════════════════════════ */
static const char *fn_mangle(const char *n) { if(!strcmp(n,"printf")||!strcmp(n,"sqrt")||!strcmp(n,"sin")||!strcmp(n,"cos")||!strncmp(n,"nif_",4)) return n; static char b[256]; snprintf(b,sizeof(b),"_nif_%s",n); return b; }
static void emit_expr(NifExpr *e) {
    if (!e) { N("    xor rax, rax\n"); return; }
    switch (e->kind) {
    case EXPR_INT: N("    mov rax, %" PRIu64 "\n", e->i64); break;
    case EXPR_FLOAT: { uint64_t b; memcpy(&b, &e->f64, 8);
        N("    mov rax, 0x%llx\n", (unsigned long long)b); break; }
    case EXPR_STRING: N("    lea rax, [rip + .str%d]\n", str_add(e->str)); break;
    case EXPR_IDENT: {
        int r = var_reg(e->ident);
        if (r >= 0) N("    mov rax, %s\n", gp[r]);
        else { int off = -1; for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name, e->ident)) off=vars[i].off;
              N("    mov rax, [rbp%d]\n", off); }
        break;
    }
    case EXPR_BINARY:
        emit_expr(e->binary.rhs); N("    push rax\n");
        emit_expr(e->binary.lhs); N("    pop rbx\n");
        switch (e->op) {
        case TOK_PLUS: N("    add rax, rbx\n"); break;
        case TOK_MINUS:N("    sub rax, rbx\n"); break;
        case TOK_STAR: N("    imul rax, rbx\n"); break;
        case TOK_SLASH:N("    cqo\n    idiv rbx\n"); break;
        case TOK_EQEQ:N("    cmp rax, rbx\n    sete al\n    movzx rax, al\n"); break;
        case TOK_NOTEQ:N("    cmp rax, rbx\n    setne al\n    movzx rax, al\n"); break;
        case TOK_LT:  N("    cmp rax, rbx\n    setl al\n    movzx rax, al\n"); break;
        case TOK_GT:  N("    cmp rax, rbx\n    setg al\n    movzx rax, al\n"); break;
        case TOK_LTEQ:N("    cmp rax, rbx\n    setle al\n    movzx rax, al\n"); break;
        case TOK_GTEQ:N("    cmp rax, rbx\n    setge al\n    movzx rax, al\n"); break;
        default: break;
        }
        break;
    case EXPR_CALL: {
        const char *nm = e->call.callee->kind==EXPR_IDENT ? e->call.callee->ident : "???";
        int na = e->call.arg_count;
        for (int i = na-1; i >= 0; i--) { emit_expr(e->call.args[i]); N("    push rax\n"); }
        const char *ar[] = {"rdi","rsi","rdx","rcx","r8","r9"};
        for (int i = 0; i < na && i < 6; i++) N("    pop %s\n", ar[i]);
        for (int i = 6; i < na; i++) N("    pop rax\n");
        N("    push r12\n    push r13\n    push r14\n    push r15\n");
        N("    xor rax, rax\n    call %s\n", fn_mangle(nm));
        N("    pop r15\n    pop r14\n    pop r13\n    pop r12\n");
        break;
    }
    default: N("    xor rax, rax\n"); break;
    }
}

/* ═══════════════════════════════════════════════════════
   STATEMENTS
   ═══════════════════════════════════════════════════════ */
static void emit_stmt(NifStmt *s) {
    if (!s) return;
    switch (s->kind) {
    case STMT_BLOCK:
        for (int i = 0; i < s->block.count; i++) emit_stmt(s->block.stmts[i]);
        break;
    case STMT_EXPR: emit_expr(s->expr.expr); break;
    case STMT_RETURN:
        if (s->ret.value) emit_expr(s->ret.value);
        N("    leave\n    ret\n"); break;
    case STMT_VAR: {
        int r = var_add(s->var.name);
        if (s->var.init) emit_expr(s->var.init); else N("    xor rax, rax\n");
        if (r >= 0) N("    mov %s, rax\n", gp[r]);
        for (int i = 0; i < nvar; i++) if (!strcmp(vars[i].name, s->var.name))
            N("    mov [rbp%d], rax\n", vars[i].off);
        break;
    }
    case STMT_ASSIGN:
        if (s->assign.lhs->kind == EXPR_IDENT) {
            emit_expr(s->assign.rhs);
            int r = var_reg(s->assign.lhs->ident);
            if (r >= 0) N("    mov %s, rax\n", gp[r]);
            for (int i = 0; i < nvar; i++) if (!strcmp(vars[i].name, s->assign.lhs->ident))
                N("    mov [rbp%d], rax\n", vars[i].off);
        }
        break;
    case STMT_IF: {
        int le = L(), lx = L();
        emit_expr(s->if_stmt.cond);
        N("    test rax, rax\n    jz .L%d\n", le);
        emit_stmt(s->if_stmt.then_body);
        if (s->if_stmt.else_body) N("    jmp .L%d\n", lx);
        N(".L%d:\n", le);
        if (s->if_stmt.else_body) { emit_stmt(s->if_stmt.else_body); N(".L%d:\n", lx); }
        break;
    }
    case STMT_WHILE: {
        int ls = L(), le = L();
        loop_ls[loop_sp] = ls; loop_le[loop_sp] = le; loop_sp++;
        N(".L%d:\n", ls);
        emit_expr(s->while_stmt.cond);
        N("    test rax, rax\n    jz .L%d\n", le);
        emit_stmt(s->while_stmt.body);
        N("    jmp .L%d\n", ls);
        N(".L%d:\n", le);
        loop_sp--;
        break;
    }
    case STMT_BREAK:
        if (loop_sp > 0) N("    jmp .L%d\n", loop_le[loop_sp-1]);
        break;
    case STMT_CONTINUE:
        if (loop_sp > 0) N("    jmp .L%d\n", loop_ls[loop_sp-1]);
        break;
    default: break;
    }
}

/* ═══════════════════════════════════════════════════════
   FUNCTION
   ═══════════════════════════════════════════════════════ */
static void emit_fn(NifDecl *d) {
    if (!d->fn.body) return;
    nvar = 0; frame = 24; loop_sp = 0;
    memset(gp_used, 0, sizeof(gp_used));
    const char *nm = d->fn.name;
    const char *label = !strcmp(nm, "main") ? "main" : fn_mangle(nm);
    N(".global %s\n%s:\n    push rbp\n    mov rbp, rsp\n    sub rsp, 256\n", label, label);
    const char *pr[] = {"rdi","rsi","rdx","rcx","r8","r9"};
    for (int i = 0; i < d->fn.param_count; i++) {
        int r = var_add(d->fn.params[i].name);
        if (r >= 0 && i < 6) N("    mov %s, %s\n", gp[r], pr[i]);
    }
    emit_stmt(d->fn.body);
    /* ensure return if body doesn't have one */
    N("    leave\n    ret\n");
}

/* ═══════════════════════════════════════════════════════
   MODULE
   ═══════════════════════════════════════════════════════ */
void nif_codegen_ir_init(NifCodegen *cg, NifArena *a, NifIntern *in, NifErrorList *er) {
    memset(cg, 0, sizeof(*cg)); cg->arena = a; cg->intern = in; cg->errors = er;
}
void nif_codegen_ir_emit(NifCodegen *cg, NifModule *m, FILE *o) {
    out = o; (void)cg;
    N("# Niflang → IR → x64\n.intel_syntax noprefix\n.section .text\n\n");
    for (NifDecl *d = m->decls; d; d = d->next)
        if (d->kind == DECL_FN) emit_fn(d);
    str_emit();
}
