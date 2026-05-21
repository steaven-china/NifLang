#include "niflang/core.h"
#include "niflang/ast.h"
#include "niflang/codegen.h"
#include <inttypes.h>

/* ================================================================
 * Global state (for impl codegen)
 * ================================================================ */
static NifModule *cg_module = NULL;
static const char **cg_fields = NULL;
static int cg_field_count = 0;
static const char **cg_methods = NULL;
static int cg_method_count = 0;

/* ================================================================
 * Type tracking
 * ================================================================ */

static void types_init(VarTypeMap *tm) {
    tm->items = NULL;
    tm->count = 0;
    tm->cap = 0;
}

static void types_set(VarTypeMap *tm, const char *name, const char *ctype, bool is_struct) {
    /* Find existing */
    for (int i = 0; i < tm->count; i++) {
        if (strcmp(tm->items[i].name, name) == 0) {
            tm->items[i].ct = ctype;
            tm->items[i].is_struct = is_struct;
            return;
        }
    }
    /* Add new */
    if (tm->count >= tm->cap) {
        tm->cap = tm->cap == 0 ? 16 : tm->cap * 2;
        tm->items = realloc(tm->items, tm->cap * sizeof(VarType));
    }
    tm->items[tm->count++] = (VarType){name, ctype, is_struct};
}

static VarType *types_get(VarTypeMap *tm, const char *name) {
    for (int i = 0; i < tm->count; i++) {
        if (strcmp(tm->items[i].name, name) == 0)
            return &tm->items[i];
    }
    return NULL;
}

static void types_free(VarTypeMap *tm) {
    free(tm->items);
    tm->items = NULL;
    tm->count = tm->cap = 0;
}

/* ================================================================
 * Helper: determine type from initializer expression
 * ================================================================ */

typedef struct { const char *ct; bool is_struct; } InferredType;

/* Forward declaration */
static const char *ctype(NifType *t);

/* Look up method return type from module */

static const char *method_ret_type(const char *type_name, const char *method_name) {
    if (!cg_module) return NULL;
    for (NifDecl *d = cg_module->decls; d; d = d->next) {
        if (d->kind == DECL_IMPL && d->impl.target_type) {
            const char *tn = NULL;
            if (d->impl.target_type->kind == TYPE_NAMED)
                tn = d->impl.target_type->name;
            else if (d->impl.target_type->kind == TYPE_I32) tn = "i32";
            else if (d->impl.target_type->kind == TYPE_F64) tn = "f64";
            else if (d->impl.target_type->kind == TYPE_STR) tn = "string";
            
            if (tn && type_name && strcmp(tn, type_name) == 0) {
                for (NifDecl *m_fn = d->impl.methods; m_fn; m_fn = m_fn->next) {
                    if (m_fn->kind == DECL_FN && strcmp(m_fn->fn.name, method_name) == 0) {
                        if (m_fn->fn.ret_type) return ctype(m_fn->fn.ret_type);
                        return "void";
                    }
                }
            }
        }
    }
    return NULL;
}

