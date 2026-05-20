/* x64 backend v0.7 — clean codegen, not 暴力美学 */

#include "niflang/core.h"
#include "niflang/ast.h"
#include "niflang/codegen.h"
#include <inttypes.h>
#include <string.h>
#include <stdlib.h>

/* ── output helpers ────────────────────────────────── */
static FILE *out;
static int   lbl;
static void n(const char *fmt, ...) { va_list ap; va_start(ap, fmt); vfprintf(out, fmt, ap); va_end(ap); }
static int  L(void) { return ++lbl; }

/* loop label stack for break/continue */
static int loop_start[32], loop_end[32];
static int loop_depth;

/* string literals → .rodata */
static char **strs;
static int    nstrs;
static void str_add(const char *s) {
    strs = realloc(strs, (nstrs + 1) * sizeof(char *));
    size_t l = strlen(s);
    strs[nstrs] = malloc(l + 1);
    memcpy(strs[nstrs], s, l + 1);
    nstrs++;
}

/* ── type classification ───────────────────────────── */
typedef enum { TY_VOID, TY_I32, TY_F64, TY_PTR } Ty;
typedef enum { LOC_NONE, LOC_REG, LOC_MEM, LOC_IMM } Loc;

static Ty ty_of_type(NifType *t) {
    if (!t) return TY_I32;
    switch (t->kind) { case TYPE_F64: return TY_F64; default: return TY_I32; }
}

/* ── function symbol table ─────────────────────────── */
typedef struct {
    const char *name, *mangled;
    Ty    ret;          /* return type */
    bool  is_extern;
    bool  is_vararg;
} Fn;
static Fn *fns;  static int nfn;

static Fn *fn_find(const char *n) {
    for (int i = 0; i < nfn; i++) if (!strcmp(fns[i].name, n)) return &fns[i];
    return NULL;
}

static void fn_add(const char *n, Ty ret, bool ext, bool vararg) {
    fns = realloc(fns, (nfn + 1) * sizeof(Fn));
    Fn *f = &fns[nfn++];
    f->name = n; f->ret = ret; f->is_extern = ext; f->is_vararg = vararg;
    char buf[256];
    bool mangle = !ext && strcmp(n, "main") != 0;
    snprintf(buf, sizeof(buf), "%s%s", mangle ? "_nif_" : "", n);
    size_t l = strlen(buf) + 1;
    f->mangled = malloc(l);
    memcpy((void*)f->mangled, buf, l);
}

/* ── variable + registers ──────────────────────────── */
typedef struct {
    const char *name;
    int   off;       /* [rbp - X] */
    Ty    ty;        /* variable type */
    Ty    elem;      /* element type if array/pointer, TY_VOID otherwise */
    int   rg;        /* GP register r12-r15, -1 if none */
    int   rx;        /* XMM register xmm8-xmm15, -1 if none */
} Var;
static Var *vars;  static int nv, frame;

static Var *var_find(const char *n) {
    for (int i = 0; i < nv; i++) if (!strcmp(vars[i].name, n)) return &vars[i];
    return NULL;
}

static Var *var_add(const char *n, Ty t) {
    Var *v = var_find(n);
    if (v) { v->ty = t; return v; }
    vars = realloc(vars, (nv + 1) * sizeof(Var));
    frame += 8;
    v = &vars[nv++];
    v->name = n; v->ty = t; v->elem = TY_VOID; v->off = -8 - frame; v->rg = v->rx = -1;
    return v;
}

static const char *gp_name(int r) { return ((const char*[]){"r12","r13","r14","r15"})[r]; }

/* assign a GP register — first fit, never evict */
static int gp_alloc(const char *n) {
    Var *v = var_find(n);
    if (v && v->rg >= 0) return v->rg;
    bool used[4] = {0};
    for (int i = 0; i < nv; i++) if (vars[i].rg >= 0) used[vars[i].rg] = 1;
    for (int r = 0; r < 4; r++) if (!used[r]) {
        if (v) v->rg = r;
        return r;
    }
    return -1;
}

/* assign an XMM register for a variable */
/* XMM register ownership: persists across flush to prevent reuse by other vars */
static int xmm_owner[4] = {-1, -1, -1, -1};  /* xmm8-xmm11 */

