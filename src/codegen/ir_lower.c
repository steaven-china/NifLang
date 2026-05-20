/* AST → IR lowering — translates NifExpr/NifStmt to IR instructions */

#include "niflang/ir.h"
#include "niflang/ast.h"
#include "niflang/codegen.h"
#include <string.h>
#include <stdlib.h>

/* ── context ────────────────────────────────────────── */
typedef struct {
    IRFunc *fn;           /* current IR function */
    /* variable → vreg mapping */
    struct { const char *name; int vreg; int offset; } *vars;
    int nvar;
    /* struct fields for current impl */
    const char **fields; int nf;
    /* loop labels */
    int loop_start[32], loop_end[32], loop_depth;
} IRCtx;

static int ctx_var_vreg(IRCtx *c, const char *n) {
    for (int i = 0; i < c->nvar; i++)
        if (!strcmp(c->vars[i].name, n)) return c->vars[i].vreg;
    return -1;
}

static int ctx_var_offset(IRCtx *c, const char *n) {
    for (int i = 0; i < c->nvar; i++)
        if (!strcmp(c->vars[i].name, n)) return c->vars[i].offset;
    return -1;
}

static int ctx_add_var(IRCtx *c, const char *n, int offset) {
    c->vars = realloc(c->vars, (c->nvar + 1) * sizeof(*c->vars));
    int v = ir_new_vreg(c->fn);
    c->vars[c->nvar++] = (typeof(c->vars[0])){n, v, offset};
    return v;
}

/* forward */
static int lower_expr(NifExpr *e, IRCtx *c);
static void lower_stmt(NifStmt *s, IRCtx *c);

/* ── type helpers ──────────────────────────────────── */
static bool is_float(NifExpr *e) {
    if (!e) return false;
    switch (e->kind) {
    case EXPR_FLOAT: return true;
    case EXPR_BINARY: return is_float(e->binary.lhs) || is_float(e->binary.rhs);
    case EXPR_IDENT: { int v = ctx_var_vreg(c, e->ident); (void)v; return false; }
    case EXPR_CALL: return false; /* assume int */
    default: return false;
    }
}

/* ═══════════════════════════════════════════════════
   EXPRESSION LOWERING  →  returns vreg holding result
   ═══════════════════════════════════════════════════ */

static int lower_expr(NifExpr *e, IRCtx *c) {
    if (!e) return ir_new_vreg(c->fn);

    switch (e->kind) {

    case EXPR_INT: {
        int r = ir_new_vreg(c->fn);
        ir_mov(c->fn, r, VIMM(e->i64));
        return r;
    }

    case EXPR_FLOAT: {
        int r = ir_new_vreg(c->fn);
        uint64_t bits; memcpy(&bits, &e->f64, 8);
        ir_mov(c->fn, r, VIMM((int64_t)bits));
        return r;
    }

    case EXPR_IDENT: {
        /* check struct fields first */
        if (c->nf > 0 && c->fields)
            for (int i = 0; i < c->nf; i++)
                if (!strcmp(e->ident, c->fields[i])) {
                    int r = ir_new_vreg(c->fn);
                    int self_vreg = ctx_var_vreg(c, "self");
                    ir_emit(c->fn, IR_MOV, VFREG(r),
                        VMEM(ctx_var_offset(c, "self") + i * 8), VIMM(0), "field");
                    return r;
                }
        /* regular variable */
        int v = ctx_var_vreg(c, e->ident);
        if (v < 0) {
            int r = ir_new_vreg(c->fn);
            int off = ctx_var_offset(c, e->ident);
            ir_emit(c->fn, IR_MOV, VFREG(r), VMEM(off), VIMM(0), "load");
            return r;
        }
        return v;
    }

    case EXPR_BINARY: {
        int lhs = lower_expr(e->binary.lhs, c);
        int rhs = lower_expr(e->binary.rhs, c);
        int result = ir_new_vreg(c->fn);
        bool fl = is_float(e);
        
        if (fl) {
            /* float op: convert int operands first */
            int lv = lhs, rv = rhs;
            if (!is_float(e->binary.lhs)) {
                lv = ir_new_vreg(c->fn);
                ir_emit(c->fn, IR_CVTIF, VFREG(lv), VFREG(lhs), VIMM(0), "int→float");
            }
            if (!is_float(e->binary.rhs)) {
                rv = ir_new_vreg(c->fn);
                ir_emit(c->fn, IR_CVTIF, VFREG(rv), VFREG(rhs), VIMM(0), "int→float");
            }
            IROp op = IR_ADDF;
            switch (e->op) {
            case TOK_PLUS: op = IR_ADDF; break;
            case TOK_MINUS: op = IR_SUBF; break;
            case TOK_STAR: op = IR_MULF; break;
            case TOK_SLASH: op = IR_DIVF; break;
            default: break;
            }
            ir_emit(c->fn, op, VFREG(result), VFREG(lv), VFREG(rv), NULL);
        } else {
            IROp op = IR_ADD;
            switch (e->op) {
            case TOK_PLUS: op = IR_ADD; break;
            case TOK_MINUS: op = IR_SUB; break;
            case TOK_STAR: op = IR_MUL; break;
            case TOK_SLASH: op = IR_DIV; break;
            case TOK_EQEQ: op = IR_CMP_EQ; break;
            case TOK_NOTEQ: op = IR_CMP_NE; break;
            case TOK_LT: op = IR_CMP_LT; break;
            case TOK_GT: op = IR_CMP_GT; break;
            case TOK_LTEQ: op = IR_CMP_LE; break;
            case TOK_GTEQ: op = IR_CMP_GE; break;
            default: break;
            }
            ir_emit(c->fn, op, VFREG(result), VFREG(lhs), VFREG(rhs), NULL);
        }
        return result;
    }

    case EXPR_CALL: {
        /* evaluate args */
        int na = e->call.arg_count;
        int *args = na ? malloc(na * sizeof(int)) : NULL;
        for (int i = 0; i < na; i++) args[i] = lower_expr(e->call.args[i], c);
        
        const char *fn = e->call.callee->kind == EXPR_IDENT ? e->call.callee->ident : "???";
        int result = ir_new_vreg(c->fn);
        /* simplified: just mark as call — real arg passing needs ABI lowering */
        ir_emit(c->fn, IR_CALL, VFREG(result),
            (IRValue){.kind=V_FUNC, .func=fn}, VIMM(na), NULL);
        free(args);
        return result;
    }

    default:
        return ir_new_vreg(c->fn); /* dummy */
    }
}