static InferredType infer_type(NifExpr *e, VarTypeMap *types) {
    if (!e) return (InferredType){"int32_t", false};
    
    switch (e->kind) {
    case EXPR_INT:
        return (InferredType){"int32_t", false};
    case EXPR_FLOAT:
        return (InferredType){"double", false};
    case EXPR_STRING:
        return (InferredType){"const char*", false};
    case EXPR_BOOL:
        return (InferredType){"bool", false};
    case EXPR_STRUCT_LIT:
        if (e->struct_lit.name)
            return (InferredType){e->struct_lit.name, true};
        return (InferredType){"void*", true};
    case EXPR_ARRAY_LIT: {
        /* Array type: just the element type (C will use [] syntax) */
        if (e->array_lit.count > 0)
            return infer_type(e->array_lit.items[0], types);
        return (InferredType){"int32_t", false};
    }
    case EXPR_IDENT: {
        /* Look up the variable's type */
        VarType *vt = types_get(types, e->ident);
        if (vt) return (InferredType){vt->ct, vt->is_struct};
        return (InferredType){"int32_t", false};
    }
    case EXPR_CALL:
        /* Try to look up function return type */
        if (e->call.callee->kind == EXPR_IDENT && cg_methods) {
            for (int i = 0; i < cg_method_count; i++) {
                if (strcmp(e->call.callee->ident, cg_methods[i]) == 0) {
                    /* Look up the method's return type from impl */
                    /* For now, check if it's likely a float method based on name */
                    if (strcmp(e->call.callee->ident, "len") == 0 || 
                        strcmp(e->call.callee->ident, "length") == 0)
                        return (InferredType){"double", false};
                }
            }
        }
        return (InferredType){"int32_t", false};

    case EXPR_METHOD: {
        /* Look up method return type from impl blocks */
        VarType *vt = NULL;
        if (e->method.base->kind == EXPR_IDENT)
            vt = types_get(types, e->method.base->ident);
        if (vt) {
            const char *ret = method_ret_type(vt->ct, e->method.method);
            if (ret) {
                /* Heuristic: non-primitive C type names are structs */
                bool prim = (strcmp(ret, "int32_t") == 0 || strcmp(ret, "double") == 0 ||
                            strcmp(ret, "float") == 0 || strcmp(ret, "bool") == 0 ||
                            strcmp(ret, "const char*") == 0 || strcmp(ret, "void") == 0);
                return (InferredType){ret, !prim};
            }
            if (vt->is_struct) return (InferredType){"double", false};
        }
        return (InferredType){"int32_t", false};
    }
    case EXPR_BINARY: {
        /* Type of binary op = promote lhs and rhs */
        InferredType l = infer_type(e->binary.lhs, types);
        InferredType r = infer_type(e->binary.rhs, types);
        /* If either is double, result is double */
        if (strcmp(l.ct, "double") == 0 || strcmp(r.ct, "double") == 0)
            return (InferredType){"double", false};
        if (l.is_struct || r.is_struct)
            return l.is_struct ? l : r;
        return l;
    }
    case EXPR_UNARY:
        if (e->op == TOK_AMP || e->op == TOK_ORIGIN) {
            InferredType inner = infer_type(e->unary.operand, types);
            /* Return pointer type */
            static char buf[128];
            snprintf(buf, sizeof(buf), "%s*", inner.ct);
            return (InferredType){buf, false};
        }
        return infer_type(e->unary.operand, types);
    case EXPR_FIELD: {
        /* Field access on struct */
        VarType *vt = NULL;
        if (e->field.base->kind == EXPR_IDENT)
            vt = types_get(types, e->field.base->ident);
        if (vt && vt->is_struct) {
            /* Return the field name - C will handle it */
            return (InferredType){"double", false}; /* simplified: assume numeric fields */
        }
        return (InferredType){"int32_t", false};
    }
    default:
        return (InferredType){"int32_t", false};
    }
}

/* ================================================================
 * C type mapping
 * ================================================================ */

static const char *ctype(NifType *t) {
    if (!t) return "void";
    switch (t->kind) {
    case TYPE_VOID:  return "void";
    case TYPE_BOOL:  return "bool";
    case TYPE_I8:    return "int8_t";
    case TYPE_I16:   return "int16_t";
    case TYPE_I32:   return "int32_t";
    case TYPE_I64:   return "int64_t";
    case TYPE_U8:    return "uint8_t";
    case TYPE_U16:   return "uint16_t";
    case TYPE_U32:   return "uint32_t";
    case TYPE_U64:   return "uint64_t";
    case TYPE_F32:   return "float";
    case TYPE_F64:   return "double";
    case TYPE_STR:   return "const char*";
    case TYPE_CHAR:  return "char";
    case TYPE_PTR:   return "void*";
    case TYPE_REF: case TYPE_MUTREF: {
        static char buf[256];
        const char *inner = ctype(t->inner);
        snprintf(buf, sizeof(buf), "%s*", inner);
        return buf;
    }
    case TYPE_NAMED:
        return t->name;
    default: return "void*";
    }
}

/* ================================================================
 * Forward decls
 * ================================================================ */

static void emit_expr(NifExpr *e, FILE *out, NifCodegen *cg);
static void emit_stmt(NifStmt *s, FILE *out, NifCodegen *cg);
static void emit_decl(NifDecl *d, FILE *out, NifCodegen *cg);

/* ================================================================
 * Expression emission
 * ================================================================ */

static void emit_indent(FILE *out, int indent) {
    for (int i = 0; i < indent; i++) fputs("    ", out);
}

