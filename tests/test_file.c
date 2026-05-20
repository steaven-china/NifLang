#include <stdio.h>
#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"
#include "niflang/parser.h"

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(sz + 1);
    fread(buf, 1, sz, f);
    buf[sz] = '\0';
    fclose(f);
    return buf;
}

int main() {
    char *src = read_file("examples/minimal.nf");
    if (!src) { fprintf(stderr, "Cannot read file\n"); return 1; }
    
    NifArena arena;
    nif_arena_init(&arena);
    
    NifIntern intern;
    nif_intern_init(&intern, &arena);
    
    NifErrorList errors;
    nif_error_init(&errors);
    
    fprintf(stderr, "Lexer init...\n"); fflush(stderr);
    
    NifLexer lexer;
    nif_lexer_init(&lexer, &arena, &intern, &errors);
    nif_lexer_start(&lexer, src, "minimal.nf");
    
    fprintf(stderr, "Parser init...\n"); fflush(stderr);
    
    NifParser parser;
    nif_parser_init(&parser, &lexer, &arena, &intern, &errors);
    
    fprintf(stderr, "Parsing... first tok: %s\n", nif_tok_spelling(parser.cur.kind)); fflush(stderr);
    
    NifModule *m = nif_parser_parse(&parser);
    
    fprintf(stderr, "Done! errors=%d\n", nif_has_error(&errors)); fflush(stderr);
    
    if (nif_has_error(&errors)) {
        nif_error_print(&errors, stderr);
    } else {
        nif_ast_to_json(m, stdout);
    }
    
    nif_error_free(&errors);
    nif_arena_destroy(&arena);
    free(src);
    return 0;
}
