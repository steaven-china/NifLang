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
static int  L(void) { static int lbl=100; return ++lbl; }

/* function return type table */
static struct { const char *name; bool ret_float; } *fn_table;
static int fn_table_n;
static bool fn_returns_float(const char *n) {
    for (int i = 0; i < fn_table_n; i++)
        if (!strcmp(fn_table[i].name, n)) return fn_table[i].ret_float;
    return !strcmp(n,"sin")||!strcmp(n,"cos")||!strcmp(n,"sqrt");
}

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

/* ── scratch area for arrays/structs (rotating) ──────── */
static int scratch_off;
static int scratch_alloc(int sz) {
    int base = 256 - scratch_off;
    scratch_off = (scratch_off + sz + 16) % 160;
    return base;
}

/* ── registers ─────────────────────────────────────── */
static const char *gp[] = {"r12","r13","r14","r15"};
static int gp_used[4];
static int gp_alloc(void) { for(int i=0;i<4;i++) if(!gp_used[i]){gp_used[i]=1;return i;} return -1; }

/* XMM registers for float variables */
static int xmm_used[4]; /* xmm8-xmm11 */
static int xmm_alloc(void) { for(int i=0;i<4;i++) if(!xmm_used[i]){xmm_used[i]=1;return i+8;} return -1; }

/* ── variables ─────────────────────────────────────── */
typedef struct { const char *name; int reg, xr, off; bool is_float, elem_float; } LV;
static LV *vars; static int nvar, frame;
static int var_reg(const char *n) { for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name,n)) return vars[i].reg; return -1; }
static int var_xr(const char *n) { for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name,n)) return vars[i].xr; return -1; }
static bool var_is_float(const char *n) { for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name,n)) return vars[i].is_float; return false; }
static int var_add(const char *n, bool is_fl) {
    for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name,n)) return is_fl ? vars[i].xr : vars[i].reg;
    vars = realloc(vars, (nvar+1)*sizeof(LV));
    frame += 8;
    int r = is_fl ? xmm_alloc() : gp_alloc();
    int off = -40 - frame;
    vars[nvar++] = (LV){n, is_fl ? -1 : r, is_fl ? r : -1, off, is_fl, false};
    /* if register alloc failed, must use memory */
    if (r < 0) {
        /* memory-only variable: emit store to ensure value is there */
    }
    return r;
}

/* ── loop stack ────────────────────────────────────── */
static int loop_ls[32], loop_le[32], loop_sp;

/* forward */
static void emit_expr(NifExpr *e);
static void emit_stmt(NifStmt *s);
static bool expr_is_float(NifExpr *e);

