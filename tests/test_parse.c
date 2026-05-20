#include <stdio.h>
#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"
#include "niflang/parser.h"

int main() {
    const char *src = "fn main(): i32 { return 42 }";
    
    NifArena arena;
    nif_arena_init(&arena);
    
    NifIntern intern;
    nif_intern_init(&intern, &arena);
    
    NifErrorList errors;
    nif_error_init(&errors);
    
    fprintf(stderr, "1. lex init...\n");
    fflush(stderr);
    
    NifLexer lexer;
    nif_lexer_init(&lexer, &arena, &intern, &errors);
    nif_lexer_start(&lexer, src, "test.nf");
    
    fprintf(stderr, "2. parser init...\n");
    fflush(stderr);
    
    NifParser parser;
    nif_parser_init(&parser, &lexer, &arena, &intern, &errors);
    
    fprintf(stderr, "3. parsing... cur=%s\n", nif_tok_spelling(parser.cur.kind));
    fflush(stderr);
    
    NifModule *m = nif_parser_parse(&parser);
    
    fprintf(stderr, "4. done! has_error=%d\n", nif_has_error(&errors));
    fflush(stderr);
    
    if (nif_has_error(&errors)) {
        nif_error_print(&errors, stderr);
    }
    
    fprintf(stderr, "5. success\n");
    fflush(stderr);
    
    nif_error_free(&errors);
    nif_arena_destroy(&arena);
    return 0;
}
