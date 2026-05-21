#include "niflang/core.h"
#include "niflang/ast.h"
#include <inttypes.h>

static void json_esc(FILE *fp, const char *s) {
    fputc('"', fp);
    for (; *s; s++) {
        switch (*s) {
        case '"':  fputs("\\\"", fp); break;
        case '\\': fputs("\\\\", fp); break;
        case '\n': fputs("\\n", fp); break;
        case '\r': fputs("\\r", fp); break;
        case '\t': fputs("\\t", fp); break;
        default:   fputc(*s, fp);
        }
    }
    fputc('"', fp);
}

static void json_loc(NifLoc loc, FILE *fp) {
    fprintf(fp, "\"loc\":{\"line\":%d,\"col\":%d}", loc.line, loc.col);
}

static void json_type(NifType *t, FILE *fp);

/* Forward decls */
static void json_expr(NifExpr *e, FILE *fp);

static void json_type(NifType *t, FILE *fp) {
    if (!t) { fputs("null", fp); return; }
    fputc('{', fp);
    switch (t->kind) {
    case TYPE_VOID:  fputs("\"kind\":\"void\"", fp); break;
    case TYPE_BOOL:  fputs("\"kind\":\"bool\"", fp); break;
    case TYPE_I8:    fputs("\"kind\":\"i8\"", fp); break;
    case TYPE_I16:   fputs("\"kind\":\"i16\"", fp); break;
    case TYPE_I32:   fputs("\"kind\":\"i32\"", fp); break;
    case TYPE_I64:   fputs("\"kind\":\"i64\"", fp); break;
    case TYPE_U8:    fputs("\"kind\":\"u8\"", fp); break;
    case TYPE_U16:   fputs("\"kind\":\"u16\"", fp); break;
    case TYPE_U32:   fputs("\"kind\":\"u32\"", fp); break;
    case TYPE_U64:   fputs("\"kind\":\"u64\"", fp); break;
    case TYPE_F32:   fputs("\"kind\":\"f32\"", fp); break;
    case TYPE_F64:   fputs("\"kind\":\"f64\"", fp); break;
    case TYPE_STR:   fputs("\"kind\":\"str\"", fp); break;
    case TYPE_CHAR:  fputs("\"kind\":\"char\"", fp); break;
    case TYPE_NAMED:
        fputs("\"kind\":\"named\",\"name\":", fp);
        json_esc(fp, t->name); break;
    case TYPE_PTR:
        fputs("\"kind\":\"ptr\",\"inner\":", fp);
        json_type(t->inner, fp); break;
    case TYPE_REF:
        fputs("\"kind\":\"ref\",\"inner\":", fp);
        json_type(t->inner, fp); break;
    case TYPE_MUTREF:
        fputs("\"kind\":\"mutref\",\"inner\":", fp);
        json_type(t->inner, fp); break;
    case TYPE_ARRAY:
        fprintf(fp, "\"kind\":\"array\",\"elem\":");
        json_type(t->array.elem, fp);
        fprintf(fp, ",\"size\":%d", t->array.size);
        break;
    case TYPE_SLICE:
        fputs("\"kind\":\"slice\",\"elem\":", fp);
        json_type(t->slice.elem, fp); break;
    case TYPE_FN:
        fputs("\"kind\":\"fn\",\"params\":[", fp);
        for (int i = 0; i < t->fn_type.param_count; i++) {
            if (i > 0) fputc(',', fp);
            json_type(t->fn_type.params[i], fp);
        }
        fputs("],\"ret\":", fp);
        json_type(t->fn_type.ret, fp);
        break;
    case TYPE_INFER:
        fputs("\"kind\":\"infer\"", fp); break;
    }
    fputc('}', fp);
}

static const char *expr_kind_name(NifExprKind k) {
    switch (k) {
    case EXPR_IDENT:      return "ident";
    case EXPR_INT:        return "int";
    case EXPR_FLOAT:      return "float";
    case EXPR_STRING:     return "string";
    case EXPR_CHAR:       return "char";
    case EXPR_BOOL:       return "bool";
    case EXPR_NULL:       return "null";
    case EXPR_BINARY:     return "binary";
    case EXPR_UNARY:      return "unary";
    case EXPR_CALL:       return "call";
    case EXPR_INDEX:      return "index";
    case EXPR_FIELD:      return "field";
    case EXPR_METHOD:     return "method";
    case EXPR_STRUCT_LIT: return "struct_lit";
    case EXPR_ARRAY_LIT:  return "array_lit";
    case EXPR_IF:         return "if_expr";
    case EXPR_LAMBDA:     return "lambda";
    case EXPR_CAST:       return "cast";
    default:              return "?";
    }
}

