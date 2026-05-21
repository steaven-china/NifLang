#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"
#include "niflang/parser.h"
#include <stdlib.h>

/* ================================================================
 * Parser helpers
 * ================================================================ */

static void advance(NifParser *p) {
    p->cur = nif_lexer_next(p->lexer);
}

static bool check(NifParser *p, NifTokKind k) {
    return p->cur.kind == k;
}

static bool match(NifParser *p, NifTokKind k) {
    if (check(p, k)) { advance(p); return true; }
    return false;
}

static bool expect(NifParser *p, NifTokKind k) {
    if (check(p, k)) { advance(p); return true; }
    nif_error_push(p->errors, NIF_ERR_PARSE, p->cur.loc,
        "E001",
        nif_arena_sprintf(p->arena, "Expected '%s' but got '%s'",
            nif_tok_spelling(k), nif_tok_spelling(p->cur.kind)),
        nif_arena_sprintf(p->arena, "Insert '%s'", nif_tok_spelling(k)), 1);
    return false;
}

static NifLoc cur_loc(NifParser *p) {
    return p->cur.loc;
}

/* ================================================================
 * Known type names registry
 * ================================================================ */
#define MAX_KNOWN_TYPES 64
static const char *known_types[MAX_KNOWN_TYPES];
static int known_type_count = 0;

static bool is_known_type(const char *name) {
    for (int i = 0; i < known_type_count; i++)
        if (strcmp(known_types[i], name) == 0) return true;
    return false;
}
static void register_type(const char *name) {
    if (known_type_count < MAX_KNOWN_TYPES)
        known_types[known_type_count++] = name;
}

/* ================================================================
 * Forward declarations
 * ================================================================ */

static NifExpr *parse_expr(NifParser *p);
static NifExpr *parse_expr_prec(NifParser *p, int min_prec);
static NifExpr *parse_expr_after(NifParser *p, NifExpr *lhs, int min_prec);
static NifExpr *parse_primary(NifParser *p);
static NifStmt *parse_stmt(NifParser *p);
static NifDecl *parse_decl(NifParser *p);
static NifDecl *parse_fn_sig(NifParser *p, NifLoc loc, bool is_pub);
static NifStmt *parse_expr_stmt(NifParser *p);


/* ================================================================
 * Type parsing
 * ================================================================ */
static NifType *parse_type_full(NifParser *p) {
    /* Check built-in type names */
    static const struct { const char *name; NifTypeKind kind; } builtins[] = {
        {"i8", TYPE_I8}, {"i16", TYPE_I16}, {"i32", TYPE_I32}, {"i64", TYPE_I64},
        {"u8", TYPE_U8}, {"u16", TYPE_U16}, {"u32", TYPE_U32}, {"u64", TYPE_U64},
        {"f32", TYPE_F32}, {"f64", TYPE_F64},
        {"bool", TYPE_BOOL}, {"str", TYPE_STR}, {"string", TYPE_STR}, {"char", TYPE_CHAR},
        {"void", TYPE_VOID},
        {NULL, TYPE_VOID}
    };

    NifLoc loc = cur_loc(p);

    if (match(p, TOK_STAR)) {
        NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
        t->kind = TYPE_PTR; t->loc = loc;
        t->inner = parse_type_full(p);
        return t;
    }

    if (match(p, TOK_AMP)) {
        bool mut = match(p, TOK_MUT);
        NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
        t->kind = mut ? TYPE_MUTREF : TYPE_REF; t->loc = loc;
        t->inner = parse_type_full(p);
        return t;
    }

    if (match(p, TOK_LBRACKET)) {
        if (match(p, TOK_RBRACKET)) {
            NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
            t->kind = TYPE_SLICE; t->loc = loc;
            t->slice.elem = parse_type_full(p);
            return t;
        }
        parse_expr(p); /* size expression */
        expect(p, TOK_SEMI);
        NifType *elem = parse_type_full(p);
        expect(p, TOK_RBRACKET);
        NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
        t->kind = TYPE_ARRAY; t->loc = loc;
        t->array.elem = elem;
        t->array.size = -1; // will be resolved later
        return t;
    }

    if (check(p, TOK_FN)) {
        /* Function type: fn(params) -> ret */
        advance(p);
        expect(p, TOK_LPAREN);
        /* Skip params for now — simplified */
        while (!check(p, TOK_RPAREN) && !check(p, TOK_EOF)) advance(p);
        expect(p, TOK_RPAREN);
        NifType *ret = NULL;
        if (match(p, TOK_ARROW)) {
            ret = parse_type_full(p);
        }
        NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
        t->kind = TYPE_FN; t->loc = loc;
        t->fn_type.params = NULL;
        t->fn_type.param_count = 0;
        t->fn_type.ret = ret;
        return t;
    }

    if (check(p, TOK_IDENT)) {
        const char *name = nif_intern(p->intern, p->cur.start, p->cur.len);
        /* Check builtins */
        for (int i = 0; builtins[i].name; i++) {
            if (strcmp(name, builtins[i].name) == 0) {
                advance(p);
                NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
                t->kind = builtins[i].kind; t->loc = loc;
                return t;
            }
        }
        advance(p);
        NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
        t->kind = TYPE_NAMED; t->loc = loc;
        t->name = name;
        return t;
    }

    nif_error_push(p->errors, NIF_ERR_PARSE, loc,
        "E002", "Expected a type name", "Use: i8, i32, f64, bool, str, or a struct name", 1);
    NifType *t = nif_arena_alloc(p->arena, sizeof(NifType));
    t->kind = TYPE_VOID; t->loc = loc;
    return t;
}