static void emit_expr(NifExpr *e, FILE *out, NifCodegen *cg) {
    if (!e) { fputs("/* ? */", out); return; }

    switch (e->kind) {
    case EXPR_IDENT:
        if (cg_fields) {
            for (int i = 0; i < cg_field_count; i++) {
                if (strcmp(e->ident, cg_fields[i]) == 0) {
                    fputs("self->", out);
                    break;
                }
            }
        }
        fputs(e->ident, out);
        break;

    case EXPR_INT:
        fprintf(out, "%" PRIu64, e->i64);
        break;

    case EXPR_FLOAT:
        fprintf(out, "%g", e->f64);
        break;

    case EXPR_STRING:
        fputc('"', out);
        for (const char *s = e->str; *s; s++) {
            switch (*s) {
            case '\n': fputs("\\n", out); break;
            case '\r': fputs("\\r", out); break;
            case '\t': fputs("\\t", out); break;
            case '\\': fputs("\\\\", out); break;
            case '"':  fputs("\\\"", out); break;
            default:   fputc(*s, out); break;
            }
        }
        fputc('"', out);
        break;

    case EXPR_CHAR:
        fprintf(out, "'%c'", (char)e->i64);
        break;

    case EXPR_BOOL:
        fputs(e->i64 ? "true" : "false", out);
        break;

    case EXPR_NULL:
        fputs("NULL", out);
        break;

    case EXPR_BINARY: {
        fputc('(', out);
        emit_expr(e->binary.lhs, out, cg);
        fputc(' ', out);
        if (e->op == TOK_SHL) fputs("<<", out);
        else if (e->op == TOK_SHR) fputs(">>", out);
        else fputs(nif_tok_spelling(e->op), out);
        fputc(' ', out);
        emit_expr(e->binary.rhs, out, cg);
        fputc(')', out);
        break;
    }

    case EXPR_UNARY: {
        if (e->op == TOK_MINUS) fputc('-', out);
        else if (e->op == TOK_NOT) fputc('!', out);
        else if (e->op == TOK_AMP || e->op == TOK_ORIGIN) fputc('&', out);
        else if (e->op == TOK_STAR) fputc('*', out);
        else fputs(nif_tok_spelling(e->op), out);
        emit_expr(e->unary.operand, out, cg);
        break;
    }

    case EXPR_CALL:
        /* Check if this is an internal impl method call */
        if (cg_methods && e->call.callee->kind == EXPR_IDENT) {
            for (int i = 0; i < cg_method_count; i++) {
                if (strcmp(e->call.callee->ident, cg_methods[i]) == 0) {
                    /* Emit as _nif_method(self, ...) */
                    fprintf(out, "_nif_%s(self", e->call.callee->ident);
                    for (int j = 0; j < e->call.arg_count; j++) {
                        fprintf(out, ", ");
                        emit_expr(e->call.args[j], out, cg);
                    }
                    fputc(')', out);
                    return;
                }
            }
        }
        /* Regular call with _nif_ prefix (skip extern/runtime functions) */
        if (e->call.callee->kind == EXPR_IDENT && strcmp(e->call.callee->ident, "printf") != 0
            && strcmp(e->call.callee->ident, "sqrt") != 0
            && strncmp(e->call.callee->ident, "nif_", 4) != 0) {
            fprintf(out, "_nif_");
        }
        emit_expr(e->call.callee, out, cg);
        fputc('(', out);
        for (int i = 0; i < e->call.arg_count; i++) {
            if (i > 0) fputs(", ", out);
            emit_expr(e->call.args[i], out, cg);
        }
        fputc(')', out);
        break;

    case EXPR_INDEX:
        emit_expr(e->index.base, out, cg);
        fputc('[', out);
        emit_expr(e->index.index, out, cg);
        fputc(']', out);
        break;

    case EXPR_FIELD:
        emit_expr(e->field.base, out, cg);
        /* Auto-dereference: if base is a struct variable, use . not -> */
        {
            VarType *vt = NULL;
            if (e->field.base->kind == EXPR_IDENT)
                vt = types_get(&cg->types, e->field.base->ident);
            if (vt && vt->is_struct)
                fputc('.', out);
            else
                fputs("->", out);
        }
        fputs(e->field.field, out);
        break;

    case EXPR_METHOD:
        /* obj.method(args) → _nif_method(obj, args...) with auto-& */
        {
            fprintf(out, "_nif_%s(", e->method.method);
            
            /* Auto-& for self */
            VarType *vt = NULL;
            if (e->method.base->kind == EXPR_IDENT)
                vt = types_get(&cg->types, e->method.base->ident);
            if (vt && vt->is_struct)
                fputc('&', out);
            emit_expr(e->method.base, out, cg);
            
            /* Auto-& for each struct argument */
            for (int i = 0; i < e->method.arg_count; i++) {
                fprintf(out, ", ");
                if (e->method.args[i]->kind == EXPR_IDENT) {
                    VarType *avt = types_get(&cg->types, e->method.args[i]->ident);
                    if (avt && avt->is_struct)
                        fputc('&', out);
                }
                emit_expr(e->method.args[i], out, cg);
            }
            fputc(')', out);
        }
        break;

    case EXPR_STRUCT_LIT: {
        if (e->struct_lit.name) {
            fprintf(out, "(%s){", e->struct_lit.name);
        } else {
            fputs("{", out);
        }
        for (int i = 0; i < e->struct_lit.field_count; i++) {
            if (i > 0) fputs(", ", out);
            fprintf(out, ".%s = ", e->struct_lit.fields[i].name);
            emit_expr(e->struct_lit.fields[i].val, out, cg);
        }
        fputc('}', out);
        break;
    }

    case EXPR_ARRAY_LIT:
        fputc('{', out);
        for (int i = 0; i < e->array_lit.count; i++) {
            if (i > 0) fputs(", ", out);
            emit_expr(e->array_lit.items[i], out, cg);
        }
        fputc('}', out);
        break;

    default:
        fputs("/* expr? */", out);
        break;
    }
}

