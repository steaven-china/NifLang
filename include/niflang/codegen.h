#ifndef NIF_CODEGEN_H
#define NIF_CODEGEN_H

#include "niflang/core.h"
#include "niflang/ast.h"

/* Type tracking entry */
typedef struct {
    const char *name;
    const char *ct;
    bool        is_struct;  /* true if this is a struct type (needs auto-&) */
} VarType;

typedef struct {
    VarType *items;
    int      count;
    int      cap;
} VarTypeMap;

/* Codegen plugin interface */
typedef struct NifCodegen NifCodegen;

typedef void (*NifCodegenInitFn)(NifCodegen *cg, NifArena *arena, NifIntern *intern, NifErrorList *errors);
typedef void (*NifCodegenEmitFn)(NifCodegen *cg, NifModule *m, FILE *output);

typedef struct {
    NifCodegenInitFn init;
    NifCodegenEmitFn emit;
} NifCodegenVTable;

struct NifCodegen {
    NifCodegenVTable *vtable;
    NifArena    *arena;
    NifIntern   *intern;
    NifErrorList *errors;
    FILE        *out;
    int          indent;
    bool         in_fn_body;  /* true when emitting function body block */
    bool         fn_ret;      /* true if current function returns non-void */
    bool         force_memory; /* force memory reads (for loop conditions) */
    int          struct_off;  /* rotating offset for struct literal scratch */
    VarTypeMap   types;       /* variable type tracking */
};

void nif_codegen_c_init(NifCodegen *cg, NifArena *arena, NifIntern *intern, NifErrorList *errors);
void nif_codegen_c_emit(NifCodegen *cg, NifModule *m, FILE *out);
void nif_codegen_x64_init(NifCodegen *cg, NifArena *arena, NifIntern *intern, NifErrorList *errors);
void nif_codegen_x64_emit(NifCodegen *cg, NifModule *m, FILE *out);
void nif_codegen_ir_init(NifCodegen *cg, NifArena *arena, NifIntern *intern, NifErrorList *errors);
void nif_codegen_ir_emit(NifCodegen *cg, NifModule *m, FILE *out);

#endif /* NIF_CODEGEN_H */