/* ================================================================
 * Expression parsing — Pratt parser
 * ================================================================ */

/* Precedence levels (higher = tighter binding) */
static int prec(NifTokKind k) {
    switch (k) {
    case TOK_QUESQUES:  return 1;
    case TOK_PIPEPIPE:  return 2;
    case TOK_AMPAMP:    return 4;
    case TOK_PIPE:      return 5;
    case TOK_CARET:     return 6;
    case TOK_AMP:       return 7;
    case TOK_EQEQ: case TOK_NOTEQ: return 8;
    case TOK_LT: case TOK_GT: case TOK_LTEQ: case TOK_GTEQ: return 9;
    case TOK_SHL: case TOK_SHR: return 10;
    case TOK_PLUS: case TOK_MINUS: return 11;
    case TOK_STAR: case TOK_SLASH: case TOK_PERCENT: return 12;
    default: return -1;
    }
}

static NifExpr *parse_primary(NifParser *p);

static NifExpr *parse_expr_prec(NifParser *p, int min_prec) {
    return parse_expr_after(p, parse_primary(p), min_prec);
}

/* Continue parsing after an already-parsed primary expression */
static NifExpr *parse_expr_after(NifParser *p, NifExpr *lhs, int min_prec) {
    for (;;) {
        NifTokKind op = p->cur.kind;

        /* Postfix operators — ALWAYS handled, no precedence check */
        if (op == TOK_DOT) {
            advance(p);
            if (check(p, TOK_IDENT)) {
                const char *field = nif_intern(p->intern, p->cur.start, p->cur.len);
                advance(p);
                
                /* _source is the dereference operator */
                if (strcmp(field, "_source") == 0) {
                    fputs("_source deref\n", stderr); fflush(stderr);
                    NifExpr *e = nif_arena_alloc(p->arena, sizeof(NifExpr));
                    e->kind = EXPR_UNARY; e->loc = cur_loc(p); e->type_hint = NULL;
                    e->op = TOK_STAR;
                    e->unary.operand = lhs;
                    lhs = e;
                    continue;
                }
                
                if (check(p, TOK_LPAREN)) {
                    /* Method call: obj.method(args) */
                    advance(p);
                    NifExpr **args = NULL;
                    int arg_count = 0;
                    if (!check(p, TOK_RPAREN)) {
                        args = nif_arena_alloc(p->arena, sizeof(NifExpr*));
                        args[0] = parse_expr(p);
                        arg_count = 1;
                        while (match(p, TOK_COMMA)) {
                            NifExpr **new_args = nif_arena_alloc(p->arena, (arg_count + 1) * sizeof(NifExpr*));
                            memcpy(new_args, args, arg_count * sizeof(NifExpr*));
                            args = new_args;
                            args[arg_count++] = parse_expr(p);
                        }
                    }
                    expect(p, TOK_RPAREN);
                    lhs = nif_expr_method(p->arena, cur_loc(p), lhs, field, args, arg_count);
                } else {
                    lhs = nif_expr_field(p->arena, cur_loc(p), lhs, field);
                }
                continue;
            }
            continue;
        }

        if (op == TOK_LBRACKET) {
            advance(p);
            NifExpr *idx = parse_expr(p);
            expect(p, TOK_RBRACKET);
            lhs = nif_expr_index(p->arena, cur_loc(p), lhs, idx);
            continue;
        }

        if (op == TOK_LBRACE && lhs->kind == EXPR_IDENT) {
            /* Struct literal: Name { fields } — only for known type names */
            if (is_known_type(lhs->ident)) {
                advance(p);
                const char *struct_name = lhs->ident;
            NifExpr *e = nif_arena_alloc(p->arena, sizeof(NifExpr));
            e->kind = EXPR_STRUCT_LIT; e->loc = cur_loc(p); e->type_hint = NULL; e->op = 0;
            e->struct_lit.name = struct_name;
            e->struct_lit.fields = NULL;
            e->struct_lit.field_count = 0;

            typedef struct { const char *name; NifExpr *val; } Field;
            Field *fields = NULL;
            int fc = 0;

            if (!check(p, TOK_RBRACE)) {
                do {
                    const char *fname = NULL;
                    if (check(p, TOK_IDENT)) {
                        fname = nif_intern(p->intern, p->cur.start, p->cur.len);
                        advance(p);
                        if (!check(p, TOK_COLON)) {
                            /* Shorthand: { name } means { name: name } */
                            Field *nf = nif_arena_alloc(p->arena, (fc + 1) * sizeof(Field));
                            if (fields) memcpy(nf, fields, fc * sizeof(Field));
                            fields = nf;
                            fields[fc].name = fname;
                            fields[fc].val = nif_expr_ident(p->arena, cur_loc(p), fname);
                            fc++;
                            if (!match(p, TOK_COMMA)) break;
                            continue;
                        }
                        /* Has colon, parse value */
                        expect(p, TOK_COLON); /* already checked */
                    }
                    NifExpr *val = parse_expr(p);
                    Field *nf = nif_arena_alloc(p->arena, (fc + 1) * sizeof(Field));
                    if (fields) memcpy(nf, fields, fc * sizeof(Field));
                    fields = nf;
                    fields[fc].name = fname ? fname : "";
                    fields[fc].val = val;
                    fc++;
                } while (match(p, TOK_COMMA));
            }
            expect(p, TOK_RBRACE);
            e->struct_lit.fields = (void*)fields;
            e->struct_lit.field_count = fc;
            lhs = e;
            continue;
            } /* if (is_type) */
            /* If not a type, fall through to binary operator handling */
        }

        if (op == TOK_LPAREN) {
            if (p->lexer->has_peeked) {
                p->lexer->has_peeked = false;
            }
            advance(p);
            NifExpr **args = NULL;
            int arg_count = 0;
            if (!check(p, TOK_RPAREN)) {
                args = nif_arena_alloc(p->arena, sizeof(NifExpr*));
                args[0] = parse_expr(p);
                arg_count = 1;
                while (match(p, TOK_COMMA)) {
                    NifExpr **new_args = nif_arena_alloc(p->arena, (arg_count + 1) * sizeof(NifExpr*));
                    memcpy(new_args, args, arg_count * sizeof(NifExpr*));
                    args = new_args;
                    args[arg_count++] = parse_expr(p);
                }
            }
            expect(p, TOK_RPAREN);
            lhs = nif_expr_call(p->arena, cur_loc(p), lhs, args, arg_count);
            continue;
        }

        if (op == TOK_AS) {
            advance(p);
            NifType *t = parse_type_full(p);
            NifExpr *e = nif_arena_alloc(p->arena, sizeof(NifExpr));
            e->kind = EXPR_CAST; e->loc = cur_loc(p); e->type_hint = NULL; e->op = 0;
            e->cast.expr = lhs; e->cast.target = t;
            lhs = e;
            continue;
        }

        /* Binary operators — check precedence */
        int p2 = prec(op);
        if (p2 < min_prec) break;

        advance(p);
        NifExpr *rhs = parse_expr_prec(p, p2 + 1);
        lhs = nif_expr_binary(p->arena, cur_loc(p), op, lhs, rhs);
    }
    return lhs;
}