static int xmm_alloc(const char *n) {
    Var *v = var_find(n);
    if (!v) return -1;
    /* reclaim if this variable already owns a register from before flush */
    for (int i = 0; i < 4; i++) {
        if (xmm_owner[i] >= 0 && &vars[xmm_owner[i]] == v) {
            xmm_owner[i] = -1;
            v->rx = i + 8;
            return i + 8;
        }
    }
    /* if already live, return it */
    if (v->rx >= 0) return v->rx;
    /* find unowned register */
    for (int r = 0; r < 4; r++) {
        if (xmm_owner[r] < 0) {
            bool live = false;
            for (int j = 0; j < nv; j++) if (vars[j].rx == r + 8) live = true;
            if (!live) {
                v->rx = r + 8;
                return r + 8;
            }
        }
    }
    return -1;
}

/* XMM save stack for expression temps (xmm12-xmm15) */
static int xsp;
static int xmm_tmp(void) { return 12 + (xsp++); }
static void xmm_free(void) { xsp--; }

/* ── struct definition table ────────────────────────── */
typedef struct { const char *name; const char **fields; int nf; } StructDef;
static StructDef *sdefs; static int nsdef;

static StructDef *sdef_find(const char *n) {
    for (int i = 0; i < nsdef; i++) if (!strcmp(sdefs[i].name, n)) return &sdefs[i];
    return NULL;
}

/* ── expression type inference ─────────────────────── */
static const char **fields;  static int nf;  /* struct fields for impl methods */

static Ty expr_ty(NifExpr *e) {
    if (!e) return TY_VOID;
    switch (e->kind) {
    case EXPR_INT:   return TY_I32;
    case EXPR_FLOAT: return TY_F64;
    case EXPR_STRING:return TY_PTR;
    case EXPR_IDENT: {
        if (nf > 0 && fields) for (int i = 0; i < nf; i++)
            if (!strcmp(e->ident, fields[i])) return TY_F64;
        Var *v = var_find(e->ident);
        return v ? v->ty : TY_I32;
    }
    case EXPR_FIELD: {
        /* find field in struct table */
        for (int si = 0; si < nsdef; si++)
            for (int i = 0; i < sdefs[si].nf; i++)
                if (!strcmp(e->field.field, sdefs[si].fields[i])) return TY_F64;
        return TY_I32;
    }
    case EXPR_BINARY: {
        Ty l = expr_ty(e->binary.lhs), r = expr_ty(e->binary.rhs);
        if (l == TY_F64 || r == TY_F64) return TY_F64;
        if (e->op >= TOK_EQEQ && e->op <= TOK_GTEQ) return TY_I32;
        return TY_I32;
    }
    case EXPR_UNARY:  return expr_ty(e->unary.operand);
    case EXPR_CALL:   { Fn *f = e->call.callee->kind == EXPR_IDENT ? fn_find(e->call.callee->ident) : NULL; return f ? f->ret : TY_I32; }
    case EXPR_METHOD: { Fn *f = fn_find(e->method.method); return f ? f->ret : TY_I32; }
    case EXPR_STRUCT_LIT: return TY_PTR;
    case EXPR_ARRAY_LIT: return TY_PTR;
    case EXPR_INDEX: {
        /* element type: check if base has an array/ptr variable with elem info */
        if (e->index.base->kind == EXPR_IDENT) {
            Var *v = var_find(e->index.base->ident);
            if (v && v->elem != TY_VOID) return v->elem;
        }
        return TY_I32;  /* default int element */
    }
    default: return TY_VOID;
    }
}

/* shorthand */
static bool is_float(NifExpr *e) { return expr_ty(e) == TY_F64; }

/* ── save XMM vars before calls (caller-saved) ─────── */
static void flush_xmm(void) {
    for (int i = 0; i < nv; i++) {
        if (vars[i].rx >= 0) {
            n("    movsd [rbp%d], xmm%d\n", vars[i].off, vars[i].rx);
            xmm_owner[vars[i].rx - 8] = i;  /* remember who owned this register */
            vars[i].rx = -1;
        }
    }
    xsp = 0;
}

/* ── forward decls ─────────────────────────────────── */
static void emit_expr(NifExpr *e, NifCodegen *cg);
static void emit_stmt(NifStmt *s, NifCodegen *cg);

/* ═══════════════════════════════════════════════════════
   EXPRESSION EMITTER
   After emit_expr(e): the result is in RAX.
   If e is float, RAX holds the IEEE 754 bit pattern.
   ═══════════════════════════════════════════════════════ */