/* ================================================================
 * Statement emission
 * ================================================================ */

static void emit_stmt(NifStmt *s, FILE *out, NifCodegen *cg) {
    if (!s) return;

    switch (s->kind) {
    case STMT_BLOCK: {
        bool saved_in_fn = cg->in_fn_body;
        /* Keep in_fn_body for if/else branches (they can return) */
        fputs("{\n", out);
        cg->indent++;
        for (int i = 0; i < s->block.count; i++) {
            emit_indent(out, cg->indent);
            if (cg->in_fn_body && i == s->block.count - 1 && s->block.stmts[i]->kind == STMT_EXPR && cg->fn_ret) {
                fputs("return ", out);
                emit_expr(s->block.stmts[i]->expr.expr, out, cg);
                fputs(";\n", out);
            } else {
                emit_stmt(s->block.stmts[i], out, cg);
                fputc('\n', out);
            }
        }
        cg->indent--;
        emit_indent(out, cg->indent);
        fputc('}', out);
        break;
    }

    case STMT_RETURN:
        fputs("return", out);
        if (s->ret.value) {
            fputc(' ', out);
            emit_expr(s->ret.value, out, cg);
        }
        fputc(';', out);
        break;

    case STMT_IF:
        fputs("if (", out);
        emit_expr(s->if_stmt.cond, out, cg);
        fputs(") ", out);
        emit_stmt(s->if_stmt.then_body, out, cg);
        if (s->if_stmt.else_body) {
            fputs(" else ", out);
            emit_stmt(s->if_stmt.else_body, out, cg);
        }
        break;

    case STMT_WHILE: {
        fputs("while (", out);
        emit_expr(s->while_stmt.cond, out, cg);
        fputs(") ", out);
        bool saved = cg->in_fn_body; cg->in_fn_body = false;
        emit_stmt(s->while_stmt.body, out, cg);
        cg->in_fn_body = saved;
        break;
    }
    case STMT_FOR: {
        fprintf(out, "for (int32_t %s = 0; %s < ", s->for_stmt.var, s->for_stmt.var);
        emit_expr(s->for_stmt.iter, out, cg);
        fprintf(out, "; %s++) ", s->for_stmt.var);
        bool saved = cg->in_fn_body; cg->in_fn_body = false;
        emit_stmt(s->for_stmt.body, out, cg);
        cg->in_fn_body = saved;
        break;
    }
    case STMT_LOOP: {
        fputs("while (1) ", out);
        bool saved = cg->in_fn_body; cg->in_fn_body = false;
        emit_stmt(s->loop_stmt.body, out, cg);
        cg->in_fn_body = saved;
        break;
    }

    case STMT_SPAWN:
        fputs("if (fork() == 0) { ", out);
        emit_stmt(s->spawn_stmt.body, out, cg);
        fputs(" _exit(0); }", out);
        break;

    case STMT_SYNC:
        fputs("while (wait(NULL) > 0);", out);
        break;

    case STMT_BREAK:
        fputs("break;", out);
        break;

    case STMT_CONTINUE:
        fputs("continue;", out);
        break;

    case STMT_EXPR:
        emit_expr(s->expr.expr, out, cg);
        fputc(';', out);
        break;

    case STMT_ASSIGN:
        emit_expr(s->assign.lhs, out, cg);
        fputs(" = ", out);
        emit_expr(s->assign.rhs, out, cg);
        fputc(';', out);
        break;

    case STMT_VAR: {
        /* Determine type */
        const char *tname;
        bool is_struct = false;
        
        if (s->var.type) {
            tname = ctype(s->var.type);
            if (s->var.type->kind == TYPE_NAMED) is_struct = true;
        } else if (s->var.init) {
            InferredType it = infer_type(s->var.init, &cg->types);
            tname = it.ct;
            is_struct = it.is_struct;
        } else {
            tname = "int32_t";
        }
        
        /* Track this variable */
        types_set(&cg->types, s->var.name, tname, is_struct);
        
        fprintf(out, "%s %s", tname, s->var.name);
        if (s->var.init) {
            /* If init is array literal, emit as C array */
            if (s->var.init->kind == EXPR_ARRAY_LIT) {
                fputs("[] = ", out);
            } else {
                fputs(" = ", out);
            }
            emit_expr(s->var.init, out, cg);
        }
        fputc(';', out);
        break;
    }

    default:
        fputs("/* stmt? */", out);
        break;
    }
}