static NifExpr *parse_primary(NifParser *p) {
    NifLoc loc = cur_loc(p);

    /* Unary operators */
    if (match(p, TOK_MINUS)) {
        NifExpr *operand = parse_primary(p);
        return nif_expr_unary(p->arena, loc, TOK_MINUS, operand);
    }
    if (match(p, TOK_NOT)) {
        NifExpr *operand = parse_primary(p);
        return nif_expr_unary(p->arena, loc, TOK_NOT, operand);
    }
    if (match(p, TOK_AMP)) {
        NifExpr *operand = parse_primary(p);
        return nif_expr_unary(p->arena, loc, TOK_AMP, operand);
    }
    if (match(p, TOK_STAR)) {
        NifExpr *operand = parse_primary(p);
        return nif_expr_unary(p->arena, loc, TOK_STAR, operand);
    }
    if (match(p, TOK_TILDE)) {
        NifExpr *operand = parse_primary(p);
        return nif_expr_unary(p->arena, loc, TOK_TILDE, operand);
    }
    if (match(p, TOK_ORIGIN)) {
        NifExpr *operand = parse_primary(p);
        return nif_expr_unary(p->arena, loc, TOK_ORIGIN, operand);
    }

    /* Integer */
    if (check(p, TOK_INT)) {
        uint64_t val = p->cur.val.i64;
        advance(p);
        return nif_expr_int(p->arena, loc, val);
    }

    /* Float */
    if (check(p, TOK_FLOAT)) {
        double val = p->cur.val.f64;
        advance(p);
        return nif_expr_float(p->arena, loc, val);
    }

    /* String */
    if (check(p, TOK_STRING)) {
        const char *val = p->cur.start;  // already arena-allocated by lexer
        advance(p);
        return nif_expr_string(p->arena, loc, val);
    }

    /* Char */
    if (check(p, TOK_CHAR)) {
        uint64_t val = p->cur.val.i64;
        advance(p);
        NifExpr *e = nif_arena_alloc(p->arena, sizeof(NifExpr));
        e->kind = EXPR_CHAR; e->loc = loc; e->type_hint = NULL; e->op = 0; e->i64 = val;
        return e;
    }

    /* Bool, null */
    if (match(p, TOK_TRUE))  return nif_expr_bool(p->arena, loc, true);
    if (match(p, TOK_FALSE)) return nif_expr_bool(p->arena, loc, false);
    if (match(p, TOK_NULL))  return nif_expr_null(p->arena, loc);

    /* Self */
    if (match(p, TOK_SELF))
        return nif_expr_ident(p->arena, loc, "self");

    /* Identifier */
    if (check(p, TOK_IDENT)) {
        const char *name = nif_intern(p->intern, p->cur.start, p->cur.len);
        advance(p);
        return nif_expr_ident(p->arena, loc, name);
    }

    /* Grouping */
    if (match(p, TOK_LPAREN)) {
        NifExpr *e = parse_expr(p);
        expect(p, TOK_RPAREN);
        return e;
    }

    /* Struct literal: Name { fields } or { fields } */
    if (check(p, TOK_LBRACE)) {
        /* Anonymous struct literal or struct literal with name already consumed */
        advance(p);
        NifExpr *e = nif_arena_alloc(p->arena, sizeof(NifExpr));
        e->kind = EXPR_STRUCT_LIT; e->loc = loc; e->type_hint = NULL; e->op = 0;
        e->struct_lit.name = NULL;
        e->struct_lit.fields = NULL;
        e->struct_lit.field_count = 0;

        typedef struct { const char *name; NifExpr *val; } Field;
        Field *fields = NULL;
        int fc = 0;

        if (!check(p, TOK_RBRACE)) {
            do {
                const char *fname = NULL;
                if (check(p, TOK_IDENT)) {
                    fname = nif_intern(p->intern, p->cur.start, p->cur.len);
                    advance(p);
                    if (match(p, TOK_COLON)) {
                        /* named field */
                    } else {
                        /* shorthand: { name } means { name: name } */
                        Field *nf = nif_arena_alloc(p->arena, (fc + 1) * sizeof(Field));
                        if (fields) { memcpy(nf, fields, fc * sizeof(Field)); }
                        fields = nf;
                        fields[fc].name = fname;
                        fields[fc].val = nif_expr_ident(p->arena, loc, fname);
                        fc++;
                        if (!match(p, TOK_COMMA)) break;
                        continue;
                    }
                }
                NifExpr *val = parse_expr(p);
                Field *nf = nif_arena_alloc(p->arena, (fc + 1) * sizeof(Field));
                if (fields) { memcpy(nf, fields, fc * sizeof(Field)); }
                fields = nf;
                fields[fc].name = fname ? fname : "";
                fields[fc].val = val;
                fc++;
            } while (match(p, TOK_COMMA));
        }
        expect(p, TOK_RBRACE);
        e->struct_lit.fields = (void*)fields;
        e->struct_lit.field_count = fc;
        return e;
    }

    /* Array literal: [expr, ...] */
    if (check(p, TOK_LBRACKET)) {
        advance(p);
        NifExpr *e = nif_arena_alloc(p->arena, sizeof(NifExpr));
        e->kind = EXPR_ARRAY_LIT; e->loc = loc; e->type_hint = NULL; e->op = 0;
        e->array_lit.items = NULL;
        e->array_lit.count = 0;
        if (!check(p, TOK_RBRACKET)) {
            NifExpr **items = NULL;
            int count = 0;
            do {
                NifExpr **ni = nif_arena_alloc(p->arena, (count + 1) * sizeof(NifExpr*));
                if (items) { memcpy(ni, items, count * sizeof(NifExpr*)); }
                items = ni;
                items[count++] = parse_expr(p);
            } while (match(p, TOK_COMMA));
            e->array_lit.items = items;
            e->array_lit.count = count;
        }
        expect(p, TOK_RBRACKET);
        return e;
    }

    nif_error_push(p->errors, NIF_ERR_PARSE, loc,
        "E003", "Expected an expression",
        "Try: a literal, identifier, or '(' expression ')'", 1);
    return nif_expr_int(p->arena, loc, 0); // error recovery
}

