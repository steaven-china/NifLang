/* IR → x64 emitter (proof of concept) */

#include "niflang/ir.h"
#include <stdio.h>
#include <stdlib.h>

static void emit_x64(IRFunc *f, FILE *out) {
    fprintf(out, ".global %s\n%s:\n", f->name, f->name);
    fprintf(out, "    push rbp\n    mov rbp, rsp\n    sub rsp, 128\n");

    for (int i = 0; i < f->ninst; i++) {
        IRInst *ir = &f->insts[i];
        switch (ir->op) {
        case IR_LABEL:
            fprintf(out, ".L%d:\n", ir->dst.label);
            break;
        case IR_MOV:
            if (ir->dst.kind == V_VREG && ir->src1.kind == V_CONST)
                fprintf(out, "    mov rax, %lld  # %%r%d\n", (long long)ir->src1.i64, ir->dst.vreg);
            else if (ir->dst.kind == V_VREG && ir->src1.kind == V_VREG)
                fprintf(out, "    mov rax, rbx  # %%r%d ← %%r%d (simplified)\n", ir->dst.vreg, ir->src1.vreg);
            break;
        case IR_ADD:
            fprintf(out, "    mov rax, rbx  # %%r%d + %%r%d → %%r%d\n",
                ir->src1.vreg, ir->src2.vreg, ir->dst.vreg);
            fprintf(out, "    add rax, rbx\n");
            break;
        case IR_RET:
            fprintf(out, "    mov rax, %lld\n", (long long)ir->dst.i64);
            fprintf(out, "    leave\n    ret\n");
            break;
        default: break;
        }
    }
    fprintf(out, "    leave\n    ret\n");
}

#ifdef IR_TEST
int main() {
    IRFunc *f = ir_func_new("test");
    int r1 = ir_new_vreg(f);
    int r2 = ir_new_vreg(f);
    int r3 = ir_new_vreg(f);

    ir_mov(f, r1, VIMM(42));
    ir_mov(f, r2, VIMM(10));
    ir_emit(f, IR_ADD, VFREG(r3), VFREG(r1), VFREG(r2), "r3 = r1 + r2");
    ir_emit1(f, IR_RET, VFREG(r3), "return r3");

    ir_dump(f, stdout);
    printf("\n== x64 ==\n");
    emit_x64(f, stdout);

    ir_func_free(f);
    return 0;
}
#endif
