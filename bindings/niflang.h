/*
 * niflang.h — Single-header C API for libniflang
 * ===============================================
 * "Lang is Lib" — embed the Niflang compiler in any C/C++ project.
 *
 * Usage:
 *   #define NIFLANG_IMPL
 *   #include "niflang.h"
 *
 * API:
 *   nif_init(...)        — Initialize compiler instance
 *   nif_compile(...)     — Compile source string → C code
 *   nif_ast_json(...)    — Parse and emit AST as JSON
 *   nif_tokens(...)      — Tokenize and emit tokens
 *   nif_add_plugin(...)  — Register a compiler plugin
 *   nif_set_runtime(...) — Choose runtime mode
 *   nif_destroy(...)     — Clean up
 */

#ifndef NIFLANG_H_
#define NIFLANG_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>

/* ================================================================
 * Compiler instance (opaque)
 * ================================================================ */
typedef struct NifCompiler NifCompiler;

/* ================================================================
 * Runtime mode
 * ================================================================ */
typedef enum {
    NIF_RUNTIME_NONE    = 0,  // No runtime, just raw code
    NIF_RUNTIME_BARE    = 1,  // _start + calling convention (~200 bytes)
    NIF_RUNTIME_MINIMAL = 2,  // + allocator + panic (~2KB)
    NIF_RUNTIME_IO      = 3,  // + print/read (~8KB)
} NifRuntime;

/* ================================================================
 * Compiler flags
 * ================================================================ */
typedef enum {
    NIF_FLAG_NONE       = 0,
    NIF_FLAG_OPT_SPEED  = 1 << 0,  // Optimize for speed
    NIF_FLAG_OPT_SIZE   = 1 << 1,  // Optimize for size
    NIF_FLAG_DEBUG      = 1 << 2,  // Include debug info
    NIF_FLAG_NO_STDLIB  = 1 << 3,  // Don't link stdlib
} NifFlags;

/* ================================================================
 * Compiler configuration
 * ================================================================ */
typedef struct {
    NifRuntime  runtime;      // Runtime mode
    NifFlags    flags;        // Compilation flags
    const char *target;       // "c", "llvm", "wasm", NULL=default(C)
    const char *allocator;    // NULL=default, or path to .nif file
    const char *panic_handler;// NULL=default
} NifConfig;

/* ================================================================
 * Compile result
 * ================================================================ */
typedef struct {
    char   *output;       // Generated code (malloc'd, caller frees)
    size_t  output_len;
    char   *errors_json;  // Structured errors as JSON (NULL if none)
    bool     success;
} NifResult;

/* ================================================================
 * Plugin interface (Pluggable)
 * ================================================================ */
typedef enum {
    NIF_PLUGIN_LEXER,
    NIF_PLUGIN_PARSER,
    NIF_PLUGIN_CODEGEN,
    NIF_PLUGIN_OPT_PASS,
    NIF_PLUGIN_VALIDATOR,
} NifPluginKind;

typedef struct NifPlugin NifPlugin;
struct NifPlugin {
    NifPluginKind  kind;
    const char    *name;
    void          *handle;      // Implementation-specific
    void         (*init)(NifCompiler *c, NifPlugin *p);
    void         (*destroy)(NifPlugin *p);
    NifPlugin     *next;
};

/* ================================================================
 * API Functions
 * ================================================================ */

/* Create a new compiler instance with default config */
NifCompiler *nif_new(void);
NifCompiler *nif_new_with_config(NifConfig *cfg);

/* Compile source code in memory */
NifResult    nif_compile(NifCompiler *c, const char *source, const char *filename);

/* Compile a file */
NifResult    nif_compile_file(NifCompiler *c, const char *path);

/* Parse only — return AST as JSON (Human-readable) */
char        *nif_ast_json(NifCompiler *c, const char *source, const char *filename);

/* Tokenize only */
char        *nif_tokens_json(NifCompiler *c, const char *source, const char *filename);

/* Register a plugin */
bool         nif_add_plugin(NifCompiler *c, NifPlugin *plugin);

/* Set runtime mode */
void         nif_set_runtime(NifCompiler *c, NifRuntime mode);

/* Free a result */
void         nif_result_free(NifResult *r);

/* Destroy compiler instance */
void         nif_destroy(NifCompiler *c);

/* Get version */
const char  *nif_version(void);

#ifdef __cplusplus
}
#endif

#endif /* NIFLANG_H_ */

/* ================================================================
 * Implementation (when NIFLANG_IMPL is defined)
 * ================================================================ */
#ifdef NIFLANG_IMPL

/* Internal headers used by the implementation */
#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"
#include "niflang/parser.h"
#include "niflang/codegen.h"
#include <stdlib.h>