static NifExpr *parse_expr(NifParser *p) {
    return parse_expr_prec(p, 0);
}

/* ================================================================
 * Statement parsing
 * ================================================================ */

static NifStmt *parse_block(NifParser *p) {
    NifLoc loc = cur_loc(p);
    expect(p, TOK_LBRACE);
    NifStmt **stmts = NULL;
    int count = 0;
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        NifStmt *s = parse_stmt(p);
        if (s) {
            NifStmt **ns = nif_arena_alloc(p->arena, (count + 1) * sizeof(NifStmt*));
            if (stmts) { memcpy(ns, stmts, count * sizeof(NifStmt*)); }
            stmts = ns;
            stmts[count++] = s;
        }
    }
    expect(p, TOK_RBRACE);
    return nif_stmt_block(p->arena, loc, stmts, count);
}

static NifStmt *parse_expr_stmt(NifParser *p) {
    NifLoc loc = cur_loc(p);
    p->lexer->has_peeked = false;

    if (check(p, TOK_IDENT)) {
        const char *name = nif_intern(p->intern, p->cur.start, p->cur.len);
        p->lexer->has_peeked = false;  /* re-clear just before consume */
        advance(p); /* consume name */
        
        if (match(p, TOK_COLONEQ)) {
            NifExpr *init = parse_expr(p);
            match(p, TOK_SEMI);
            return nif_stmt_var(p->arena, loc, name, NULL, init, false);
        }
        
        if (match(p, TOK_COLON)) {
            NifType *type = parse_type_full(p);
            NifExpr *init = NULL;
            if (match(p, TOK_EQ)) init = parse_expr(p);
            match(p, TOK_SEMI);
            return nif_stmt_var(p->arena, loc, name, type, init, false);
        }
        
        if (match(p, TOK_EQ)) {
            NifExpr *lhs = nif_expr_ident(p->arena, loc, name);
            NifExpr *rhs = parse_expr(p);
            match(p, TOK_SEMI);
            return nif_stmt_assign(p->arena, loc, lhs, rhs);
        }

        /* a[i] = rhs  — array element assignment */
        if (check(p, TOK_LBRACKET)) {
            advance(p); /* consume [ */
            NifExpr *idx = parse_expr(p);
            expect(p, TOK_RBRACKET);
            if (match(p, TOK_EQ)) {
                NifExpr *lhs = nif_expr_index(p->arena, loc, nif_expr_ident(p->arena, loc, name), idx);
                NifExpr *rhs = parse_expr(p);
                match(p, TOK_SEMI);
                return nif_stmt_assign(p->arena, loc, lhs, rhs);
            }
            /* a[i] without = — parse as expression */
            NifExpr *ident = nif_expr_ident(p->arena, loc, name);
            NifExpr *expr = parse_expr_after(p, ident, 0);
            match(p, TOK_SEMI);
            return nif_stmt_expr(p->arena, loc, expr);
        }
        
        /* Not decl/assign — parse as expression from pre-consumed ident */
        NifExpr *ident = nif_expr_ident(p->arena, loc, name);
        p->lexer->has_peeked = false;  /* clear before parse_expr_after */
        NifExpr *expr = parse_expr_after(p, ident, 0);
        match(p, TOK_SEMI);
        return nif_stmt_expr(p->arena, loc, expr);
    }

    NifExpr *expr = parse_expr(p);
    if (match(p, TOK_EQ) && expr && (expr->kind == EXPR_IDENT || expr->kind == EXPR_INDEX)) {
        /* Bare assignment (e.g. x = 5, a[i] = 5) */
        NifExpr *rhs = parse_expr(p);
        match(p, TOK_SEMI);
        return nif_stmt_assign(p->arena, loc, expr, rhs);
    }
    match(p, TOK_SEMI);
    return nif_stmt_expr(p->arena, loc, expr);
}

