#include "niflang/core.h"
#include "niflang/ast.h"

#define ALLOC(a, T)    ((T *)nif_arena_alloc((a), sizeof(T)))
#define ALLOC_N(a, T, n) ((T *)nif_arena_alloc((a), sizeof(T) * (n)))

/* --- Expressions --- */

NifExpr *nif_expr_ident(NifArena *a, NifLoc loc, const char *name) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_IDENT; e->loc = loc;
    e->type_hint = NULL; e->op = 0;
    e->ident = name;
    return e;
}

NifExpr *nif_expr_int(NifArena *a, NifLoc loc, uint64_t val) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_INT; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->i64 = val;
    return e;
}

NifExpr *nif_expr_float(NifArena *a, NifLoc loc, double val) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_FLOAT; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->f64 = val;
    return e;
}

NifExpr *nif_expr_string(NifArena *a, NifLoc loc, const char *val) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_STRING; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->str = val;
    return e;
}

NifExpr *nif_expr_bool(NifArena *a, NifLoc loc, bool val) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_BOOL; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->i64 = val ? 1 : 0;
    return e;
}

NifExpr *nif_expr_null(NifArena *a, NifLoc loc) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_NULL; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->i64 = 0;
    return e;
}

NifExpr *nif_expr_binary(NifArena *a, NifLoc loc, NifTokKind op, NifExpr *l, NifExpr *r) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_BINARY; e->loc = loc; e->type_hint = NULL; e->op = op;
    e->binary.lhs = l; e->binary.rhs = r;
    return e;
}

NifExpr *nif_expr_unary(NifArena *a, NifLoc loc, NifTokKind op, NifExpr *o) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_UNARY; e->loc = loc; e->type_hint = NULL; e->op = op;
    e->unary.operand = o;
    return e;
}

NifExpr *nif_expr_call(NifArena *a, NifLoc loc, NifExpr *callee, NifExpr **args, int n) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_CALL; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->call.callee = callee;
    e->call.args = args;
    e->call.arg_count = n;
    return e;
}

NifExpr *nif_expr_index(NifArena *a, NifLoc loc, NifExpr *base, NifExpr *idx) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_INDEX; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->index.base = base; e->index.index = idx;
    return e;
}

NifExpr *nif_expr_field(NifArena *a, NifLoc loc, NifExpr *base, const char *field) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_FIELD; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->field.base = base; e->field.field = field;
    return e;
}

NifExpr *nif_expr_method(NifArena *a, NifLoc loc, NifExpr *base, const char *method, NifExpr **args, int n) {
    NifExpr *e = ALLOC(a, NifExpr);
    e->kind = EXPR_METHOD; e->loc = loc; e->type_hint = NULL; e->op = 0;
    e->method.base = base; e->method.method = method;
    e->method.args = args; e->method.arg_count = n;
    return e;
}

/* --- Statements --- */

NifStmt *nif_stmt_return(NifArena *a, NifLoc loc, NifExpr *val) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_RETURN; s->loc = loc;
    s->ret.value = val;
    return s;
}

NifStmt *nif_stmt_if(NifArena *a, NifLoc loc, NifExpr *cond, NifStmt *then, NifStmt *els) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_IF; s->loc = loc;
    s->if_stmt.cond = cond; s->if_stmt.then_body = then; s->if_stmt.else_body = els;
    return s;
}

NifStmt *nif_stmt_while(NifArena *a, NifLoc loc, NifExpr *cond, NifStmt *body) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_WHILE; s->loc = loc;
    s->while_stmt.cond = cond; s->while_stmt.body = body;
    return s;
}

NifStmt *nif_stmt_for(NifArena *a, NifLoc loc, const char *var, NifExpr *iter, NifStmt *body) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_FOR; s->loc = loc;
    s->for_stmt.var = var; s->for_stmt.iter = iter; s->for_stmt.body = body;
    return s;
}

NifStmt *nif_stmt_loop(NifArena *a, NifLoc loc, NifStmt *body) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_LOOP; s->loc = loc;
    s->loop_stmt.body = body;
    return s;
}

NifStmt *nif_stmt_break(NifArena *a, NifLoc loc) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_BREAK; s->loc = loc;
    return s;
}

NifStmt *nif_stmt_continue(NifArena *a, NifLoc loc) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_CONTINUE; s->loc = loc;
    return s;
}

NifStmt *nif_stmt_expr(NifArena *a, NifLoc loc, NifExpr *e) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_EXPR; s->loc = loc;
    s->expr.expr = e;
    return s;
}

NifStmt *nif_stmt_assign(NifArena *a, NifLoc loc, NifExpr *lhs, NifExpr *rhs) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_ASSIGN; s->loc = loc;
    s->assign.lhs = lhs; s->assign.rhs = rhs;
    return s;
}

NifStmt *nif_stmt_var(NifArena *a, NifLoc loc, const char *name, NifType *type, NifExpr *init, bool mut) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_VAR; s->loc = loc;
    s->var.name = name; s->var.type = type; s->var.init = init; s->var.is_mut = mut;
    return s;
}

NifStmt *nif_stmt_block(NifArena *a, NifLoc loc, NifStmt **stmts, int count) {
    NifStmt *s = ALLOC(a, NifStmt);
    s->kind = STMT_BLOCK; s->loc = loc;
    s->block.stmts = stmts; s->block.count = count;
    return s;
}

/* --- Declarations --- */

NifDecl *nif_decl_fn(NifArena *a, NifLoc loc, const char *name, NifParam *params, int pc, NifType *ret, NifStmt *body) {
    NifDecl *d = ALLOC(a, NifDecl);
    d->kind = DECL_FN; d->loc = loc; d->is_pub = false; d->next = NULL;
    d->fn.name = name;
    d->fn.params = params;
    d->fn.param_count = pc;
    d->fn.ret_type = ret;
    d->fn.body = body;
    return d;
}

NifDecl *nif_decl_struct(NifArena *a, NifLoc loc, const char *name) {
    NifDecl *d = ALLOC(a, NifDecl);
    d->kind = DECL_STRUCT; d->loc = loc; d->is_pub = false; d->next = NULL;
    d->struct_decl.name = name;
    d->struct_decl.fields = NULL;
    d->struct_decl.field_count = 0;
    return d;
}

NifDecl *nif_decl_impl(NifArena *a, NifLoc loc, NifType *target) {
    NifDecl *d = ALLOC(a, NifDecl);
    d->kind = DECL_IMPL; d->loc = loc; d->is_pub = false; d->next = NULL;
    d->impl.target_type = target;
    d->impl.methods = NULL;
    d->impl.tail = NULL;
    return d;
}

NifDecl *nif_decl_extend(NifArena *a, NifLoc loc, NifType *target) {
    NifDecl *d = ALLOC(a, NifDecl);
    d->kind = DECL_EXTEND; d->loc = loc; d->is_pub = false; d->next = NULL;
    d->extend.target_type = target;
    d->extend.methods = NULL;
    d->extend.tail = NULL;
    return d;
}

void nif_module_add(NifModule *m, NifDecl *d) {
    if (!d) return;
    /* Walk to the end of the chain */
    NifDecl *last = d;
    while (last->next) last = last->next;
    
    if (!m->tail) {
        m->decls = d;
        m->tail = last;
    } else {
        m->tail->next = d;
        m->tail = last;
    }
}
