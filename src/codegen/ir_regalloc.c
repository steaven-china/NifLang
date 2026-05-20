/* Linear scan register allocator
 * Computes live intervals, assigns physical regs, spills when full.
 */

#include "niflang/ir.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ── live interval ─────────────────────────────────── */
typedef struct {
    int vreg;
    int start;   /* first instruction index where vreg is live */
    int end;     /* last instruction index + 1 */
    bool spilled;
    int slot;    /* stack slot offset if spilled */
} Interval;

/* compute live intervals for a function */
static Interval *compute_intervals(IRFunc *f, int *nintv) {
    int max_vreg = f->next_vreg;
    Interval *intv = calloc(max_vreg, sizeof(Interval));

    /* initialize: start=INT_MAX, end=-1 */
    for (int i = 0; i < max_vreg; i++) {
        intv[i].vreg = i;
        intv[i].start = f->ninst + 1;
        intv[i].end = -1;
        intv[i].slot = -1;
    }

    /* scan instructions for uses and defs */
    for (int i = 0; i < f->ninst; i++) {
        IRInst *ir = &f->insts[i];

        /* check dst */
        if (ir->dst.kind == V_VREG) {
            int v = ir->dst.vreg;
            if (i < intv[v].start) intv[v].start = i;
            if (i > intv[v].end) intv[v].end = i;
        }
        /* check src1 */
        if (ir->src1.kind == V_VREG) {
            int v = ir->src1.vreg;
            if (i < intv[v].start) intv[v].start = i;
            if (i > intv[v].end) intv[v].end = i;
        }
        /* check src2 */
        if (ir->src2.kind == V_VREG) {
            int v = ir->src2.vreg;
            if (i < intv[v].start) intv[v].start = i;
            if (i > intv[v].end) intv[v].end = i;
        }
    }

    /* filter out unused vregs */
    int count = 0;
    for (int i = 0; i < max_vreg; i++) {
        if (intv[i].end >= intv[i].start)
            intv[count++] = intv[i];
    }
    *nintv = count;
    return intv;
}

/* sort by start point */
static int intv_cmp(const void *a, const void *b) {
    return ((Interval *)a)->start - ((Interval *)b)->start;
}

/* ── physical register pool ────────────────────────── */
#define N_PREG 8
static const char *preg_name[N_PREG] = {
    "rax", "rbx", "rcx", "rdx", "r8", "r9", "r10", "r11"
};

typedef struct {
    int vreg;     /* which virtual reg occupies this, -1 if free */
    int free_at;  /* instruction index when it becomes free */
} PReg;

/* ── allocator ─────────────────────────────────────── */
typedef struct {
    Interval *intv;
    int nintv;
    int *vreg_to_preg;   /* vreg → preg index, -1 if spilled */
    int *vreg_slot;      /* vreg → stack slot offset, -1 if in register */
    PReg pregs[N_PREG];
    int next_slot;       /* next available stack slot */
} Allocator;

static Allocator *alloc_new(IRFunc *f) {
    Allocator *a = calloc(1, sizeof(Allocator));
    a->intv = compute_intervals(f, &a->nintv);
    qsort(a->intv, a->nintv, sizeof(Interval), intv_cmp);

    a->vreg_to_preg = malloc(f->next_vreg * sizeof(int));
    a->vreg_slot = malloc(f->next_vreg * sizeof(int));
    for (int i = 0; i < f->next_vreg; i++)
        a->vreg_to_preg[i] = a->vreg_slot[i] = -1;

    for (int i = 0; i < N_PREG; i++)
        a->pregs[i].vreg = a->pregs[i].free_at = -1;

    a->next_slot = -48; /* start below callee-saved */
    return a;
}

static void alloc_free(Allocator *a) {
    free(a->intv);
    free(a->vreg_to_preg);
    free(a->vreg_slot);
    free(a);
}

/* expire old intervals: free pregs whose interval ends <= pos */
static void expire(Allocator *a, int pos) {
    for (int p = 0; p < N_PREG; p++) {
        if (a->pregs[p].vreg >= 0 && a->pregs[p].free_at <= pos) {
            a->vreg_to_preg[a->pregs[p].vreg] = -1;
            a->pregs[p].vreg = -1;
        }
    }
}

/* spill at interval: pick the preg whose interval ends latest */
static int spill_candidate(Allocator *a) {
    int worst = 0;
    for (int p = 1; p < N_PREG; p++) {
        if (a->pregs[p].free_at > a->pregs[worst].free_at)
            worst = p;
    }
    return worst;
}

/* assign registers */
static void allocate(Allocator *a) {
    for (int i = 0; i < a->nintv; i++) {
        Interval *iv = &a->intv[i];
        expire(a, iv->start);

        /* find free preg */
        int free_p = -1;
        for (int p = 0; p < N_PREG; p++) {
            if (a->pregs[p].vreg < 0) { free_p = p; break; }
        }

        if (free_p >= 0) {
            /* assign */
            a->pregs[free_p].vreg = iv->vreg;
            a->pregs[free_p].free_at = iv->end + 1;
            a->vreg_to_preg[iv->vreg] = free_p;
        } else {
            /* spill */
            int victim = spill_candidate(a);
            int spilled_vreg = a->pregs[victim].vreg;
            if (spilled_vreg >= 0 && a->intv[spilled_vreg].end > iv->end) {
                /* victim lives longer, spill current */
                iv->spilled = true;
                iv->slot = a->next_slot;
                a->next_slot -= 8;
                a->vreg_slot[iv->vreg] = iv->slot;
            } else {
                /* spill victim */
                a->intv[spilled_vreg].spilled = true;
                a->intv[spilled_vreg].slot = a->next_slot;
                a->next_slot -= 8;
                a->vreg_slot[spilled_vreg] = a->intv[spilled_vreg].slot;
                a->vreg_to_preg[spilled_vreg] = -1;

                a->pregs[victim].vreg = iv->vreg;
                a->pregs[victim].free_at = iv->end + 1;
                a->vreg_to_preg[iv->vreg] = victim;
            }
        }
    }
}