static NifStmt *parse_stmt(NifParser *p) {
    NifLoc loc = cur_loc(p);

    /* Empty statement */
    if (match(p, TOK_SEMI)) {
        return nif_stmt_block(p->arena, loc, NULL, 0);
    }

    /* return */
    if (match(p, TOK_RETURN)) {
        NifExpr *val = NULL;
        if (!check(p, TOK_SEMI) && !check(p, TOK_RBRACE) && !check(p, TOK_EOF))
            val = parse_expr(p);
        match(p, TOK_SEMI);
        return nif_stmt_return(p->arena, loc, val);
    }

    /* if */
    if (match(p, TOK_IF)) {
        NifExpr *cond = parse_expr(p);
        NifStmt *then_body = parse_block(p);
        NifStmt *else_body = NULL;
        if (match(p, TOK_ELSE)) {
            if (check(p, TOK_IF)) {
                else_body = parse_stmt(p);
            } else {
                else_body = parse_block(p);
            }
        }
        return nif_stmt_if(p->arena, loc, cond, then_body, else_body);
    }

    /* while */
    if (match(p, TOK_WHILE)) {
        NifExpr *cond = parse_expr(p);
        NifStmt *body = parse_block(p);
        return nif_stmt_while(p->arena, loc, cond, body);
    }

    /* for */
    if (match(p, TOK_FOR)) {
        if (!check(p, TOK_IDENT)) {
            nif_error_push(p->errors, NIF_ERR_PARSE, cur_loc(p),
                "E005", "Expected loop variable after for", "Add identifier", 1);
            return NULL;
        }
        const char *var = nif_intern(p->intern, p->cur.start, p->cur.len);
        advance(p);
        if (check(p, TOK_IDENT) && strncmp(p->cur.start, "in", p->cur.len) == 0) {
            advance(p);
        } else {
            expect(p, TOK_IDENT);
        }
        NifExpr *iter = parse_expr(p);
        NifStmt *body = parse_block(p);
        return nif_stmt_for(p->arena, loc, var, iter, body);
    }

    /* loop */
    if (match(p, TOK_LOOP)) {
        NifStmt *body = parse_block(p);
        return nif_stmt_loop(p->arena, loc, body);
    }

    /* spawn { body } — launch thread */
    if (match(p, TOK_SPAWN)) {
        NifStmt *body = parse_block(p);
        NifStmt *s = nif_arena_alloc(p->arena, sizeof(NifStmt));
        s->kind = STMT_SPAWN; s->loc = loc;
        s->spawn_stmt.body = body;
        return s;
    }

    /* sync — wait for all spawns */
    if (match(p, TOK_SYNC)) {
        match(p, TOK_SEMI);
        NifStmt *s = nif_arena_alloc(p->arena, sizeof(NifStmt));
        s->kind = STMT_SYNC; s->loc = loc;
        return s;
    }

    /* break / continue */
    if (match(p, TOK_BREAK)) {
        match(p, TOK_SEMI);
        return nif_stmt_break(p->arena, loc);
    }
    if (match(p, TOK_CONTINUE)) {
        match(p, TOK_SEMI);
        return nif_stmt_continue(p->arena, loc);
    }

    /* Block */
    if (check(p, TOK_LBRACE)) {
        return parse_block(p);
    }

    /* Expression or variable decl */
    return parse_expr_stmt(p);
}