/* ═══════════════════════════════════════════════════
   STATEMENT LOWERING
   ═══════════════════════════════════════════════════ */

static void lower_stmt(NifStmt *s, IRCtx *c) {
    if (!s) return;

    switch (s->kind) {

    case STMT_BLOCK:
        for (int i = 0; i < s->block.count; i++)
            lower_stmt(s->block.stmts[i], c);
        break;

    case STMT_VAR: {
        int init_vreg = s->var.init ? lower_expr(s->var.init, c) : -1;
        int off = -48 - c->nvar * 8; /* simplified offset */
        int v = ctx_add_var(c, s->var.name, off);
        if (init_vreg >= 0)
            ir_emit(c->fn, IR_MOV, VMEM(off), VFREG(init_vreg), VIMM(0), "store var");
        break;
    }

    case STMT_ASSIGN:
        if (s->assign.lhs->kind == EXPR_IDENT) {
            int rhs = lower_expr(s->assign.rhs, c);
            int off = ctx_var_offset(c, s->assign.lhs->ident);
            if (off != -1 << 31) /* hack: check valid */
                ir_emit(c->fn, IR_MOV, VMEM(off), VFREG(rhs), VIMM(0), "assign");
        }
        break;

    case STMT_RETURN: {
        int r = s->ret.value ? lower_expr(s->ret.value, c) : 0;
        ir_emit1(c->fn, IR_RET, VFREG(r), "return");
        break;
    }

    case STMT_WHILE: {
        int ls = ir_new_label(c->fn), le = ir_new_label(c->fn);
        c->loop_start[c->loop_depth] = ls;
        c->loop_end[c->loop_depth] = le;
        c->loop_depth++;

        ir_emit1(c->fn, IR_LABEL, VLAB(ls), "while cond");
        int cond = lower_expr(s->while_stmt.cond, c);
        ir_emit1(c->fn, IR_JZ, VLAB(le), NULL); /* simplified */
        lower_stmt(s->while_stmt.body, c);
        ir_emit1(c->fn, IR_JMP, VLAB(ls), "loop");
        ir_emit1(c->fn, IR_LABEL, VLAB(le), "while end");
        
        c->loop_depth--;
        break;
    }

    default: break;
    }
}

/* ═══════════════════════════════════════════════════
   TOP-LEVEL ENTRY
   ═══════════════════════════════════════════════════ */

IRFunc *lower_function(NifDecl *d) {
    IRCtx c = {0};
    c.fn = ir_func_new(d->fn.name);

    /* parameters */
    for (int i = 0; i < d->fn.param_count; i++) {
        int off = -40 - i * 8;
        int v = ctx_add_var(&c, d->fn.params[i].name, off);
        /* param read from stack (already stored by caller) */
        (void)v;
    }

    lower_stmt(d->fn.body, &c);
    free(c.vars);
    return c.fn;
}