/* ================================================================
 * Declaration emission
 * ================================================================ */

static void emit_decl(NifDecl *d, FILE *out, NifCodegen *cg) {
    if (!d) return;

    switch (d->kind) {
    case DECL_FN: {
        /* Register parameters in type map */
        for (int i = 0; i < d->fn.param_count; i++) {
            if (d->fn.params[i].type) {
                const char *tn = ctype(d->fn.params[i].type);
                bool is_s = (d->fn.params[i].type->kind == TYPE_NAMED);
                types_set(&cg->types, d->fn.params[i].name, tn, is_s);
            }
        }
        
        const char *func_name = d->fn.name;
        
        /* All non-main functions get _nif_ prefix */
        static char name_buf[256];
        if (strcmp(func_name, "main") != 0) {
            snprintf(name_buf, sizeof(name_buf), "_nif_%s", func_name);
            func_name = name_buf;
        } else {
            func_name = "nif_main";
        }
        const char *ret_name = ctype(d->fn.ret_type);
        fprintf(out, "%s %s(", ret_name, func_name);
        for (int i = 0; i < d->fn.param_count; i++) {
            if (i > 0) fputs(", ", out);
            if (!d->fn.params[i].type) {
                fprintf(out, "void* %s", d->fn.params[i].name);
            } else {
                fprintf(out, "%s %s", ctype(d->fn.params[i].type), d->fn.params[i].name);
            }
        }
        fputs(") ", out);
        if (d->fn.body) {
            cg->in_fn_body = true;
            cg->fn_ret = !d->fn.ret_type || strcmp(ctype(d->fn.ret_type), "void") != 0;
            emit_stmt(d->fn.body, out, cg);
            cg->in_fn_body = false;
        } else fputs(";", out);
        fputs("\n", out);
        break;
    }

    case DECL_STRUCT:
        fprintf(out, "typedef struct {\n");
        cg->indent++;
        for (int i = 0; i < d->struct_decl.field_count; i++) {
            emit_indent(out, cg->indent);
            fprintf(out, "%s %s;\n", ctype(d->struct_decl.fields[i].type),
                    d->struct_decl.fields[i].name);
        }
        cg->indent--;
        emit_indent(out, cg->indent);
        fprintf(out, "} %s;\n", d->struct_decl.name);
        break;

    case DECL_IMPL: {
        const char **saved_fields = cg_fields;
        int saved_count = cg_field_count;
        const char **saved_methods = cg_methods;
        int saved_mcount = cg_method_count;
        
        cg_fields = (const char**)d->impl.field_names;
        cg_field_count = d->impl.field_count;
        
        /* Build method name list for internal call detection */
        int mcount = 0;
        for (NifDecl *m = d->impl.methods; m; m = m->next) mcount++;
        cg_methods = malloc(mcount * sizeof(const char*));
        cg_method_count = 0;
        for (NifDecl *m = d->impl.methods; m; m = m->next) {
            if (m->kind == DECL_FN)
                cg_methods[cg_method_count++] = m->fn.name;
        }
        
        for (NifDecl *m = d->impl.methods; m; m = m->next) {
            if (m->kind == DECL_FN) {
                emit_decl(m, out, cg);
            }
        }
        cg_fields = saved_fields;
        cg_field_count = saved_count;
        free(cg_methods);
        cg_methods = saved_methods;
        cg_method_count = saved_mcount;
        break;
    }

    case DECL_EXTEND: {
        for (NifDecl *m = d->extend.methods; m; m = m->next) {
            if (m->kind == DECL_FN) {
                emit_decl(m, out, cg);
            }
        }
        break;
    }

    case DECL_EXTERN:
        fprintf(out, "extern %s %s(", ctype(d->fn.ret_type), d->fn.name);
        for (int i = 0; i < d->fn.param_count; i++) {
            if (i > 0) fputs(", ", out);
            if (d->fn.params[i].name && strcmp(d->fn.params[i].name, "...") == 0) {
                fputs("...", out);
                break;
            }
            if (!d->fn.params[i].type) {
                fputs("void*", out);
            } else if (d->fn.params[i].type->kind == TYPE_STR) {
                fputs("const char*", out);
            } else {
                fprintf(out, "%s", ctype(d->fn.params[i].type));
            }
            fprintf(out, " %s", d->fn.params[i].name);
        }
        fputs(");\n", out);
        break;

    case DECL_VAR:
        if (d->is_pub) {
            fprintf(out, "%s %s", d->global.type ? ctype(d->global.type) : "int", d->global.name);
            if (d->global.init) {
                fputs(" = ", out);
                emit_expr(d->global.init, out, cg);
            }
            fputs(";\n", out);
        }
        break;

    default:
        break;
    }
}