/* ── x64 emission with regalloc ────────────────────── */
static void emit_x64_alloc(IRFunc *f, Allocator *a, FILE *out) {
    fprintf(out, ".intel_syntax noprefix\n.global %s\n%s:\n", f->name, f->name);
    fprintf(out, "    push rbp\n    mov rbp, rsp\n    sub rsp, %d\n",
        128 + (-a->next_slot - 48));

    for (int i = 0; i < f->ninst; i++) {
        IRInst *ir = &f->insts[i];
        int dp = ir->dst.kind == V_VREG ? a->vreg_to_preg[ir->dst.vreg] : -1;
        int s1p = ir->src1.kind == V_VREG ? a->vreg_to_preg[ir->src1.vreg] : -1;
        int s2p = ir->src2.kind == V_VREG ? a->vreg_to_preg[ir->src2.vreg] : -1;
        int ds = ir->dst.kind == V_VREG ? a->vreg_slot[ir->dst.vreg] : -1;
        int s1s = ir->src1.kind == V_VREG ? a->vreg_slot[ir->src1.vreg] : -1;
        int s2s = ir->src2.kind == V_VREG ? a->vreg_slot[ir->src2.vreg] : -1;

        switch (ir->op) {
        case IR_LABEL:
            fprintf(out, ".L%d:\n", ir->dst.label);
            break;

        case IR_MOV: {
            if (ir->src1.kind == V_CONST) {
                if (dp >= 0) fprintf(out, "    mov %s, %lld\n", preg_name[dp], (long long)ir->src1.i64);
                else if (ds >= 0) { fprintf(out, "    mov rax, %lld\n", (long long)ir->src1.i64);
                    fprintf(out, "    mov [rbp%d], rax\n", ds); }
            } else if (ir->src1.kind == V_MEM) {
                if (dp >= 0) fprintf(out, "    mov %s, [rbp%d]\n", preg_name[dp], ir->src1.offset);
                else if (ds >= 0) { fprintf(out, "    mov rax, [rbp%d]\n", ir->src1.offset);
                    fprintf(out, "    mov [rbp%d], rax\n", ds); }
            } else if (ir->src1.kind == V_VREG) {
                if (dp >= 0 && s1p >= 0) fprintf(out, "    mov %s, %s\n", preg_name[dp], preg_name[s1p]);
                else if (dp >= 0 && s1s >= 0) fprintf(out, "    mov %s, [rbp%d]\n", preg_name[dp], s1s);
                else if (ds >= 0 && s1p >= 0) fprintf(out, "    mov [rbp%d], %s\n", ds, preg_name[s1p]);
            }
            break;
        }

        case IR_ADD: {
            if (dp >= 0 && s1p >= 0 && s2p >= 0) {
                if (dp != s1p) fprintf(out, "    mov %s, %s\n", preg_name[dp], preg_name[s1p]);
                fprintf(out, "    add %s, %s\n", preg_name[dp], preg_name[s2p]);
            }
            break;
        }
        case IR_SUB: {
            if (dp >= 0 && s1p >= 0 && s2p >= 0) {
                if (dp != s1p) fprintf(out, "    mov %s, %s\n", preg_name[dp], preg_name[s1p]);
                fprintf(out, "    sub %s, %s\n", preg_name[dp], preg_name[s2p]);
            }
            break;
        }

        case IR_CMP_LT: {
            if (s1p >= 0 && s2p >= 0) {
                fprintf(out, "    cmp %s, %s\n", preg_name[s1p], preg_name[s2p]);
                fprintf(out, "    setl al\n    movzx %s, al\n", dp >= 0 ? preg_name[dp] : "rax");
            }
            break;
        }

        case IR_JZ:
            fprintf(out, "    test %s, %s\n    jz .L%d\n",
                s1p >= 0 ? preg_name[s1p] : "rax",
                s1p >= 0 ? preg_name[s1p] : "rax",
                ir->dst.label);
            break;

        case IR_JMP:
            fprintf(out, "    jmp .L%d\n", ir->dst.label);
            break;

        case IR_RET:
            fprintf(out, "    leave\n    ret\n");
            break;

        default: break;
        }
    }
}

/* ── public API ────────────────────────────────────── */
void ir_alloc_and_emit(IRFunc *f, FILE *out) {
    Allocator *a = alloc_new(f);
    allocate(a);

    /* debug */
    fprintf(stderr, "=== regalloc: %d intervals ===\n", a->nintv);
    for (int i = 0; i < a->nintv; i++) {
        Interval *iv = &a->intv[i];
        int p = a->vreg_to_preg[iv->vreg];
        fprintf(stderr, "  v%%%d: [%d,%d] → %s\n", iv->vreg, iv->start, iv->end,
            iv->spilled ? "SPILL" : (p >= 0 ? preg_name[p] : "???"));
    }

    emit_x64_alloc(f, a, out);
    alloc_free(a);
}
