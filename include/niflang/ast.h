#ifndef NIF_AST_H
#define NIF_AST_H

#include "niflang/core.h"
#include "niflang/tok.h"

/* ================================================================
 * Type representation
 * ================================================================ */

typedef enum {
    TYPE_VOID,
    TYPE_BOOL,
    TYPE_I8, TYPE_I16, TYPE_I32, TYPE_I64,
    TYPE_U8, TYPE_U16, TYPE_U32, TYPE_U64,
    TYPE_F32, TYPE_F64,
    TYPE_STR,
    TYPE_CHAR,
    TYPE_NAMED,     // user-defined type name
    TYPE_PTR,       // *T
    TYPE_REF,       // &T
    TYPE_MUTREF,    // &mut T
    TYPE_ARRAY,     // [T; N]
    TYPE_SLICE,     // []T
    TYPE_FN,        // fn(args...) -> ret
    TYPE_INFER,     // _ (to be inferred)
} NifTypeKind;

typedef struct NifType NifType;
struct NifType {
    NifTypeKind kind;
    NifLoc      loc;
    union {
        const char   *name;        // TYPE_NAMED
        NifType      *inner;       // TYPE_PTR, TYPE_REF, TYPE_MUTREF
        struct {                   // TYPE_ARRAY
            NifType *elem;
            int      size;         // -1 if not specified
        } array;
        struct {                   // TYPE_SLICE
            NifType *elem;
        } slice;
        struct {                   // TYPE_FN
            NifType **params;
            int       param_count;
            NifType  *ret;
        } fn_type;
    };
};

/* ================================================================
 * Expression nodes
 * ================================================================ */

typedef enum {
    EXPR_IDENT,
    EXPR_INT, EXPR_FLOAT, EXPR_STRING, EXPR_CHAR,
    EXPR_BOOL, EXPR_NULL,
    EXPR_BINARY, EXPR_UNARY,
    EXPR_CALL, EXPR_INDEX,
    EXPR_FIELD, EXPR_METHOD,
    EXPR_STRUCT_LIT, EXPR_ARRAY_LIT,
    EXPR_IF,               // ternary: a if cond else b
    EXPR_LAMBDA,
    EXPR_CAST,             // x as Type
} NifExprKind;

typedef struct NifExpr NifExpr;
struct NifExpr {
    NifExprKind kind;
    NifLoc      loc;
    NifType    *type_hint;  // from type checking (or NULL)
    NifTokKind  op;         // for BINARY, UNARY

    union {
        /* Ident */
        const char *ident;

        /* Literals */
        uint64_t    i64;
        double      f64;
        const char *str;

        /* Binary */
        struct { NifExpr *lhs; NifExpr *rhs; } binary;

        /* Unary */
        struct { NifExpr *operand; } unary;

        /* Call */
        struct { NifExpr *callee; NifExpr **args; int arg_count; } call;

        /* Index */
        struct { NifExpr *base; NifExpr *index; } index;

        /* Field */
        struct { NifExpr *base; const char *field; } field;

        /* Method call: obj.method(args) */
        struct { NifExpr *base; const char *method; NifExpr **args; int arg_count; } method;

        /* Struct literal: StructName { field: val, ... } */
        struct { const char *name; struct { const char *name; NifExpr *val; } *fields; int field_count; } struct_lit;

        /* Array literal: [a, b, c] */
        struct { NifExpr **items; int count; } array_lit;

        /* If expression: if cond { then } else { else } */
        struct { NifExpr *cond; NifExpr *then_expr; NifExpr *else_expr; } if_expr;

        /* Lambda: fn(params) -> ret { body } */
        struct { struct NifParam *params; int param_count; NifType *ret; struct NifStmt *body; } lambda;

        /* Cast */
        struct { NifExpr *expr; NifType *target; } cast;
    };
};

/* ================================================================
 * Statement nodes
 * ================================================================ */

typedef struct NifStmt NifStmt;
typedef struct NifParam {
    const char *name;
    NifType    *type;
    NifExpr    *default_val;  // optional
    NifLoc      loc;
} NifParam;