static void emit_expr(NifExpr *e, NifCodegen *cg) {
    if (!e) { n("    xor rax, rax\n"); return; }

    switch (e->kind) {

    /* ── literals ────────────────────────────────── */
    case EXPR_INT:
        n("    mov rax, %" PRIu64 "\n", e->i64);
        break;

    case EXPR_FLOAT: {
        uint64_t b; memcpy(&b, &e->f64, 8);
        n("    mov rax, 0x%llx\n", (unsigned long long)b);
        break;
    }

    case EXPR_STRING:
        str_add(e->str);
        n("    lea rax, [rip + .str%d]\n", nstrs);
        break;

    /* ── variable read ───────────────────────────── */
    case EXPR_IDENT: {
        /* struct field access inside impl method */
        if (nf > 0 && fields) for (int i = 0; i < nf; i++) if (!strcmp(e->ident, fields[i])) {
            Var *sv = var_find("self");
            int self_off = sv ? sv->off : -8;
            n("    mov rax, [rbp%d]  # self\n", self_off);
            n("    mov rax, [rax + %d]  # .%s\n", i * 8, e->ident);
            return;
        }
        Var *v = var_find(e->ident);
        if (cg->force_memory || !v) { n("    mov rax, [rbp%d]\n", v ? v->off : -8); return; }
        if (v->ty == TY_F64 && v->rx >= 0) { n("    movq rax, xmm%d\n", v->rx); return; }
        if (v->ty != TY_F64 && v->rg >= 0) { n("    mov rax, %s\n", gp_name(v->rg)); return; }
        n("    mov rax, [rbp%d]\n", v->off);
        break;
    }

    /* ── binary operations ───────────────────────── */
    case EXPR_BINARY: {
        bool fl = is_float(e);
        if (fl) {
            /* float path: RHS→xmm_tmp, LHS→xmm0 */
            int t = xmm_tmp();
            emit_expr(e->binary.rhs, cg);
            if (!is_float(e->binary.rhs)) n("    cvtsi2sd xmm%d, rax\n", t);
            else n("    movq xmm%d, rax\n", t);
            emit_expr(e->binary.lhs, cg);
            if (!is_float(e->binary.lhs)) n("    cvtsi2sd xmm0, rax\n");
            else n("    movq xmm0, rax\n");
            xmm_free();
            switch (e->op) {
                case TOK_PLUS:   n("    addsd xmm0, xmm%d\n", t); break;
                case TOK_MINUS:  n("    subsd xmm0, xmm%d\n", t); break;
                case TOK_STAR:   n("    mulsd xmm0, xmm%d\n", t); break;
                case TOK_SLASH:  n("    divsd xmm0, xmm%d\n", t); break;
                case TOK_EQEQ: case TOK_NOTEQ: case TOK_LT: case TOK_GT: case TOK_LTEQ: case TOK_GTEQ:
                    n("    comisd xmm0, xmm%d\n", t);
                    switch (e->op) {
                        case TOK_EQEQ: n("    sete al\n"); break;
                        case TOK_NOTEQ:n("    setne al\n"); break;
                        case TOK_LT:   n("    setb al\n"); break;
                        case TOK_GT:   n("    seta al\n"); break;
                        case TOK_LTEQ: n("    setbe al\n"); break;
                        case TOK_GTEQ: n("    setae al\n"); break;
                        default: break;
                    }
                    n("    movzx rax, al\n"); return;
                default: break;
            }
            n("    movq rax, xmm0\n");
        } else {
            /* int path: RHS→push, LHS→rax, pop→rbx */
            emit_expr(e->binary.rhs, cg); n("    push rax\n");
            emit_expr(e->binary.lhs, cg); n("    pop rbx\n");
            switch (e->op) {
                case TOK_PLUS:  n("    add rax, rbx\n"); break;
                case TOK_MINUS: n("    sub rax, rbx\n"); break;
                case TOK_STAR:  n("    imul rax, rbx\n"); break;
                case TOK_SLASH: n("    cqo\n    idiv rbx\n"); break;
                case TOK_EQEQ:  n("    cmp rax, rbx\n    sete al\n    movzx rax, al\n"); break;
                case TOK_NOTEQ: n("    cmp rax, rbx\n    setne al\n    movzx rax, al\n"); break;
                case TOK_LT:    n("    cmp rax, rbx\n    setl al\n    movzx rax, al\n"); break;
                case TOK_GT:    n("    cmp rax, rbx\n    setg al\n    movzx rax, al\n"); break;
                case TOK_LTEQ:  n("    cmp rax, rbx\n    setle al\n    movzx rax, al\n"); break;
                case TOK_GTEQ:  n("    cmp rax, rbx\n    setge al\n    movzx rax, al\n"); break;
                default: break;
            }
        }
        break;
    }

    /* ── unary ────────────────────────────────────── */
    case EXPR_UNARY:
        emit_expr(e->unary.operand, cg);
        if (e->op == TOK_MINUS && is_float(e)) {
            n("    movq xmm0, rax\n");
            n("    mov rax, 0x8000000000000000\n");
            n("    movq xmm1, rax\n");
            n("    xorpd xmm0, xmm1\n");
            n("    movq rax, xmm0\n");
        } else if (e->op == TOK_MINUS) {
            n("    neg rax\n");
        }
        break;

    /* ── function call ────────────────────────────── */
    case EXPR_CALL: {
        const char *nm = e->call.callee->kind == EXPR_IDENT ? e->call.callee->ident : NULL;
        Fn *f = nm ? fn_find(nm) : NULL;
        int na = e->call.arg_count;
        /* evaluate args R→L, push to stack */
        flush_xmm();
        for (int i = na - 1; i >= 0; i--) { emit_expr(e->call.args[i], cg); n("    push rax\n"); }
        /* pop into registers: float→XMM, int→GP */
        const char *gr[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
        int gi = 0, xi = 0;
        for (int i = 0; i < na; i++) {
            if (is_float(e->call.args[i])) {
                n("    pop rax\n    movq xmm%d, rax\n", xi++);
            } else if (gi < 6) {
                n("    pop %s\n", gr[gi++]);
            } else {
                n("    pop rax\n"); /* spill */
            }
        }
        if (f && f->is_vararg) n("    mov eax, %d\n", xi); else n("    xor rax, rax\n");
        n("    call %s\n", f ? f->mangled : (nm ? nm : "???"));
        if (f && f->ret == TY_F64) n("    movq rax, xmm0  # float return\n");
        break;
    }

    /* ── method call ──────────────────────────────── */
    case EXPR_METHOD: {
        Fn *f = fn_find(e->method.method);
        Ty ret = f ? f->ret : TY_I32;
        /* push extra args R→L, then self */
        flush_xmm();
        for (int i = e->method.arg_count - 1; i >= 0; i--) { emit_expr(e->method.args[i], cg); n("    push rax\n"); }
        emit_expr(e->method.base, cg); n("    push rax\n");
        /* pop: self→rdi, args→rsi,rdx,... */
        int nargs = 1 + e->method.arg_count;
        if (nargs >= 1) n("    pop rdi\n");
        if (nargs >= 2) n("    pop rsi\n");
        if (nargs >= 3) n("    pop rdx\n");
        n("    xor rax, rax\n    call %s\n", f ? f->mangled : e->method.method);
        if (ret == TY_F64) n("    movq rax, xmm0\n");
        break;
    }

    /* ── struct field access (base.field) ──────────── */
    case EXPR_FIELD:
        emit_expr(e->field.base, cg);
        /* Look up field in struct table */
        { int found = 0;
        for (int si = 0; si < nsdef && !found; si++) {
            for (int i = 0; i < sdefs[si].nf && !found; i++) {
                if (!strcmp(e->field.field, sdefs[si].fields[i])) {
                    n("    mov rax, [rax + %d]\n", i * 8);
                    found = 1;
                }
            }
        }}
        break;

    /* ── struct literal ───────────────────────────── */
    case EXPR_STRUCT_LIT: {
        /* Scratch at bottom of frame: [rbp-256]..[rbp-160] */
        int base = 256 - cg->struct_off;
        cg->struct_off = (cg->struct_off + 32) % 96;
        for (int i = 0; i < e->struct_lit.field_count; i++) {
            emit_expr(e->struct_lit.fields[i].val, cg);
            n("    mov [rbp - %d], rax\n", base - i * 8);
        }
        n("    lea rax, [rbp - %d]\n", base);
        break;
    }

    /* ── array literal ───────────────────────────── */
    case EXPR_ARRAY_LIT: {
        int count = e->array_lit.count;
        int sz = count * 8;
        int base = 256 - cg->struct_off;
        cg->struct_off = (cg->struct_off + sz + 16) % 96;
        for (int i = 0; i < count; i++) {
            emit_expr(e->array_lit.items[i], cg);
            n("    mov [rbp - %d], rax\n", base - i * 8);
        }
        n("    lea rax, [rbp - %d]\n", base);
        break;
    }

    /* ── array index ─────────────────────────────── */
    case EXPR_INDEX: {
        emit_expr(e->index.base, cg);
        n("    push rax\n");
        emit_expr(e->index.index, cg);
        n("    pop rbx\n");
        n("    mov rax, [rbx + rax*8]\n");
        break;
    }

    default:
        n("    xor rax, rax\n");
        break;
    }
}

/* ═══════════════════════════════════════════════════════
   STATEMENT EMITTER
   ═══════════════════════════════════════════════════════ */

static void emit_stmt(NifStmt *s, NifCodegen *cg) {
    if (!s) return;

    switch (s->kind) {

    /* ── block ────────────────────────────────────── */
    case STMT_BLOCK:
        for (int i = 0; i < s->block.count; i++) emit_stmt(s->block.stmts[i], cg);
        break;

    /* ── expression statement ─────────────────────── */
    case STMT_EXPR:
        emit_expr(s->expr.expr, cg);
        break;

    /* ── var decl ─────────────────────────────────── */
    case STMT_VAR: {
        Ty t = s->var.type ? ty_of_type(s->var.type)
               : s->var.init ? expr_ty(s->var.init) : TY_I32;
        Var *v = var_add(s->var.name, t);
        /* track element type for array/pointer variables */
        if (s->var.init && s->var.init->kind == EXPR_ARRAY_LIT && s->var.init->array_lit.count > 0)
            v->elem = expr_ty(s->var.init->array_lit.items[0]);
        if (s->var.init) emit_expr(s->var.init, cg); else n("    xor rax, rax\n");
        n("    mov [rbp%d], rax\n", v->off);
        /* cache in register */
        if (t == TY_F64) {
            int r = xmm_alloc(s->var.name);
            if (r >= 0) { v->rx = r; n("    movq xmm%d, rax\n", r); }
        } else {
            int r = gp_alloc(s->var.name);
            if (r >= 0) { v->rg = r; n("    mov %s, rax\n", gp_name(r)); }
        }
        break;
    }

    /* ── assignment ────────────────────────────────── */
    case STMT_ASSIGN: {
        Ty rhs_ty = expr_ty(s->assign.rhs);
        emit_expr(s->assign.rhs, cg);
        if (s->assign.lhs->kind == EXPR_IDENT) {
            Var *v = var_add(s->assign.lhs->ident, rhs_ty);
            n("    mov [rbp%d], rax\n", v->off);
            if (rhs_ty == TY_F64) {
                int r = xmm_alloc(s->assign.lhs->ident);
                if (r >= 0) n("    movq xmm%d, rax\n", r);
            } else {
                int r = gp_alloc(s->assign.lhs->ident);
                if (r >= 0) n("    mov %s, rax\n", gp_name(r));
            }
        } else if (s->assign.lhs->kind == EXPR_INDEX) {
            /* a[i] = rhs */
            n("    push rax\n");                     /* save rhs */
            emit_expr(s->assign.lhs->index.base, cg); /* RAX = base pointer */
            n("    push rax\n");
            emit_expr(s->assign.lhs->index.index, cg);/* RAX = index */
            n("    pop rbx\n");                      /* rbx = base */
            n("    pop rcx\n");                      /* rcx = rhs */
            n("    mov [rbx + rax*8], rcx\n");      /* *(base + idx*8) = rhs */
        }
        break;
    }

    /* ── return ───────────────────────────────────── */
    case STMT_RETURN:
        if (s->ret.value) emit_expr(s->ret.value, cg);
        n("    add rsp, 1024\n    pop r15\n    pop r14\n    pop r13\n    pop r12\n    leave\n    ret\n");
        break;

    /* ── if / else ────────────────────────────────── */
    case STMT_IF: {
        int le = L(), lx = L();
        emit_expr(s->if_stmt.cond, cg);
        n("    test rax, rax\n    jz .L%d\n", le);
        emit_stmt(s->if_stmt.then_body, cg);
        if (s->if_stmt.else_body) n("    jmp .L%d\n", lx);
        n(".L%d:\n", le);
        if (s->if_stmt.else_body) { emit_stmt(s->if_stmt.else_body, cg); n(".L%d:\n", lx); }
        break;
    }

    /* ── for (i in n) — compiled as while i < n ──── */
    case STMT_FOR: {
        /* var = 0 */
        const char *v = s->for_stmt.var;
        Var *lv = var_add(v, TY_I32);
        n("    xor rax, rax\n");
        n("    mov [rbp%d], rax\n", lv->off);
        int rg = gp_alloc(v);
        if (rg >= 0) n("    mov %s, rax\n", gp_name(rg));

        int ls = L(), le = L();
        loop_start[loop_depth] = ls;
        loop_end[loop_depth] = le;
        loop_depth++;

        n(".L%d:\n", ls);
        /* condition: var < iter */
        emit_expr(s->for_stmt.iter, cg);  /* RAX = iter */
        n("    push rax\n");
        /* read var */
        { Var *rv = var_find(v);
          if (rv && rv->rg >= 0) n("    mov rax, %s\n", gp_name(rv->rg));
          else n("    mov rax, [rbp%d]\n", lv->off); }
        n("    pop rbx\n");
        n("    cmp rax, rbx\n    setl al\n    movzx rax, al\n");
        n("    test rax, rax\n    jz .L%d\n", le);

        emit_stmt(s->for_stmt.body, cg);

        /* var = var + 1 */
        { Var *rv = var_find(v);
          if (rv && rv->rg >= 0) n("    mov rax, %s\n", gp_name(rv->rg));
          else n("    mov rax, [rbp%d]\n", lv->off); }
        n("    add rax, 1\n");
        n("    mov [rbp%d], rax\n", lv->off);
        { int r = gp_alloc(v); if (r >= 0) n("    mov %s, rax\n", gp_name(r)); }

        n("    jmp .L%d\n", ls);
        n(".L%d:\n", le);
        loop_depth--;
        break;
    }

    /* ── while ────────────────────────────────────── */
    case STMT_WHILE: {
        int ls = L(), le = L();
        loop_start[loop_depth] = ls;
        loop_end[loop_depth] = le;
        loop_depth++;
        n(".L%d:\n", ls);
        cg->force_memory = 1;
        emit_expr(s->while_stmt.cond, cg);
        cg->force_memory = 0;
        n("    test rax, rax\n    jz .L%d\n", le);
        emit_stmt(s->while_stmt.body, cg);
        n("    jmp .L%d\n", ls);
        n(".L%d:\n", le);
        loop_depth--;
        break;
    }

    /* ── break ───────────────────────────────────── */
    case STMT_BREAK:
        if (loop_depth > 0) n("    jmp .L%d\n", loop_end[loop_depth - 1]);
        break;

    /* ── continue ────────────────────────────────── */
    case STMT_CONTINUE:
        if (loop_depth > 0) n("    jmp .L%d\n", loop_start[loop_depth - 1]);
        break;

    default: break;
    }
}

/* ═══════════════════════════════════════════════════════
   FUNCTION EMITTER
   ═══════════════════════════════════════════════════════ */

static void emit_fn(NifDecl *d, NifCodegen *cg) {
    if (!d->fn.body) return;
    nv = 0; frame = 24;
    cg->struct_off = 0;
    loop_depth = 0;
    Fn *f = fn_find(d->fn.name);
    const char *nm = f ? f->mangled : d->fn.name;
    n(".global %s\n%s:\n    push rbp\n    mov rbp, rsp\n", nm, nm);
    n("    push r12\n    push r13\n    push r14\n    push r15\n    sub rsp, 1024\n");

    /* receive parameters */
    const char *gr[] = {"rdi", "rsi", "rdx", "rcx", "r8", "r9"};
    int gi = 0, xi = 0;
    for (int i = 0; i < d->fn.param_count; i++) {
        Ty t = d->fn.params[i].type ? ty_of_type(d->fn.params[i].type) : TY_I32;
        Var *v = var_add(d->fn.params[i].name, t);
        if (t == TY_F64 && xi < 8) {
            n("    movq [rbp%d], xmm%d\n", v->off, xi++);
        } else if (gi < 6) {
            n("    mov [rbp%d], %s\n", v->off, gr[gi++]);
        }
    }

    emit_stmt(d->fn.body, cg);
    flush_xmm();

    /* return value + restore */
    if (f && f->ret == TY_F64) n("    movq xmm0, rax\n");
    n("    add rsp, 1024\n    pop r15\n    pop r14\n    pop r13\n    pop r12\n    leave\n    ret\n");
}

/* ═══════════════════════════════════════════════════════
   MODULE EMITTER (two-pass)
   ═══════════════════════════════════════════════════════ */

void nif_codegen_x64_emit(NifCodegen *cg, NifModule *m, FILE *o) {
    out = o; lbl = 0; nstrs = 0; strs = NULL;
    nfn = 0; fns = NULL;

    /* ── Pass 1: function symbol table ───────────── */
    for (NifDecl *d = m->decls; d; d = d->next) {
        if (d->kind == DECL_EXTERN) {
            Ty ret = d->fn.ret_type ? ty_of_type(d->fn.ret_type) : TY_I32;
            bool va = 0;
            for (int i = 0; i < d->fn.param_count; i++)
                if (!strcmp(d->fn.params[i].name, "...")) va = 1;
            fn_add(d->fn.name, ret, true, va);
        }
        if (d->kind == DECL_FN) {
            Ty ret = d->fn.ret_type ? ty_of_type(d->fn.ret_type) : TY_I32;
            fn_add(d->fn.name, ret, false, false);
        }
        if (d->kind == DECL_IMPL) {
            for (NifDecl *m2 = d->impl.methods; m2; m2 = m2->next) {
                Ty ret = m2->fn.ret_type ? ty_of_type(m2->fn.ret_type) : TY_I32;
                fn_add(m2->fn.name, ret, false, false);
            }
        }
        /* record struct definitions */
        if (d->kind == DECL_STRUCT) {
            sdefs = realloc(sdefs, (nsdef + 1) * sizeof(StructDef));
            StructDef *sd = &sdefs[nsdef++];
            sd->name = d->struct_decl.name;
            sd->nf = d->struct_decl.field_count;
            sd->fields = malloc(sd->nf * sizeof(char *));
            for (int i = 0; i < sd->nf; i++) sd->fields[i] = d->struct_decl.fields[i].name;
        }
    }

    /* ── Pass 2: emit ────────────────────────────── */
    n("# Niflang v0.7 → x64\n.intel_syntax noprefix\n.section .text\n\n");
    for (NifDecl *d = m->decls; d; d = d->next) {
        if (d->kind == DECL_EXTERN) continue;
        if (d->kind == DECL_IMPL) {
            if (d->impl.target_type && d->impl.target_type->kind == TYPE_NAMED)
                for (NifDecl *s = m->decls; s; s = s->next)
                    if (s->kind == DECL_STRUCT && !strcmp(s->struct_decl.name, d->impl.target_type->name)) {
                        nf = s->struct_decl.field_count;
                        fields = malloc(nf * sizeof(char *));
                        for (int i = 0; i < nf; i++) fields[i] = s->struct_decl.fields[i].name;
                        break;
                    }
            for (NifDecl *m2 = d->impl.methods; m2; m2 = m2->next) emit_fn(m2, cg);
            free(fields); fields = NULL; nf = 0;
        }
        if (d->kind == DECL_FN) emit_fn(d, cg);
    }

    /* string literals */
    if (nstrs) {
        n(".section .rodata\n");
        for (int i = 0; i < nstrs; i++) {
            n(".str%d: .asciz \"", i + 1);
            for (const char *s = strs[i]; *s; s++) {
                if (*s == '\n') n("\\n");
                else if (*s == '"') n("\\\"");
                else if (*s == '\\') n("\\\\");
                else putc(*s, out);
            }
            n("\"\n");
            free(strs[i]);
        }
        free(strs);
        n(".section .text\n");
    }

    /* cleanup */
    for (int i = 0; i < nfn; i++) free((void *)fns[i].mangled);
    free(fns); fns = NULL; nfn = 0;
    for (int i = 0; i < nsdef; i++) free(sdefs[i].fields);
    free(sdefs); sdefs = NULL; nsdef = 0;
    free(vars); vars = NULL; nv = 0;
}

void nif_codegen_x64_init(NifCodegen *cg, NifArena *a, NifIntern *in, NifErrorList *er) {
    memset(cg, 0, sizeof(*cg));
    cg->arena = a; cg->intern = in; cg->errors = er;
}