static void json_expr(NifExpr *e, FILE *fp) {
    if (!e) { fputs("null", fp); return; }
    fputc('{', fp);
    fprintf(fp, "\"kind\":\"%s\",", expr_kind_name(e->kind));
    json_loc(e->loc, fp);

    switch (e->kind) {
    case EXPR_IDENT:
        fputs(",\"name\":", fp); json_esc(fp, e->ident); break;
    case EXPR_INT:
        fprintf(fp, ",\"value\":%" PRIu64, e->i64); break;
    case EXPR_FLOAT:
        fprintf(fp, ",\"value\":%g", e->f64); break;
    case EXPR_STRING:
        fputs(",\"value\":", fp); json_esc(fp, e->str); break;
    case EXPR_CHAR:
        fprintf(fp, ",\"value\":\"%c\"", (char)e->i64); break;
    case EXPR_BOOL:
        fprintf(fp, ",\"value\":%s", e->i64 ? "true" : "false"); break;
    case EXPR_NULL:
        fputs(",\"value\":null", fp); break;
    case EXPR_BINARY:
        fprintf(fp, ",\"op\":\"%s\"", nif_tok_spelling(e->op));
        fputs(",\"lhs\":", fp); json_expr(e->binary.lhs, fp);
        fputs(",\"rhs\":", fp); json_expr(e->binary.rhs, fp);
        break;
    case EXPR_UNARY:
        fprintf(fp, ",\"op\":\"%s\"", nif_tok_spelling(e->op));
        fputs(",\"operand\":", fp); json_expr(e->unary.operand, fp);
        break;
    case EXPR_CALL:
        fputs(",\"callee\":", fp); json_expr(e->call.callee, fp);
        fputs(",\"args\":[", fp);
        for (int i = 0; i < e->call.arg_count; i++) {
            if (i > 0) fputc(',', fp);
            json_expr(e->call.args[i], fp);
        }
        fputc(']', fp);
        break;
    case EXPR_INDEX:
        fputs(",\"base\":", fp); json_expr(e->index.base, fp);
        fputs(",\"index\":", fp); json_expr(e->index.index, fp);
        break;
    case EXPR_FIELD:
        fputs(",\"base\":", fp); json_expr(e->field.base, fp);
        fputs(",\"field\":", fp); json_esc(fp, e->field.field);
        break;
    case EXPR_METHOD:
        fputs(",\"base\":", fp); json_expr(e->method.base, fp);
        fputs(",\"method\":", fp); json_esc(fp, e->method.method);
        fputs(",\"args\":[", fp);
        for (int i = 0; i < e->method.arg_count; i++) {
            if (i > 0) fputc(',', fp);
            json_expr(e->method.args[i], fp);
        }
        fputc(']', fp);
        break;
    case EXPR_STRUCT_LIT:
        fputs(",\"name\":", fp); json_esc(fp, e->struct_lit.name);
        fputs(",\"fields\":[", fp);
        for (int i = 0; i < e->struct_lit.field_count; i++) {
            if (i > 0) fputc(',', fp);
            fputc('{', fp);
            fputs("\"name\":", fp); json_esc(fp, e->struct_lit.fields[i].name);
            fputs(",\"value\":", fp); json_expr(e->struct_lit.fields[i].val, fp);
            fputc('}', fp);
        }
        fputc(']', fp);
        break;
    case EXPR_ARRAY_LIT:
        fputs(",\"items\":[", fp);
        for (int i = 0; i < e->array_lit.count; i++) {
            if (i > 0) fputc(',', fp);
            json_expr(e->array_lit.items[i], fp);
        }
        fputc(']', fp);
        break;
    default: break;
    }
    fputc('}', fp);
}

