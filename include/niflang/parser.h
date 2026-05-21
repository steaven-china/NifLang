#ifndef NIF_PARSER_H
#define NIF_PARSER_H

#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"

/* Parser plugin interface */
typedef struct NifParser NifParser;

typedef void (*NifParserInitFn)(NifParser *p, NifLexer *lexer, NifArena *arena, NifIntern *intern, NifErrorList *errors);
typedef NifModule *(*NifParserParseFn)(NifParser *p);

typedef struct {
    NifParserInitFn  init;
    NifParserParseFn parse;
} NifParserVTable;

struct NifParser {
    NifParserVTable *vtable;
    NifLexer    *lexer;
    NifArena    *arena;
    NifIntern   *intern;
    NifErrorList *errors;
    NifToken     cur;
};

void       nif_parser_init(NifParser *p, NifLexer *lexer, NifArena *arena, NifIntern *intern, NifErrorList *errors);
NifModule *nif_parser_parse(NifParser *p);

#endif /* NIF_PARSER_H */
