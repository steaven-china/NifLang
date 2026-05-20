#ifndef NIFLANG_H
#define NIFLANG_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

/* ================================================================
 * Arena Allocator — fast bump-pointer allocation for the compiler
 * ================================================================ */

#define ARENA_DEFAULT_SIZE (64 * 1024)

typedef struct ArenaBlock {
    struct ArenaBlock *next;
    size_t capacity;
    size_t used;
    char data[];
} ArenaBlock;

typedef struct {
    ArenaBlock *head;
} Arena;

Arena *arena_new(void);
void  *arena_alloc(Arena *a, size_t size);
void  *arena_alloc_aligned(Arena *a, size_t size, size_t align);
char  *arena_strdup(Arena *a, const char *str);
char  *arena_sprintf(Arena *a, const char *fmt, ...);
void   arena_reset(Arena *a);
void   arena_free(Arena *a);

/* ================================================================
 * String Interning
 * ================================================================ */

typedef struct InternEntry {
    const char *str;
    size_t len;
    uint32_t hash;
    struct InternEntry *next;
} InternEntry;

typedef struct {
    InternEntry **buckets;
    size_t capacity;
    size_t count;
    Arena *arena;
} InternTable;

InternTable *intern_new(Arena *arena);
const char  *intern_get(InternTable *t, const char *str, size_t len);
const char  *intern_cstr(InternTable *t, const char *str);

/* ================================================================
 * Source Location — for error reporting
 * ================================================================ */

typedef struct {
    const char *filename;
    int line;
    int col;
} SourceLoc;

#define LOC(f, l, c) ((SourceLoc){.filename = (f), .line = (l), .col = (c)})
#define LOC_NOW ((SourceLoc){.filename = NULL, .line = __LINE__, .col = 0})

/* ================================================================
 * Error Reporting
 * ================================================================ */

void nif_error(SourceLoc loc, const char *fmt, ...);
void nif_warn(SourceLoc loc, const char *fmt, ...);

/* ================================================================
 * Dynamic Array (stretchy buffer)
 * ================================================================ */

#define da_init(arr, arena) do { \
    (arr) = arena_alloc((arena), sizeof(*(arr))); \
    (arr)->items = NULL; \
    (arr)->count = 0; \
    (arr)->capacity = 0; \
    (arr)->arena = (arena); \
} while(0)

#define da_push(arr, arena, item) do { \
    if ((arr)->count >= (arr)->capacity) { \
        (arr)->capacity = (arr)->capacity == 0 ? 8 : (arr)->capacity * 2; \
        (arr)->items = (typeof((arr)->items))arena_alloc((arena), (arr)->capacity * sizeof(*(arr)->items)); \
        /* Note: old items are lost! Use da for single-pass builds only */ \
    } \
    (arr)->items[(arr)->count++] = (item); \
} while(0)

#define da_len(arr) ((arr)->count)
#define da_get(arr, i) ((arr)->items[(i)])

/* Stretchy buffer with realloc — preserves old elements (requires alloc/free, not arena) */
#define sb_push(sb, item) do { \
    if ((sb)->count >= (sb)->capacity) { \
        (sb)->capacity = (sb)->capacity == 0 ? 16 : (sb)->capacity * 2; \
        (sb)->items = realloc((sb)->items, (sb)->capacity * sizeof(*(sb)->items)); \
    } \
    (sb)->items[(sb)->count++] = (item); \
} while(0)

#define sb_free(sb) do { free((sb)->items); (sb)->items = NULL; (sb)->count = (sb)->capacity = 0; } while(0)

#endif /* NIFLANG_H */