/* ================================================================
 * Declaration parsing
 * ================================================================ */

#if 0 /* Old parse_fn — replaced by parse_fn_sig */
static NifDecl *parse_fn(NifParser *p, bool is_pub) {
    NifLoc loc = cur_loc(p);
    advance(p); // consume 'fn'

    /* Check for method syntax: fn (self: &Type) name(...) */
    bool is_method = check(p, TOK_LPAREN);
    NifParam self_param;
    bool has_self = false;

    if (is_method) {
        advance(p); // consume '('
        if (!check(p, TOK_RPAREN)) {
            const char *self_name = nif_intern(p->intern, p->cur.start, p->cur.len);
            advance(p);
            expect(p, TOK_COLON);
            NifType *self_type = parse_type_full(p);
            self_param.name = self_name;
            self_param.type = self_type;
            self_param.default_val = NULL;
            self_param.loc = loc;
            has_self = true;
        }
        expect(p, TOK_RPAREN);
    }

    /* Function/method name */
    if (!check(p, TOK_IDENT)) {
        nif_error_push(p->errors, NIF_ERR_PARSE, cur_loc(p),
            "E006", "Expected function name after fn", "Add a name", 1);
        return NULL;
    }
    const char *name = nif_intern(p->intern, p->cur.start, p->cur.len);
    advance(p);

    /* Parameters */
    expect(p, TOK_LPAREN);
    NifParam *params = NULL;
    int param_count = 0;

    /* If method, add self as first param */
    if (has_self) {
        params = nif_arena_alloc(p->arena, sizeof(NifParam));
        params[0] = self_param;
        param_count = 1;
    }

    if (!check(p, TOK_RPAREN)) {
        do {
            /* Handle variadic ... */
            if (check(p, TOK_DOTDOTDOT)) {
                advance(p);
                /* Add a sentinel param to indicate variadic */
                NifParam *np = nif_arena_alloc(p->arena, (param_count + 1) * sizeof(NifParam));
                if (params) memcpy(np, params, param_count * sizeof(NifParam));
                params = np;
                params[param_count++] = (NifParam){
                    .name = "...", .type = NULL, .default_val = NULL, .loc = loc
                };
                break;
            }
            if (!check(p, TOK_IDENT)) break;
            const char *pname = nif_intern(p->intern, p->cur.start, p->cur.len);
            advance(p);
            expect(p, TOK_COLON);
            NifType *ptype = parse_type_full(p);

            NifExpr *default_val = NULL;
            if (match(p, TOK_EQ)) {
                default_val = parse_expr(p);
            }

            NifParam *np = nif_arena_alloc(p->arena, (param_count + 1) * sizeof(NifParam));
            if (params) memcpy(np, params, param_count * sizeof(NifParam));
            params = np;
            params[param_count++] = (NifParam){
                .name = pname, .type = ptype, .default_val = default_val, .loc = loc
            };
        } while (match(p, TOK_COMMA));
    }
    expect(p, TOK_RPAREN);

    /* Return type */
    NifType *ret_type = NULL;
    if (match(p, TOK_ARROW) || match(p, TOK_COLON)) {
        ret_type = parse_type_full(p);
    }

    /* Body (optional — extern declarations have no body) */
    NifStmt *body = NULL;
    if (check(p, TOK_LBRACE)) {
        body = parse_block(p);
    }

    NifDecl *d = nif_decl_fn(p->arena, loc, name, params, param_count, ret_type, body);
    d->is_pub = is_pub;
    return d;
}
#endif /* old parse_fn */

#if 0 /* Old parse_struct_decl — replaced by :: syntax */
static NifDecl *parse_struct_decl(NifParser *p, bool is_pub) {
    NifLoc loc = cur_loc(p);
    advance(p); // consume 'struct'

    if (!check(p, TOK_IDENT)) {
        nif_error_push(p->errors, NIF_ERR_PARSE, cur_loc(p),
            "E007", "Expected struct name", "Add a name", 1);
        return NULL;
    }
    const char *name = nif_intern(p->intern, p->cur.start, p->cur.len);
    advance(p);

    NifDecl *d = nif_decl_struct(p->arena, loc, name);
    d->is_pub = is_pub;

    expect(p, TOK_LBRACE);

    typedef struct { const char *name; NifType *type; NifExpr *default_val; } SField;
    SField *fields = NULL;
    int fc = 0;

    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        if (!check(p, TOK_IDENT)) break;
        const char *fname = nif_intern(p->intern, p->cur.start, p->cur.len);
        advance(p);
        expect(p, TOK_COLON);
        NifType *ftype = parse_type_full(p);

        NifExpr *fdef = NULL;
        if (match(p, TOK_EQ)) fdef = parse_expr(p);

        SField *nf = nif_arena_alloc(p->arena, (fc + 1) * sizeof(SField));
        if (fields) memcpy(nf, fields, fc * sizeof(SField));
        fields = nf;
        fields[fc].name = fname;
        fields[fc].type = ftype;
        fields[fc].default_val = fdef;
        fc++;

        if (!match(p, TOK_COMMA)) {
            if (!check(p, TOK_RBRACE)) {
                // maybe newline-separated, try to continue
                if (!check(p, TOK_IDENT)) break;
            }
        }
    }
    expect(p, TOK_RBRACE);

    d->struct_decl.fields = (void*)fields;
    d->struct_decl.field_count = fc;
    return d;
}
#endif /* old parse_struct_decl */

