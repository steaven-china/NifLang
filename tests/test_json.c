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
    
    NifLexer lexer;
    nif_lexer_init(&lexer, &arena, &intern, &errors);
    nif_lexer_start(&lexer, src, "test.nf");
    
    NifParser parser;
    nif_parser_init(&parser, &lexer, &arena, &intern, &errors);
    
    NifModule *m = nif_parser_parse(&parser);
    
    fprintf(stderr, "Parsing done, has_error=%d\n", nif_has_error(&errors));
    fflush(stderr);
    
    if (!nif_has_error(&errors)) {
        fprintf(stderr, "Writing JSON...\n");
        fflush(stderr);
        nif_ast_to_json(m, stdout);
        fprintf(stderr, "\nJSON done\n");
        fflush(stderr);
    } else {
        nif_error_print(&errors, stderr);
    }
    
    nif_error_free(&errors);
    nif_arena_destroy(&arena);
    return 0;
}