struct NifCompiler {
    NifConfig    config;
    NifArena     arena;
    NifIntern    intern;
    NifErrorList errors;
    NifLexer     lexer;
    NifParser    parser;
    NifCodegen   codegen;
    NifPlugin   *plugins;
};

const char *nif_version(void) {
    return "0.1.0-dev";
}

NifCompiler *nif_new(void) {
    NifConfig cfg = {0};
    return nif_new_with_config(&cfg);
}

NifCompiler *nif_new_with_config(NifConfig *cfg) {
    NifCompiler *c = calloc(1, sizeof(NifCompiler));
    if (!c) return NULL;

    c->config = cfg ? *cfg : (NifConfig){0};
    if (c->config.runtime == NIF_RUNTIME_NONE)
        c->config.runtime = NIF_RUNTIME_MINIMAL;

    nif_arena_init(&c->arena);
    nif_intern_init(&c->intern, &c->arena);
    nif_error_init(&c->errors);

    nif_lexer_init(&c->lexer, &c->arena, &c->intern, &c->errors);
    nif_parser_init(&c->parser, &c->lexer, &c->arena, &c->intern, &c->errors);
    nif_codegen_c_init(&c->codegen, &c->arena, &c->intern, &c->errors);

    c->plugins = NULL;
    return c;
}

static NifModule *parse_source(NifCompiler *c, const char *source, const char *filename) {
    nif_lexer_start(&c->lexer, source, filename);
    c->parser.cur = nif_lexer_next(&c->lexer);
    return nif_parser_parse(&c->parser);
}

NifResult nif_compile(NifCompiler *c, const char *source, const char *filename) {
    NifResult r = {0};

    NifModule *mod = parse_source(c, source, filename);

    if (nif_has_error(&c->errors)) {
        /* Collect errors as JSON */
        size_t sz;
        FILE *f = open_memstream(&r.errors_json, &sz);
        nif_error_json(&c->errors, f);
        fclose(f);
        r.success = false;
        return r;
    }

    /* Emit to C code */
    size_t sz;
    FILE *f = open_memstream(&r.output, &sz);
    nif_codegen_c_emit(&c->codegen, mod, f);
    fclose(f);
    r.output_len = sz;
    r.success = true;
    return r;
}

NifResult nif_compile_file(NifCompiler *c, const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        NifResult r = {0};
        r.success = false;
        r.errors_json = strdup("{\"errors\":[{\"msg\":\"Cannot open file\"}],\"ok\":false}");
        return r;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *src = malloc(sz + 1);
    fread(src, 1, sz, f);
    src[sz] = '\0';
    fclose(f);

    NifResult r = nif_compile(c, src, path);
    free(src);
    return r;
}

char *nif_ast_json(NifCompiler *c, const char *source, const char *filename) {
    NifModule *mod = parse_source(c, source, filename);

    size_t sz;
    char *buf;
    FILE *f = open_memstream(&buf, &sz);
    nif_ast_to_json(mod, f);
    fclose(f);
    return buf;
}

char *nif_tokens_json(NifCompiler *c, const char *source, const char *filename) {
    nif_lexer_start(&c->lexer, source, filename);

    size_t sz;
    char *buf;
    FILE *f = open_memstream(&buf, &sz);
    fputs("[", f);
    int first = 1;
    for (;;) {
        NifToken tok = nif_lexer_next(&c->lexer);
        if (tok.kind == TOK_EOF) break;
        if (!first) fputs(",", f);
        first = 0;
        fprintf(f, "{\"kind\":\"%s\",\"text\":\"%.*s\",\"line\":%d,\"col\":%d}",
            nif_tok_spelling(tok.kind),
            tok.len, tok.start,
            tok.loc.line, tok.loc.col);
    }
    fputs("]", f);
    fclose(f);
    return buf;
}

bool nif_add_plugin(NifCompiler *c, NifPlugin *plugin) {
    if (!plugin || !plugin->init) return false;
    plugin->init(c, plugin);
    plugin->next = c->plugins;
    c->plugins = plugin;
    return true;
}

void nif_set_runtime(NifCompiler *c, NifRuntime mode) {
    c->config.runtime = mode;
}

void nif_result_free(NifResult *r) {
    free(r->output);
    free(r->errors_json);
    r->output = NULL;
    r->errors_json = NULL;
}

void nif_destroy(NifCompiler *c) {
    if (!c) return;
    /* Destroy plugins */
    for (NifPlugin *p = c->plugins; p; ) {
        NifPlugin *next = p->next;
        if (p->destroy) p->destroy(p);
        p = next;
    }
    nif_error_free(&c->errors);
    nif_arena_destroy(&c->arena);
    free(c);
}

#endif /* NIFLANG_IMPL */
