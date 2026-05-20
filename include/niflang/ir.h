/* niflang IR — minimal three-address code
 * Virtual registers (unlimited), linear instruction stream.
 * Feeds into x64 backend for register allocation + code emission.
 */

#ifndef NIF_IR_H
#define NIF_IR_H

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

/* ── Value ────────────────────────────────────────── */
typedef enum { V_CONST, V_VREG, V_MEM, V_LABEL, V_FUNC } VKind;

typedef struct {
    VKind kind;
    union {
        int64_t i64;        /* V_CONST: integer value */
        double  f64;        /* V_CONST: float value (using i64 bits) */
        int     vreg;       /* V_VREG: virtual register number */
        int     offset;     /* V_MEM: [rbp + offset] */
        int     label;      /* V_LABEL: label id */
        const char *func;   /* V_FUNC: function name */
    };
} IRValue;

#define VIMM(n)   ((IRValue){.kind=V_CONST, .i64=(n)})
#define VFREG(r)  ((IRValue){.kind=V_VREG, .vreg=(r)})
#define VMEM(off) ((IRValue){.kind=V_MEM,  .offset=(off)})
#define VLAB(l)   ((IRValue){.kind=V_LABEL, .label=(l)})

/* ── Opcode ───────────────────────────────────────── */
typedef enum {
    IR_MOV,     /* dst = src */
    IR_ADD, IR_SUB, IR_MUL, IR_DIV,
    IR_ADDF, IR_SUBF, IR_MULF, IR_DIVF,   /* float */
    IR_NEG, IR_NEGF,
    IR_CMP_LT, IR_CMP_GT, IR_CMP_LE, IR_CMP_GE, IR_CMP_EQ, IR_CMP_NE,
    IR_CMPF,    /* float compare, sets flags */
    IR_CVTIF,   /* int→float */
    IR_CALL,    /* call func(args...) → dst */
    IR_RET,
    IR_JMP,     /* jmp label */
    IR_JZ,      /* jz label  (cond in rax) */
    IR_LABEL,   /* label: */
    IR_PUSH, IR_POP,
} IROp;

/* ── Instruction ──────────────────────────────────── */
typedef struct IRInst {
    IROp    op;
    IRValue dst;
    IRValue src1, src2;
    char   *comment;  /* optional debug */
} IRInst;

/* ── IR function ──────────────────────────────────── */
typedef struct {
    char    *name;
    IRInst  *insts;
    int      ninst, cap;
    int      next_vreg;
    int      next_label;
} IRFunc;

/* ── Builder API ──────────────────────────────────── */
IRFunc *ir_func_new(const char *name);
void    ir_func_free(IRFunc *f);

int     ir_new_vreg(IRFunc *f);
int     ir_new_label(IRFunc *f);

/* emit instructions (dst always first) */
void ir_emit(IRFunc *f, IROp op, IRValue dst, IRValue s1, IRValue s2, const char *cmt);
void ir_emit1(IRFunc *f, IROp op, IRValue a1, const char *cmt);

/* shorthand */
static inline void ir_mov(IRFunc *f, int d, IRValue s)  { ir_emit(f, IR_MOV, VFREG(d), s, VIMM(0), NULL); }
static inline void ir_add(IRFunc *f, int d, int a, int b){ ir_emit(f, IR_ADD, VFREG(d), VFREG(a), VFREG(b), NULL); }
static inline void ir_sub(IRFunc *f, int d, int a, int b){ ir_emit(f, IR_SUB, VFREG(d), VFREG(a), VFREG(b), NULL); }
static inline void ir_mul(IRFunc *f, int d, int a, int b){ ir_emit(f, IR_MUL, VFREG(d), VFREG(a), VFREG(b), NULL); }
static inline void ir_call(IRFunc *f, int d, const char *fn, int nargs, int *args) {
    /* simplified: for now just mark as call */;
}

/* dump for debugging */
void ir_dump(IRFunc *f, FILE *out);

#endif // NIF_IR_H
