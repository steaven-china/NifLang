#include <stdio.h>
#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"
#include "niflang/parser.h"

int main() {
    const char *src = 
        "fn add(a: i32, b: i32): i32 {\n"
        "    return a + b\n"
        "}\n"
        "\n"
        "fn main(): i32 {\n"
        "    let x := add(1, 2)\n"
        "    return x\n"
        "}\n";
    
    NifArena arena;
    nif_arena_init(&arena);
    
    NifIntern intern;
    nif_intern_init(&intern, &arena);
    
    NifErrorList errors;
    nif_error_init(&errors);
    
    NifLexer lexer;
    nif_lexer_init(&lexer, &arena, &intern, &errors);
    nif_lexer_start(&lexer, src, "test.nf");
    
    // Print all tokens first
    fprintf(stderr, "=== Tokens ===\n");
    for (int i = 0; i < 50; i++) {
        NifToken t = nif_lexer_next(&lexer);
        fprintf(stderr, "%2d: %s '%.*s'\n", i, nif_tok_spelling(t.kind), t.len, t.start);
        if (t.kind == TOK_EOF) break;
    }
    
    // Reset lexer
    nif_lexer_start(&lexer, src, "test.nf");
    
    fprintf(stderr, "\n=== Parsing ===\n");
    
    NifParser parser;
    nif_parser_init(&parser, &lexer, &arena, &intern, &errors);
    
    NifModule *m = nif_parser_parse(&parser);
    
    fprintf(stderr, "Done! errors=%d\n", nif_has_error(&errors));
    if (nif_has_error(&errors)) nif_error_print(&errors, stderr);
    
    nif_error_free(&errors);
    nif_arena_destroy(&arena);
    return 0;
}