/* ================================================================
 * Public API
 * ================================================================ */

void nif_codegen_c_init(NifCodegen *cg, NifArena *arena, NifIntern *intern, NifErrorList *errors) {
    memset(cg, 0, sizeof(*cg));
    cg->arena = arena;
    cg->intern = intern;
    cg->errors = errors;
    types_init(&cg->types);
}

void nif_codegen_c_emit(NifCodegen *cg, NifModule *m, FILE *out) {
    cg->out = out;
    cg->indent = 0;
    cg_module = m;  /* for infer_type lookups */

    /* Build method return type table */
    /* Simple linear search through all impl blocks */
    
    /* Resolve impl field names: for each impl, find the struct and copy field names */
    for (NifDecl *d = m->decls; d; d = d->next) {
        if (d->kind == DECL_IMPL && d->impl.target_type && d->impl.target_type->kind == TYPE_NAMED) {
            for (NifDecl *s = m->decls; s; s = s->next) {
                if (s->kind == DECL_STRUCT && strcmp(s->struct_decl.name, d->impl.target_type->name) == 0) {
                    d->impl.field_names = nif_arena_alloc(cg->arena, s->struct_decl.field_count * sizeof(const char*));
                    for (int i = 0; i < s->struct_decl.field_count; i++) {
                        d->impl.field_names[i] = s->struct_decl.fields[i].name;
                    }
                    d->impl.field_count = s->struct_decl.field_count;
                    break;
                }
            }
        }
    }

    /* Header */
    fputs("/* Generated by Niflang compiler */\n", out);
    fputs("#include <stdint.h>\n", out);
    fputs("#include <stdbool.h>\n", out);
    fputs("#include <stddef.h>\n", out);
    fputs("#include <stdio.h>\n", out);
    fputs("#include <stdlib.h>\n", out);
    fputs("#include <string.h>\n", out);
    fputs("#include <unistd.h>\n", out);
    fputs("#include <sys/wait.h>\n", out);
    fputs("#include <math.h>\n", out);
    fputs("\n", out);

    /* Emit all declarations */
    for (NifDecl *d = m->decls; d; d = d->next) {
        emit_decl(d, out, cg);
    }

    /* Emit C main wrapper */
    fputs("\nint main(int argc, char **argv) {\n", out);
    fputs("    (void)argc; (void)argv;\n", out);
    fputs("    return nif_main();\n", out);
    fputs("}\n", out);

    types_free(&cg->types);
    cg_module = NULL;
}
