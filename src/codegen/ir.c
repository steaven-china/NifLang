/* niflang IR — minimal three-address code (C implementation)
 * Designed so that the same logic can be ported to Niflang later:
 *   - Flat arrays (IRInst*), no linked lists
 *   - Virtual registers are just ints
 *   - Labels are ints
 */

#include "niflang/ir.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

static char *_strdup(const char *s) {
    if (!s) return NULL;
    size_t l = strlen(s) + 1;
    char *c = malloc(l);
    memcpy(c, s, l);
    return c;
}

IRFunc *ir_func_new(const char *name) {
    IRFunc *f = calloc(1, sizeof(IRFunc));
    f->name = _strdup(name);
    f->cap = 64;
    f->insts = calloc(f->cap, sizeof(IRInst));
    f->next_vreg = 1;
    f->next_label = 1;
    return f;
}

void ir_func_free(IRFunc *f) {
    for (int i = 0; i < f->ninst; i++) free(f->insts[i].comment);
    free(f->insts);
    free(f->name);
    free(f);
}

int ir_new_vreg(IRFunc *f) { return f->next_vreg++; }
int ir_new_label(IRFunc *f) { return f->next_label++; }

static void ir_grow(IRFunc *f) {
    if (f->ninst >= f->cap) {
        f->cap *= 2;
        f->insts = realloc(f->insts, f->cap * sizeof(IRInst));
    }
}

void ir_emit(IRFunc *f, IROp op, IRValue dst, IRValue s1, IRValue s2, const char *cmt) {
    ir_grow(f);
    IRInst *ir = &f->insts[f->ninst++];
    ir->op = op;
    ir->dst = dst;
    ir->src1 = s1;
    ir->src2 = s2;
    ir->comment = cmt ? _strdup(cmt) : NULL;
}

void ir_emit1(IRFunc *f, IROp op, IRValue a1, const char *cmt) {
    ir_emit(f, op, a1, VIMM(0), VIMM(0), cmt);
}

/* ── dump ──────────────────────────────────────────── */
static const char *op_names[] = {
    [IR_MOV]="mov", [IR_ADD]="add", [IR_SUB]="sub", [IR_MUL]="mul", [IR_DIV]="div",
    [IR_ADDF]="addf",[IR_SUBF]="subf",[IR_MULF]="mulf",[IR_DIVF]="divf",
    [IR_NEG]="neg", [IR_NEGF]="negf",
    [IR_CMP_LT]="cmplt",[IR_CMP_GT]="cmpgt",[IR_CMP_LE]="cmple",[IR_CMP_GE]="cmpge",
    [IR_CMP_EQ]="cmpeq",[IR_CMP_NE]="cmpne",[IR_CMPF]="cmpf",
    [IR_CVTIF]="cvtif",[IR_CALL]="call",[IR_RET]="ret",
    [IR_JMP]="jmp",[IR_JZ]="jz",[IR_LABEL]="label",
    [IR_PUSH]="push",[IR_POP]="pop",
};

static void ir_print_val(IRValue v, FILE *out) {
    switch (v.kind) {
    case V_CONST: fprintf(out, "%lld", (long long)v.i64); break;
    case V_VREG:  fprintf(out, "%%%d", v.vreg); break;
    case V_MEM:   fprintf(out, "[rbp%+d]", v.offset); break;
    case V_LABEL: fprintf(out, ".L%d", v.label); break;
    case V_FUNC:  fprintf(out, "@%s", v.func); break;
    }
}

void ir_dump(IRFunc *f, FILE *out) {
    fprintf(out, "function %s:\n", f->name);
    for (int i = 0; i < f->ninst; i++) {
        IRInst *ir = &f->insts[i];
        fprintf(out, "  %-6s ", op_names[ir->op]);
        if (ir->op == IR_LABEL) {
            ir_print_val(ir->dst, out);
        } else if (ir->op == IR_JMP || ir->op == IR_JZ) {
            ir_print_val(ir->dst, out);
        } else if (ir->op == IR_RET) {
            ir_print_val(ir->dst, out);
        } else if (ir->op == IR_CALL) {
            ir_print_val(ir->dst, out); fputs(", ", out);
            ir_print_val(ir->src1, out);
        } else {
            ir_print_val(ir->dst, out);
            if (ir->src1.kind != V_CONST || ir->src1.i64 != 0) {
                fputs(", ", out); ir_print_val(ir->src1, out);
            }
            if (ir->src2.kind != V_CONST || ir->src2.i64 != 0) {
                fputs(", ", out); ir_print_val(ir->src2, out);
            }
        }
        if (ir->comment) fprintf(out, "  ; %s", ir->comment);
        fputc('\n', out);
    }
}