static const char *stmt_kind_name(NifStmtKind k) {
    switch (k) {
    case STMT_RETURN:   return "return";
    case STMT_IF:       return "if";
    case STMT_WHILE:    return "while";
    case STMT_FOR:      return "for";
    case STMT_SPAWN:    return "spawn";
    case STMT_SYNC:     return "sync";
    case STMT_LOOP:     return "loop";
    case STMT_BREAK:    return "break";
    case STMT_CONTINUE: return "continue";
    case STMT_EXPR:     return "expr";
    case STMT_ASSIGN:   return "assign";
    case STMT_VAR:      return "var";
    case STMT_BLOCK:    return "block";
    default:            return "?";
    }
}

void nif_stmt_to_json(NifStmt *s, FILE *fp) {
    if (!s) { fputs("null", fp); return; }
    fputc('{', fp);
    fprintf(fp, "\"kind\":\"%s\",", stmt_kind_name(s->kind));
    json_loc(s->loc, fp);

    switch (s->kind) {
    case STMT_RETURN:
        fputs(",\"value\":", fp); json_expr(s->ret.value, fp); break;
    case STMT_IF:
        fputs(",\"cond\":", fp); json_expr(s->if_stmt.cond, fp);
        fputs(",\"then\":", fp); nif_stmt_to_json(s->if_stmt.then_body, fp);
        if (s->if_stmt.else_body) {
            fputs(",\"else\":", fp); nif_stmt_to_json(s->if_stmt.else_body, fp);
        }
        break;
    case STMT_WHILE:
        fputs(",\"cond\":", fp); json_expr(s->while_stmt.cond, fp);
        fputs(",\"body\":", fp); nif_stmt_to_json(s->while_stmt.body, fp);
        break;
    case STMT_FOR:
        fputs(",\"var\":", fp); json_esc(fp, s->for_stmt.var);
        fputs(",\"iter\":", fp); json_expr(s->for_stmt.iter, fp);
        fputs(",\"body\":", fp); nif_stmt_to_json(s->for_stmt.body, fp);
        break;
    case STMT_LOOP:
        fputs(",\"body\":", fp); nif_stmt_to_json(s->loop_stmt.body, fp);
        break;
    case STMT_SPAWN:
        fputs(",\"body\":", fp); nif_stmt_to_json(s->spawn_stmt.body, fp);
        break;
    case STMT_SYNC:
        break;
    case STMT_BREAK: case STMT_CONTINUE:
        break; // no extra fields
    case STMT_EXPR:
        fputs(",\"expr\":", fp); json_expr(s->expr.expr, fp); break;
    case STMT_ASSIGN:
        fputs(",\"lhs\":", fp); json_expr(s->assign.lhs, fp);
        fputs(",\"rhs\":", fp); json_expr(s->assign.rhs, fp);
        break;
    case STMT_VAR:
        fputs(",\"name\":", fp); json_esc(fp, s->var.name);
        if (s->var.type) {
            fputs(",\"type\":", fp); json_type(s->var.type, fp);
        }
        if (s->var.init) {
            fputs(",\"init\":", fp); json_expr(s->var.init, fp);
        }
        fprintf(fp, ",\"mut\":%s", s->var.is_mut ? "true" : "false");
        break;
    case STMT_BLOCK:
        fputs(",\"stmts\":[", fp);
        for (int i = 0; i < s->block.count; i++) {
            if (i > 0) fputc(',', fp);
            nif_stmt_to_json(s->block.stmts[i], fp);
        }
        fputc(']', fp);
        break;
    }
    fputc('}', fp);
}

static const char *decl_kind_name(NifDeclKind k) {
    switch (k) {
    case DECL_FN:       return "fn";
    case DECL_STRUCT:   return "struct";
    case DECL_ENUM:     return "enum";
    case DECL_PROTOCOL: return "protocol";
    case DECL_CLASS:    return "class";
    case DECL_IMPL:     return "impl";
    case DECL_EXTEND:   return "extend";
    case DECL_EXTERN:   return "extern";
    case DECL_VAR:      return "var";
    case DECL_MACRO:    return "macro";
    case DECL_COMPTIME: return "comptime";
    case DECL_IMPORT:   return "import";
    default:            return "?";
    }
}