static NifDecl *parse_impl(NifParser *p, bool is_pub) {
    NifLoc loc = cur_loc(p);
    advance(p); // consume 'impl'

    NifType *target = parse_type_full(p);

    /* Optional protocol name */
    if (match(p, TOK_COLON)) {
        NifType *protocol = parse_type_full(p);
        (void)protocol;
    }

    NifDecl *d = nif_decl_impl(p->arena, loc, target);
    d->is_pub = is_pub;

    /* Try to find struct and copy field names for codegen */
    /* We store field names on the impl node itself */
    
    expect(p, TOK_LBRACE);
    while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
        /* Methods: name(): ret { body } — no 'fn' keyword */
        NifDecl *method = parse_fn_sig(p, cur_loc(p), false);
        if (method) {
            /* Inject self as first parameter */
            NifParam *new_params = nif_arena_alloc(p->arena, (method->fn.param_count + 1) * sizeof(NifParam));
            NifType *self_type = nif_arena_alloc(p->arena, sizeof(NifType));
            if (target->kind == TYPE_NAMED) {
                self_type->kind = TYPE_REF; self_type->loc = loc;
                self_type->inner = target;
            } else {
                self_type->kind = target->kind; self_type->loc = loc;
            }
            new_params[0] = (NifParam){ .name = "self", .type = self_type };
            
            /* Copy and auto-reference struct params */
            if (method->fn.param_count > 0) {
                for (int i = 0; i < method->fn.param_count; i++) {
                    NifType *pt = method->fn.params[i].type;
                    /* If param is a named struct type, auto-wrap in &T */
                    if (pt && pt->kind == TYPE_NAMED) {
                        NifType *ref = nif_arena_alloc(p->arena, sizeof(NifType));
                        ref->kind = TYPE_REF; ref->loc = loc;
                        ref->inner = pt;
                        method->fn.params[i].type = ref;
                    }
                    new_params[i + 1] = method->fn.params[i];
                }
            }
            method->fn.params = new_params;
            method->fn.param_count++;
            
            if (!d->impl.tail) {
                d->impl.methods = d->impl.tail = method;
            } else {
                d->impl.tail->next = method;
                d->impl.tail = method;
            }
        }
    }
    expect(p, TOK_RBRACE);
    return d;
}

static NifDecl *parse_extern(NifParser *p) {
    NifLoc loc = cur_loc(p);
    advance(p); // consume 'extern'

    /* extern name(params): ret */
    NifDecl *d = parse_fn_sig(p, loc, false);
    if (d) {
        d->kind = DECL_EXTERN;
    }
    return d;
}

/* Parse a function signature (name + params + ret + optional body) */
static NifDecl *parse_fn_sig(NifParser *p, NifLoc loc, bool is_pub) {
    if (!check(p, TOK_IDENT)) {
        nif_error_push(p->errors, NIF_ERR_PARSE, cur_loc(p),
            "E006", "Expected function name", "Add a name", 1);
        return NULL;
    }
    const char *name = nif_intern(p->intern, p->cur.start, p->cur.len);
    advance(p);

    /* Parameters */
    expect(p, TOK_LPAREN);
    NifParam *params = NULL;
    int param_count = 0;

    if (!check(p, TOK_RPAREN)) {
        do {
            if (check(p, TOK_DOTDOTDOT)) {
                advance(p);
                NifParam *np = nif_arena_alloc(p->arena, (param_count + 1) * sizeof(NifParam));
                if (params) memcpy(np, params, param_count * sizeof(NifParam));
                params = np;
                params[param_count++] = (NifParam){
                    .name = "...", .type = NULL, .default_val = NULL, .loc = loc
                };
                break;
            }
            if (!check(p, TOK_IDENT)) break;
            const char *pname = nif_intern(p->intern, p->cur.start, p->cur.len);
            advance(p);
            expect(p, TOK_COLON);
            NifType *ptype = parse_type_full(p);
            NifParam *np = nif_arena_alloc(p->arena, (param_count + 1) * sizeof(NifParam));
            if (params) memcpy(np, params, param_count * sizeof(NifParam));
            params = np;
            params[param_count++] = (NifParam){
                .name = pname, .type = ptype, .default_val = NULL, .loc = loc
            };
        } while (match(p, TOK_COMMA));
    }
    expect(p, TOK_RPAREN);

    /* Return type */
    NifType *ret_type = NULL;
    if (match(p, TOK_COLON)) {
        ret_type = parse_type_full(p);
    }

    /* Body (optional) */
    NifStmt *body = NULL;
    if (check(p, TOK_LBRACE)) {
        body = parse_block(p);
    }

    NifDecl *d = nif_decl_fn(p->arena, loc, name, params, param_count, ret_type, body);
    d->is_pub = is_pub;
    return d;
}