typedef enum {
    STMT_RETURN,
    STMT_IF,
    STMT_WHILE,
    STMT_FOR,
    STMT_SPAWN,
    STMT_SYNC,
    STMT_LOOP,
    STMT_BREAK,
    STMT_CONTINUE,
    STMT_EXPR,      // expression statement
    STMT_ASSIGN,    // lvalue = rvalue
    STMT_VAR,       // let x := expr
    STMT_BLOCK,
} NifStmtKind;

struct NifStmt {
    NifStmtKind kind;
    NifLoc      loc;
    union {
        /* Return */
        struct { NifExpr *value; } ret;

        /* If */
        struct {
            NifExpr *cond;
            NifStmt *then_body;
            NifStmt *else_body;  // NULL if no else
        } if_stmt;

        /* While */
        struct { NifExpr *cond; NifStmt *body; } while_stmt;

        /* For */
        struct {
            const char *var;
            NifExpr    *iter;   // expression to iterate
            NifStmt    *body;
        } for_stmt;

        /* Loop (infinite) */
        struct { NifStmt *body; } loop_stmt;

        /* Break / Continue — no extra data */

        /* Expression as statement */
        struct { NifExpr *expr; } expr;

        /* Assignment */
        struct { NifExpr *lhs; NifExpr *rhs; } assign;

        /* Variable declaration */
        struct {
            const char *name;
            NifType    *type;    // NULL = infer
            NifExpr    *init;    // NULL = uninitialized
            bool        is_mut;
        } var;

        /* Block { ... } */
        struct { NifStmt **stmts; int count; } block;

        /* Spawn { body } */
        struct { NifStmt *body; } spawn_stmt;

        /* Sync — no data */
    };
};

/* ================================================================
 * Top-level declarations
 * ================================================================ */

typedef enum {
    DECL_FN,
    DECL_STRUCT,
    DECL_ENUM,
    DECL_PROTOCOL,
    DECL_CLASS,
    DECL_IMPL,
    DECL_EXTEND,
    DECL_EXTERN,
    DECL_VAR,         // module-level variable
    DECL_MACRO,
    DECL_COMPTIME,
    DECL_IMPORT,
} NifDeclKind;

typedef struct NifDecl NifDecl;
struct NifDecl {
    NifDeclKind kind;
    NifLoc      loc;
    bool        is_pub;     // pub visibility

    union {
        /* Function */
        struct {
            const char *name;
            NifParam   *params;
            int         param_count;
            NifType    *ret_type;
            NifStmt    *body;
        } fn;

        /* Struct */
        struct {
            const char *name;
            struct { const char *name; NifType *type; NifExpr *default_val; } *fields;
            int         field_count;
        } struct_decl;

        /* Enum */
        struct {
            const char *name;
            const char **variants;
            int          variant_count;
        } enum_decl;

        /* Protocol */
        struct {
            const char *name;
            struct { const char *name; NifParam *params; int param_count; NifType *ret; } *methods;
            int         method_count;
        } protocol;

        /* Class */
        struct {
            const char *name;
            const char *parent;        // NULL = no parent
            struct { const char *name; NifType *type; } *fields;
            int         field_count;
            NifDecl    *methods;       // linked list of methods
            NifDecl    *tail;
        } class_decl;

        /* Impl */
        struct {
            NifType *target_type;
            NifDecl *methods;          // linked list
            NifDecl *tail;
            const char **field_names;   // for codegen: struct field names
            int         field_count;
        } impl;

        /* Extend */
        struct {
            NifType *target_type;
            NifDecl *methods;          // linked list
            NifDecl *tail;
        } extend;

        /* Extern block */
        struct {
            const char *abi;           // "C", "Rust", etc.
            NifDecl    *decls;         // linked list
            NifDecl    *tail;
        } extern_block;

        /* Module-level var */
        struct {
            const char *name;
            NifType    *type;
            NifExpr    *init;
            bool        is_mut;
        } global;

        /* Macro */
        struct {
            const char *name;
            NifParam   *params;
            int         param_count;
            NifStmt    *body;          // quote { ... }
        } macro;

        /* Comptime block */
        struct { NifStmt *body; } comptime;

