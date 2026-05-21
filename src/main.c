#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"
#include "niflang/parser.h"
#include "niflang/codegen.h"

static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Error: cannot open '%s'\n", path);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(sz + 1);
    fread(buf, 1, sz, f);
    buf[sz] = '\0';
    fclose(f);
    return buf;
}

static void print_usage(void) {
    printf("Niflang — Speed-first, FOP/POP, machine-friendly language\n\n");
    printf("Usage:\n");
    printf("  niflang compile <file.nif> [-o <out>] [--cc tcc|gcc]\n");
    printf("  niflang ast     <file.nif> [--json]         Dump AST\n");
    printf("  niflang tokens  <file.nif>                  Dump tokens\n");
    printf("  niflang run     <file.nif> [--cc tcc|gcc]   Compile and run\n\n");
}

int main(int argc, char **argv) {
    const char *prog = argv[0];
    /* if invoked as nifexec with a file (not subcommand), auto-run */
    if (argc >= 2 && strstr(prog, "nifexec") && strstr(argv[1], ".nif")) {
        /* insert "run" before filename */
        memmove(&argv[2], &argv[1], (argc - 1) * sizeof(char*));
        argv[1] = "run";
        argc++;
    }
    if (argc < 2) {
        print_usage();
        return 1;
    }

    const char *cmd = argv[1];

    if (strcmp(cmd, "tokens") == 0) {
        if (argc < 3) { print_usage(); return 1; }

        char *src = read_file(argv[2]);
        if (!src) return 1;

        NifArena arena;
        nif_arena_init(&arena);

        NifIntern intern;
        nif_intern_init(&intern, &arena);

        NifErrorList errors;
        nif_error_init(&errors);

        NifLexer lexer;
        nif_lexer_init(&lexer, &arena, &intern, &errors);
        nif_lexer_start(&lexer, src, argv[2]);

        printf("Tokens for %s:\n", argv[2]);
        for (;;) {
            NifToken tok = nif_lexer_next(&lexer);
            if (tok.kind == TOK_EOF) break;
            printf("  %-12s '%.*s' at %d:%d\n",
                nif_tok_spelling(tok.kind),
                tok.len > 0 ? tok.len : 0, tok.start ? tok.start : "",
                tok.loc.line, tok.loc.col);
        }

        nif_error_free(&errors);
        nif_arena_destroy(&arena);
        free(src);
        return 0;
    }

    if (strcmp(cmd, "ast") == 0) {
        bool json = false;
        const char *input = NULL;

        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "--json") == 0) json = true;
            else if (!input) input = argv[i];
        }

        if (!input) { print_usage(); return 1; }

        char *src = read_file(input);
        if (!src) return 1;

        NifArena arena;
        nif_arena_init(&arena);

        NifIntern intern;
        nif_intern_init(&intern, &arena);

        NifErrorList errors;
        nif_error_init(&errors);

        /* Lex */
        NifLexer lexer;
        nif_lexer_init(&lexer, &arena, &intern, &errors);
        nif_lexer_start(&lexer, src, input);

        /* Parse */
        NifParser parser;
        nif_parser_init(&parser, &lexer, &arena, &intern, &errors);
        NifModule *mod = nif_parser_parse(&parser);

        if (nif_has_error(&errors)) {
            nif_error_print(&errors, stderr);
        }

        if (json) {
            nif_ast_to_json(mod, stdout);
            fputc('\n', stdout);
        } else {
            printf("AST for %s:\n", input);
            /* Simple dump — use JSON for now */
            nif_ast_to_json(mod, stdout);
            fputc('\n', stdout);
        }

        nif_error_free(&errors);
        nif_arena_destroy(&arena);
        free(src);
        return nif_has_error(&errors) ? 1 : 0;
    }

    if (strcmp(cmd, "compile") == 0 || strcmp(cmd, "run") == 0) {
        const char *input = NULL;
        const char *output = NULL;
        const char *cc = "gcc";
        const char *target = "c";     /* "c" or "x64" */

        for (int i = 2; i < argc; i++) {
            if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
                output = argv[++i];
            } else if (strcmp(argv[i], "--cc") == 0 && i + 1 < argc) {
                cc = argv[++i];
            } else if (strcmp(argv[i], "--target") == 0 && i + 1 < argc) {
                target = argv[++i];
            } else if (!input) {
                input = argv[i];
            }
        }

        if (!input) { print_usage(); return 1; }
        if (!output) {
            /* Default output name: input.nif → input.asm or .c */
            static char obuf[512];
            snprintf(obuf, sizeof(obuf), "%s.%s", input, (strcmp(target,"c")==0)?"c":"asm");
            char *dot = strrchr(obuf, '.');
            if (dot && strcmp(dot, ".nf.c") == 0) {
                *dot = '\0';
                strcat(obuf, ".c");
            }
            output = obuf;
        }

        char *src = read_file(input);
        if (!src) return 1;

        /* Handle shebang: skip #!... line */
        if (src[0] == '#' && src[1] == '!') {
            char *nl = strchr(src, '\n');
            if (nl) memmove(src, nl + 1, strlen(nl));
        }

        /* Preprocess: inline import "path" */
        {
            char *out = NULL; size_t ol = 0;
            char *s = src;
            while (*s) {
                while (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r') {
                    out = realloc(out, ol + 2); out[ol++] = *s++;
                }
                if (strncmp(s, "import", 6) == 0 && (s[6] == ' ' || s[6] == '\t')) {
                    s += 6; while (*s == ' ' || *s == '\t') s++;
                    char *path = NULL;
                    if (*s == '"') {
                        /* quoted path: import "lib/math.nif" */
                        s++; const char *ps = s;
                        while (*s && *s != '"') s++;
                        size_t pl = s - ps; if (*s == '"') s++;
                        path = malloc(pl + 1);
                        memcpy(path, ps, pl); path[pl] = 0;
                    } else {
                        /* bare name: import math → lib/math.nif */
                        const char *is = s;
                        while (*s && *s != ' ' && *s != '\t' && *s != '\n' && *s != '\r') s++;
                        size_t il = s - is;
                        path = malloc(il + 10);
                        snprintf(path, il + 10, "lib/%.*s.nif", (int)il, is);
                    }
                    if (path) {
                        FILE *f = fopen(path, "rb");
                        if (f) { fseek(f,0,SEEK_END); long sz=ftell(f); fseek(f,0,SEEK_SET);
                            out = realloc(out, ol + sz + 2);
                            fread(out + ol, 1, sz, f); ol += sz;
                            out[ol++] = '\n'; fclose(f); }
                        else { fprintf(stderr, "Warning: import not found: %s\n", path); }
                        free(path); continue;
                    }
                }
                out = realloc(out, ol + 2); out[ol++] = *s++;
            }
            out = realloc(out, ol + 1); out[ol] = 0;
            free(src); src = out;
        }

        NifArena arena;
        nif_arena_init(&arena);

        NifIntern intern;
        nif_intern_init(&intern, &arena);

        NifErrorList errors;
        nif_error_init(&errors);

        /* Lex */
        NifLexer lexer;
        nif_lexer_init(&lexer, &arena, &intern, &errors);
        nif_lexer_start(&lexer, src, input);

        /* Parse */
        NifParser parser;
        nif_parser_init(&parser, &lexer, &arena, &intern, &errors);
        NifModule *mod = nif_parser_parse(&parser);

        if (nif_has_error(&errors)) {
            nif_error_print(&errors, stderr);
            nif_error_free(&errors);
            nif_arena_destroy(&arena);
            free(src);
            return 1;
        }

        /* Codegen → C, ASM, IR, or ELF */
        NifCodegen cg;
        if (strcmp(target, "x64") == 0 || strcmp(target, "elf") == 0 || strcmp(target, "macho") == 0) {
            nif_codegen_x64_init(&cg, &arena, &intern, &errors);
        } else if (strcmp(target, "ir") == 0) {
            nif_codegen_ir_init(&cg, &arena, &intern, &errors);
        } else {
            nif_codegen_c_init(&cg, &arena, &intern, &errors);
        }

        FILE *outf = fopen(output, "w");
        if (!outf) {
            fprintf(stderr, "Error: cannot write '%s'\n", output);
            nif_error_free(&errors);
            nif_arena_destroy(&arena);
            free(src);
            return 1;
        }

        if (strcmp(target, "ir") == 0) {
            nif_codegen_ir_emit(&cg, mod, outf);
        } else if (strcmp(target, "x64") == 0 || strcmp(target, "elf") == 0 || strcmp(target, "macho") == 0) {
            nif_codegen_x64_emit(&cg, mod, outf);
        } else {
            nif_codegen_c_emit(&cg, mod, outf);
        }
        fclose(outf);

        printf("Compiled %s → %s\n", input, output);

        if (strcmp(cmd, "run") == 0) {
            char cmdline[1024];
            if (strcmp(target, "elf") == 0) {
                snprintf(cmdline, sizeof(cmdline),
                    "as %s -o %s.o && gcc -o %s.bin %s.o -no-pie -lm 2>&1",
                    output, output, output, output);
            } else if (strcmp(target, "x64") == 0 || strcmp(target, "ir") == 0) {
                snprintf(cmdline, sizeof(cmdline),
                    "as %s -o %s.o && gcc -o %s.bin %s.o -no-pie -lm 2>&1",
                    output, output, output, output);
            } else {
                snprintf(cmdline, sizeof(cmdline), "%s -o %s.bin %s -lm 2>&1", cc, output, output);
            }
            printf("Link..."); fflush(stdout);
            int ret = system(cmdline);
            if (ret == 0) {
                snprintf(cmdline, sizeof(cmdline), "%s.bin", output);
                ret = system(cmdline);
            }
            return ret;
        }

        nif_error_free(&errors);
        nif_arena_destroy(&arena);
        free(src);
        return 0;
    }

    print_usage();
    return 1;
}