static NifDecl *parse_decl(NifParser *p) {
    NifLoc loc = cur_loc(p);

    /* fn { ... } — function block */
    if (check(p, TOK_FN)) {
        advance(p);
        NifDecl *d = nif_arena_alloc(p->arena, sizeof(NifDecl));
        d->kind = DECL_FN; d->loc = loc; d->is_pub = false; d->next = NULL;
        if (check(p, TOK_LBRACE)) {
            /* fn { ... } — block of functions */
            advance(p);
            NifDecl *head = NULL, *tail = NULL;
            while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                NifDecl *fn = parse_fn_sig(p, cur_loc(p), false);
                if (fn) {
                    if (!head) head = tail = fn;
                    else { tail->next = fn; tail = fn; }
                }
            }
            expect(p, TOK_RBRACE);
            return head; /* return first function; others are linked via next */
        } else {
            /* fn name(...) — single function (old style) */
            NifDecl *fn = parse_fn_sig(p, loc, false);
            return fn;
        }
    }

    /* Name :: { ... } — type definition */
    if (check(p, TOK_IDENT)) {
        const char *name = nif_intern(p->intern, p->cur.start, p->cur.len);
        advance(p); /* consume name */
        
        if (check(p, TOK_DOUBLECOLON)) {
            advance(p); /* consume :: */
            register_type(name);
            expect(p, TOK_LBRACE);
            NifDecl *d = nif_decl_struct(p->arena, loc, name);
            typedef struct { const char *name; NifType *type; NifExpr *def; } SField;
            SField *fields = NULL;
            int fc = 0;
            while (!check(p, TOK_RBRACE) && !check(p, TOK_EOF)) {
                if (!check(p, TOK_IDENT)) break;
                const char *fname = nif_intern(p->intern, p->cur.start, p->cur.len);
                advance(p);
                expect(p, TOK_COLON);
                NifType *ftype = parse_type_full(p);
                SField *nf = nif_arena_alloc(p->arena, (fc + 1) * sizeof(SField));
                if (fields) memcpy(nf, fields, fc * sizeof(SField));
                fields = nf;
                fields[fc].name = fname; fields[fc].type = ftype; fields[fc].def = NULL;
                fc++;
                if (!match(p, TOK_COMMA)) {
                    if (!check(p, TOK_RBRACE) && !check(p, TOK_IDENT)) break;
                }
            }
            expect(p, TOK_RBRACE);
            d->struct_decl.fields = (void*)fields;
            d->struct_decl.field_count = fc;
            return d;
        }
        /* IDENT not followed by :: at top level is an error */
        nif_error_push(p->errors, NIF_ERR_PARSE, loc,
            "E010", "Expected '::' after type name, or 'fn'/'impl'/'extern'",
            "Use 'Name :: { ... }' to define a type", 1);
        return NULL;
    }

    /* impl Name { ... } or impl Name: Protocol { ... } */
    if (check(p, TOK_IMPL)) {
        return parse_impl(p, false);
    }

    /* extern name(params): ret — single line */
    if (check(p, TOK_EXTERN)) {
        return parse_extern(p);
    }

    /* Fallback: try parsing as expression statement (for REPL/testing) */
    if (!check(p, TOK_EOF) && !check(p, TOK_RBRACE)) {
        NifStmt *s = parse_expr_stmt(p);
        if (s && s->kind == STMT_VAR) {
            /* Module-level variable */
            NifDecl *d = nif_arena_alloc(p->arena, sizeof(NifDecl));
            d->kind = DECL_VAR; d->loc = loc; d->is_pub = false; d->next = NULL;
            d->global.name = s->var.name;
            d->global.type = s->var.type;
            d->global.init = s->var.init;
            d->global.is_mut = s->var.is_mut;
            return d;
        }
        if (s && s->kind == STMT_EXPR) {
            /* Top-level expression — wrap in a synthetic main */
            NifParam *params = NULL;
            NifStmt *body = nif_stmt_block(p->arena, loc, &s, 1);
            NifType *ret = nif_arena_alloc(p->arena, sizeof(NifType));
            ret->kind = TYPE_I32; ret->loc = loc;
            return nif_decl_fn(p->arena, loc, "main", params, 0, ret, body);
        }
    }

    nif_error_push(p->errors, NIF_ERR_PARSE, cur_loc(p),
        "E009", "Expected a declaration (fn, impl, extern, or Name :: {})",
        "Use: fn{...} / Name :: {...} / impl Name{...} / extern name(...)", 1);
    advance(p);
    return NULL;
}

/* ================================================================
 * Module parsing
 * ================================================================ */

void nif_parser_init(NifParser *p, NifLexer *lexer, NifArena *arena, NifIntern *intern, NifErrorList *errors) {
    memset(p, 0, sizeof(*p));
    p->lexer = lexer;
    p->arena = arena;
    p->intern = intern;
    p->errors = errors;
    p->cur = nif_lexer_next(p->lexer);
}

NifModule *nif_parser_parse(NifParser *p) {
    NifModule *m = nif_arena_alloc(p->arena, sizeof(NifModule));
    m->decls = NULL;
    m->tail = NULL;
    m->name = NULL;

    while (!check(p, TOK_EOF)) {
        NifDecl *d = parse_decl(p);
        if (d) nif_module_add(m, d);
        if (nif_has_error(p->errors)) {
            if (p->errors->count > 20) break;
        }
    }
    return m;
}
