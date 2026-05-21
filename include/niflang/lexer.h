#ifndef NIF_LEXER_H
#define NIF_LEXER_H

#include "niflang/core.h"
#include "niflang/tok.h"

/* ================================================================
 * Lexer plugin interface — pluggable!
 * ================================================================ */

typedef struct NifLexer NifLexer;

typedef void (*NifLexerInitFn)(NifLexer *l, const char *source, const char *filename);
typedef NifToken (*NifLexerNextFn)(NifLexer *l);
typedef NifToken (*NifLexerPeekFn)(NifLexer *l);
typedef void (*NifLexerDestroyFn)(NifLexer *l);

typedef struct {
    NifLexerInitFn    init;
    NifLexerNextFn    next;
    NifLexerPeekFn    peek;
    NifLexerDestroyFn destroy;
} NifLexerVTable;

struct NifLexer {
    NifLexerVTable *vtable;

    /* State for the default lexer */
    const char *src;
    const char *ptr;
    const char *filename;
    int         line;
    int         col;
    NifToken    peeked;
    bool        has_peeked;
    NifArena   *arena;
    NifIntern  *intern;
    NifErrorList *errors;
};

/* Default lexer */
void nif_lexer_init(NifLexer *l, NifArena *arena, NifIntern *intern, NifErrorList *errors);
void nif_lexer_start(NifLexer *l, const char *source, const char *filename);
NifToken nif_lexer_next(NifLexer *l);
NifToken nif_lexer_peek(NifLexer *l);

/* Token name utilities */
const char *nif_tok_spelling(NifTokKind k);

#endif /* NIF_LEXER_H */