void nif_decl_to_json(NifDecl *d, FILE *fp) {
    if (!d) { fputs("null", fp); return; }
    fputc('{', fp);
    fprintf(fp, "\"kind\":\"%s\",", decl_kind_name(d->kind));
    json_loc(d->loc, fp);
    fprintf(fp, ",\"pub\":%s", d->is_pub ? "true" : "false");

    switch (d->kind) {
    case DECL_FN:
        fputs(",\"name\":", fp); json_esc(fp, d->fn.name);
        fputs(",\"params\":[", fp);
        for (int i = 0; i < d->fn.param_count; i++) {
            if (i > 0) fputc(',', fp);
            fputc('{', fp);
            fputs("\"name\":", fp); json_esc(fp, d->fn.params[i].name);
            fputs(",\"type\":", fp); json_type(d->fn.params[i].type, fp);
            fputc('}', fp);
        }
        fputs("],\"ret\":", fp);
        json_type(d->fn.ret_type, fp);
        fputs(",\"body\":", fp);
        nif_stmt_to_json(d->fn.body, fp);
        break;
    case DECL_STRUCT:
        fputs(",\"name\":", fp); json_esc(fp, d->struct_decl.name);
        fputs(",\"fields\":[", fp);
        for (int i = 0; i < d->struct_decl.field_count; i++) {
            if (i > 0) fputc(',', fp);
            fputc('{', fp);
            fputs("\"name\":", fp); json_esc(fp, d->struct_decl.fields[i].name);
            fputs(",\"type\":", fp); json_type(d->struct_decl.fields[i].type, fp);
            fputc('}', fp);
        }
        fputc(']', fp);
        break;
    case DECL_IMPL:
        fputs(",\"target\":", fp); json_type(d->impl.target_type, fp);
        fputs(",\"methods\":[", fp);
        for (NifDecl *m = d->impl.methods; m; m = m->next) {
            if (m != d->impl.methods) fputc(',', fp);
            nif_decl_to_json(m, fp);
        }
        fputc(']', fp);
        break;
    case DECL_EXTEND:
        fputs(",\"target\":", fp); json_type(d->extend.target_type, fp);
        fputs(",\"methods\":[", fp);
        for (NifDecl *m = d->extend.methods; m; m = m->next) {
            if (m != d->extend.methods) fputc(',', fp);
            nif_decl_to_json(m, fp);
        }
        fputc(']', fp);
        break;
    case DECL_EXTERN:
        /* Single-line extern uses fn fields, block uses extern_block */
        if (d->extern_block.decls) {
            fputs(",\"abi\":", fp); json_esc(fp, d->extern_block.abi ? d->extern_block.abi : "C");
            fputs(",\"decls\":[", fp);
            for (NifDecl *x = d->extern_block.decls; x; x = x->next) {
                if (x != d->extern_block.decls) fputc(',', fp);
                nif_decl_to_json(x, fp);
            }
            fputc(']', fp);
        } else {
            /* Single-line: name, params, ret */
            fputs(",\"name\":", fp); json_esc(fp, d->fn.name);
            fputs(",\"params\":[", fp);
            for (int i = 0; i < d->fn.param_count; i++) {
                if (i > 0) fputc(',', fp);
                fputc('{', fp);
                fprintf(fp, "\"name\":\"%s\",", d->fn.params[i].name);
                fputs("\"type\":", fp); json_type(d->fn.params[i].type, fp);
                fputc('}', fp);
            }
            fputs("],", fp);
            if (d->fn.ret_type) { fputs("\"ret\":", fp); json_type(d->fn.ret_type, fp); }
        }
        break;
    case DECL_VAR:
        fputs(",\"name\":", fp); json_esc(fp, d->global.name);
        if (d->global.type) { fputs(",\"type\":", fp); json_type(d->global.type, fp); }
        if (d->global.init) { fputs(",\"init\":", fp); json_expr(d->global.init, fp); }
        fprintf(fp, ",\"mut\":%s", d->global.is_mut ? "true" : "false");
        break;
    default: break;
    }
    fputc('}', fp);
}

void nif_ast_to_json(NifModule *m, FILE *fp) {
    fputs("{\"module\":", fp);
    if (m->name) { json_esc(fp, m->name); } else { fputs("null", fp); }
    fputs(",\"decls\":[", fp);
    int first = 1;
    for (NifDecl *d = m->decls; d; d = d->next) {
        if (!first) fputc(',', fp);
        first = 0;
        nif_decl_to_json(d, fp);
    }
    fputs("]}", fp);
}
