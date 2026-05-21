#ifndef NIF_CORE_H
#define NIF_CORE_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* ================================================================
 * Arena — fast bump-pointer allocation
 * ================================================================ */

#define NIF_ARENA_BLOCK  (64 * 1024)

typedef struct NifArenaBlock {
    struct NifArenaBlock *next;
    char *limit;
    char *ptr;
    char data[];
} NifArenaBlock;

typedef struct {
    NifArenaBlock *head;
    NifArenaBlock *current;
} NifArena;

void   nif_arena_init(NifArena *a);
void  *nif_arena_alloc(NifArena *a, size_t sz);
void  *nif_arena_alloc_aligned(NifArena *a, size_t sz, size_t align);
char  *nif_arena_strdup(NifArena *a, const char *s);
char  *nif_arena_sprintf(NifArena *a, const char *fmt, ...);
void   nif_arena_reset(NifArena *a);
void   nif_arena_destroy(NifArena *a);

/* ================================================================
 * Intern — string interning
 * ================================================================ */

typedef struct NifInternEntry {
    const char *str;
    size_t      len;
    uint32_t    hash;
    struct NifInternEntry *next;
} NifInternEntry;

typedef struct {
    NifInternEntry **buckets;
    size_t           cap;
    size_t           count;
    NifArena        *arena;
} NifIntern;

void        nif_intern_init(NifIntern *it, NifArena *arena);
const char *nif_intern(NifIntern *it, const char *s, size_t len);
const char *nif_intern_cstr(NifIntern *it, const char *s);

/* ================================================================
 * Source Location
 * ================================================================ */

typedef struct {
    const char *file;
    int         line;
    int         col;
} NifLoc;

#define NIF_LOC_HERE  ((NifLoc){NULL, __LINE__, 0})

/* ================================================================
 * Structured Error (Agent Friendly)
 * ================================================================ */

typedef enum {
    NIF_ERR_NONE,
    NIF_ERR_LEXER,
    NIF_ERR_PARSE,
    NIF_ERR_SEMA,
    NIF_ERR_CODEGEN,
} NifErrKind;

typedef struct {
    NifErrKind  kind;
    NifLoc      loc;
    const char *code;       // error code, e.g. "E001"
    const char *msg;        // human message
    const char *hint;       // fix suggestion (for agents)
    int         severity;   // 0=warn, 1=err, 2=fatal
} NifError;

typedef struct {
    NifError *items;
    int       count;
    int       cap;
} NifErrorList;

void nif_error_init(NifErrorList *el);
void nif_error_push(NifErrorList *el, NifErrKind kind, NifLoc loc,
                    const char *code, const char *msg, const char *hint, int severity);
bool nif_has_error(NifErrorList *el);
void nif_error_print(NifErrorList *el, FILE *fp);
void nif_error_json(NifErrorList *el, FILE *fp);  // Agent Friendly output
void nif_error_free(NifErrorList *el);

/* ================================================================
 * Dynamic arrays (arena-backed, non-preserving grow)
 * ================================================================ */

#define NIF_DA_INIT(da, a) do { \
    (da)->items = NULL; \
    (da)->count = 0; \
    (da)->cap   = 0; \
    (da)->arena = (a); \
} while(0)

#define NIF_DA_PUSH(da, item) do { \
    if ((da)->count >= (da)->cap) { \
        (da)->cap = (da)->cap == 0 ? 8 : (da)->cap * 2; \
        (da)->items = nif_arena_alloc((da)->arena, (da)->cap * sizeof(*(da)->items)); \
    } \
    (da)->items[(da)->count++] = (item); \
} while(0)

/* Stretchy buffer (malloc/realloc, preserves old elements) */
#define NIF_SB_PUSH(sb, item) do { \
    if ((sb)->count >= (sb)->cap) { \
        (sb)->cap = (sb)->cap == 0 ? 16 : (sb)->cap * 2; \
        (sb)->items = realloc((sb)->items, (sb)->cap * sizeof(*(sb)->items)); \
    } \
    (sb)->items[(sb)->count++] = (item); \
} while(0)

#define NIF_SB_FREE(sb) do { \
    free((sb)->items); \
    (sb)->items = NULL; \
    (sb)->count = (sb)->cap = 0; \
} while(0)

#endif /* NIF_CORE_H */