static bool expr_is_float(NifExpr *e) {
    if (!e) return false;
    switch (e->kind) {
    case EXPR_FLOAT: return true;
    case EXPR_BINARY: return expr_is_float(e->binary.lhs) || expr_is_float(e->binary.rhs);
    case EXPR_INDEX: {
        if (e->index.base->kind == EXPR_IDENT) {
            for (int i = 0; i < nvar; i++)
                if (!strcmp(vars[i].name, e->index.base->ident))
                    return vars[i].elem_float;
        }
        return false;
    }
    case EXPR_UNARY: return expr_is_float(e->unary.operand);
    case EXPR_IDENT: return var_is_float(e->ident);
    case EXPR_CALL: {
        if (e->call.callee->kind == EXPR_IDENT)
            return fn_returns_float(e->call.callee->ident);
        return false;
    }
    default: return false;
    }
}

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
    case EXPR_UNARY:
        emit_expr(e->unary.operand);
        if (e->op == TOK_MINUS && expr_is_float(e)) {
            N("    movq xmm0, rax\n");
            N("    mov rax, 0x8000000000000000\n");
            N("    movq xmm1, rax\n");
            N("    xorpd xmm0, xmm1\n");
            N("    movq rax, xmm0\n");
        } else if (e->op == TOK_MINUS) {
            N("    neg rax\n");
        }
        break;
    case EXPR_STRING: N("    lea rax, [rip + .str%d]\n", str_add(e->str)); break;
    case EXPR_ARRAY_LIT: {
        int count = e->array_lit.count;
        int base = scratch_alloc(count * 8 + 8);  /* +8 for length header */
        N("    mov qword ptr [rbp - %d], %d  # length\n", base, count);
        for (int i = 0; i < count; i++) {
            emit_expr(e->array_lit.items[i]);
            N("    mov [rbp - %d], rax\n", base - (i + 1) * 8);
        }
        N("    lea rax, [rbp - %d]\n", base - 8);  /* ptr to first elem */
        break;
    }
    case EXPR_INDEX: {
        emit_expr(e->index.base);
        N("    push rax\n");
        emit_expr(e->index.index);
        N("    pop rbx\n");
        N("    mov rax, [rbx + rax*8]\n");
        break;
    }
    case EXPR_IDENT: {
        int xr = var_xr(e->ident);
        if (xr >= 0) N("    movq rax, xmm%d\n", xr);
        else {
            int r = var_reg(e->ident);
            if (r >= 0) N("    mov rax, %s\n", gp[r]);
            else { int off = -1; for(int i=0;i<nvar;i++) if(!strcmp(vars[i].name, e->ident)) off=vars[i].off;
                  N("    mov rax, [rbp%d]\n", off); }
        }
        break;
    }
    case EXPR_BINARY: {
        bool fl = expr_is_float(e);
        if (fl) {
            static int xsp = 0;
            int tmp = 12 + (xsp++);
            emit_expr(e->binary.rhs);
            if (!expr_is_float(e->binary.rhs)) N("    cvtsi2sd xmm%d, rax\n", tmp);
            else N("    movq xmm%d, rax\n", tmp);
            emit_expr(e->binary.lhs);
            if (!expr_is_float(e->binary.lhs)) N("    cvtsi2sd xmm0, rax\n");
            else N("    movq xmm0, rax\n");
            xsp--;
            switch (e->op) {
            case TOK_PLUS: N("    addsd xmm0, xmm%d\n", tmp); break;
            case TOK_MINUS:N("    subsd xmm0, xmm%d\n", tmp); break;
            case TOK_STAR: N("    mulsd xmm0, xmm%d\n", tmp); break;
            case TOK_SLASH:N("    divsd xmm0, xmm%d\n", tmp); break;
            default: break;
            }
            N("    movq rax, xmm0\n");
        } else {
            bool simple = (e->binary.lhs->kind == EXPR_IDENT || e->binary.lhs->kind == EXPR_INT)
                       && (e->binary.rhs->kind == EXPR_IDENT || e->binary.rhs->kind == EXPR_INT);
            if (simple) {
                emit_expr(e->binary.rhs); N("    mov rbx, rax\n");
                emit_expr(e->binary.lhs);
            } else {
                emit_expr(e->binary.rhs); N("    push rax\n");
                emit_expr(e->binary.lhs); N("    pop rbx\n");
            }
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
        }
        break;
    }
    case EXPR_CALL: {
        const char *nm = e->call.callee->kind==EXPR_IDENT ? e->call.callee->ident : "???";
        int na = e->call.arg_count;
        bool is_printf = !strcmp(nm, "printf");
        
        /* save caller GP regs */
        N("    push r12\n    push r13\n    push r14\n    push r15\n");
        
        for (int i = na-1; i >= 0; i--) { emit_expr(e->call.args[i]); N("    push rax\n"); }
        const char *ar[] = {"rdi","rsi","rdx","rcx","r8","r9"}; int gi = 0;
        int xi = 0;
        for (int i = 0; i < na && gi < 6; i++) {
            if (expr_is_float(e->call.args[i])) {
                N("    pop rax\n    movq xmm%d, rax\n", xi++);
            } else {
                N("    pop %s\n", ar[gi++]);
            }
        }
        for (int i = 6; i < na; i++) N("    pop rax\n");
        
        if (is_printf) N("    mov eax, %d\n", xi);
        else N("    xor rax, rax\n");
        
        N("    call %s\n", fn_mangle(nm));
        if (nm && fn_returns_float(nm))
            N("    movq rax, xmm0\n");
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
        bool is_fl = s->var.type ? s->var.type->kind == TYPE_F64
                    : (s->var.init ? expr_is_float(s->var.init) : false);
        int r = var_add(s->var.name, is_fl);
        if (s->var.init) emit_expr(s->var.init); else N("    xor rax, rax\n");
        if (r >= 0) {
            if (is_fl) N("    movq xmm%d, rax\n", r);
            else N("    mov %s, rax\n", gp[r]);
        } else {
            /* no register available, store to memory */
            for (int i = 0; i < nvar; i++) if (!strcmp(vars[i].name, s->var.name))
                N("    mov [rbp%d], rax\n", vars[i].off);
        }
        /* track element type for arrays */
        if (s->var.init && s->var.init->kind == EXPR_ARRAY_LIT && s->var.init->array_lit.count > 0) {
            for (int i = 0; i < nvar; i++) if (!strcmp(vars[i].name, s->var.name))
                vars[i].elem_float = expr_is_float(s->var.init->array_lit.items[0]);
        }
        break;
    }
    case STMT_ASSIGN:
        if (s->assign.lhs->kind == EXPR_IDENT) {
            emit_expr(s->assign.rhs);
            bool is_fl = var_is_float(s->assign.lhs->ident);
            int r = is_fl ? var_xr(s->assign.lhs->ident) : var_reg(s->assign.lhs->ident);
            if (r >= 0) {
                if (is_fl) N("    movq xmm%d, rax\n", r);
                else N("    mov %s, rax\n", gp[r]);
            } else {
                for (int i = 0; i < nvar; i++) if (!strcmp(vars[i].name, s->assign.lhs->ident))
                    N("    mov [rbp%d], rax\n", vars[i].off);
            }
        } else if (s->assign.lhs->kind == EXPR_INDEX) {
            emit_expr(s->assign.rhs); N("    push rax\n");
            emit_expr(s->assign.lhs->index.base); N("    push rax\n");
            emit_expr(s->assign.lhs->index.index);
            N("    pop rbx\n    pop rcx\n");
            N("    mov [rbx + rax*8], rcx\n");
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
    case STMT_FOR: {
        int vreg = var_add(s->for_stmt.var, false);
        int off = -1;
        for (int i = 0; i < nvar; i++) if (!strcmp(vars[i].name, s->for_stmt.var)) off = vars[i].off;
        N("    xor rax, rax\n");
        if (vreg >= 0) N("    mov %s, rax\n", gp[vreg]);
        if (off >= 0) N("    mov [rbp%d], rax\n", off);
        
        int ls = L(), le = L();
        loop_ls[loop_sp] = ls; loop_le[loop_sp] = le; loop_sp++;
        N(".L%d:\n", ls);
        emit_expr(s->for_stmt.iter); N("    push rax\n");
        if (vreg >= 0) N("    mov rax, %s\n", gp[vreg]);
        else if (off >= 0) N("    mov rax, [rbp%d]\n", off);
        N("    pop rbx\n    cmp rax, rbx\n    setl al\n    movzx rax, al\n");
        N("    test rax, rax\n    jz .L%d\n", le);
        emit_stmt(s->for_stmt.body);
        if (vreg >= 0) N("    add %s, 1\n", gp[vreg]);
        else if (off >= 0) { N("    mov rax, [rbp%d]\n", off); N("    add rax, 1\n    mov [rbp%d], rax\n", off); }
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
    int gi = 0, xi = 0;
    for (int i = 0; i < d->fn.param_count; i++) {
        bool is_fl = d->fn.params[i].type && d->fn.params[i].type->kind == TYPE_F64;
        int r = var_add(d->fn.params[i].name, is_fl);
        if (r >= 0) {
            if (is_fl && xi < 8) N("    movq xmm%d, xmm%d\n", r, xi++);
            else if (!is_fl && gi < 6) N("    mov %s, %s\n", gp[r], pr[gi++]);
        }
    }
    emit_stmt(d->fn.body);
    /* if function returns float, move result to xmm0 */
    if (d->fn.ret_type && d->fn.ret_type->kind == TYPE_F64)
        N("    movq xmm0, rax\n");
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
    
    /* Build function return type table */
    fn_table_n = 0; free(fn_table); fn_table = NULL;
    for (NifDecl *d = m->decls; d; d = d->next) {
        if (d->kind == DECL_FN && d->fn.ret_type) {
            fn_table = realloc(fn_table, (fn_table_n + 1) * sizeof(*fn_table));
            fn_table[fn_table_n].name = d->fn.name;
            fn_table[fn_table_n].ret_float = d->fn.ret_type->kind == TYPE_F64;
            fn_table_n++;
        }
    }
    
    N("# Niflang → IR → x64\n.intel_syntax noprefix\n.section .text\n\n");
    for (NifDecl *d = m->decls; d; d = d->next)
        if (d->kind == DECL_FN) emit_fn(d);
    str_emit();
    free(fn_table); fn_table = NULL; fn_table_n = 0;
}