        /* Import */
        struct {
            const char *path;
            const char *alias;         // NULL = no alias
        } import;
    };

    NifDecl *next;  // for linked lists (impl, extern, class methods)
};

/* ================================================================
 * Module (root AST node)
 * ================================================================ */

typedef struct {
    NifDecl    *decls;       // linked list of top-level declarations
    NifDecl    *tail;
    const char *name;
} NifModule;

/* ================================================================
 * AST construction helpers
 * ================================================================ */

NifExpr  *nif_expr_ident(NifArena *a, NifLoc loc, const char *name);
NifExpr  *nif_expr_int(NifArena *a, NifLoc loc, uint64_t val);
NifExpr  *nif_expr_float(NifArena *a, NifLoc loc, double val);
NifExpr  *nif_expr_string(NifArena *a, NifLoc loc, const char *val);
NifExpr  *nif_expr_bool(NifArena *a, NifLoc loc, bool val);
NifExpr  *nif_expr_null(NifArena *a, NifLoc loc);
NifExpr  *nif_expr_binary(NifArena *a, NifLoc loc, NifTokKind op, NifExpr *l, NifExpr *r);
NifExpr  *nif_expr_unary(NifArena *a, NifLoc loc, NifTokKind op, NifExpr *o);
NifExpr  *nif_expr_call(NifArena *a, NifLoc loc, NifExpr *callee, NifExpr **args, int n);
NifExpr  *nif_expr_index(NifArena *a, NifLoc loc, NifExpr *base, NifExpr *idx);
NifExpr  *nif_expr_field(NifArena *a, NifLoc loc, NifExpr *base, const char *field);
NifExpr  *nif_expr_method(NifArena *a, NifLoc loc, NifExpr *base, const char *method, NifExpr **args, int n);

NifStmt  *nif_stmt_return(NifArena *a, NifLoc loc, NifExpr *val);
NifStmt  *nif_stmt_if(NifArena *a, NifLoc loc, NifExpr *cond, NifStmt *then, NifStmt *els);
NifStmt  *nif_stmt_while(NifArena *a, NifLoc loc, NifExpr *cond, NifStmt *body);
NifStmt  *nif_stmt_for(NifArena *a, NifLoc loc, const char *var, NifExpr *iter, NifStmt *body);
NifStmt  *nif_stmt_loop(NifArena *a, NifLoc loc, NifStmt *body);
NifStmt  *nif_stmt_break(NifArena *a, NifLoc loc);
NifStmt  *nif_stmt_continue(NifArena *a, NifLoc loc);
NifStmt  *nif_stmt_expr(NifArena *a, NifLoc loc, NifExpr *e);
NifStmt  *nif_stmt_assign(NifArena *a, NifLoc loc, NifExpr *lhs, NifExpr *rhs);
NifStmt  *nif_stmt_var(NifArena *a, NifLoc loc, const char *name, NifType *type, NifExpr *init, bool mut);
NifStmt  *nif_stmt_block(NifArena *a, NifLoc loc, NifStmt **stmts, int count);

NifDecl  *nif_decl_fn(NifArena *a, NifLoc loc, const char *name, NifParam *params, int pc, NifType *ret, NifStmt *body);
NifDecl  *nif_decl_struct(NifArena *a, NifLoc loc, const char *name);
NifDecl  *nif_decl_impl(NifArena *a, NifLoc loc, NifType *target);
NifDecl  *nif_decl_extend(NifArena *a, NifLoc loc, NifType *target);

void      nif_module_add(NifModule *m, NifDecl *d);

/* ================================================================
 * AST — JSON (Agent Friendly)
 * ================================================================ */
void nif_ast_to_json(NifModule *m, FILE *fp);
void nif_expr_to_json(NifExpr *e, FILE *fp);
void nif_stmt_to_json(NifStmt *s, FILE *fp);
void nif_decl_to_json(NifDecl *d, FILE *fp);

/* ================================================================
 * AST — dump (human readable)
 * ================================================================ */
void nif_ast_dump(NifModule *m, FILE *fp);

#endif /* NIF_AST_H */
