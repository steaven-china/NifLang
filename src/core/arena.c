#include "niflang/core.h"

void nif_arena_init(NifArena *a) {
    NifArenaBlock *b = malloc(sizeof(NifArenaBlock) + NIF_ARENA_BLOCK);
    b->next  = NULL;
    b->ptr   = b->data;
    b->limit = b->data + NIF_ARENA_BLOCK;
    a->head    = b;
    a->current = b;
}

void *nif_arena_alloc(NifArena *a, size_t sz) {
    sz = (sz + 7) & ~7UL; // 8-byte align
    NifArenaBlock *b = a->current;
    if (b->ptr + sz > b->limit) {
        size_t block_sz = sizeof(NifArenaBlock) + (sz > NIF_ARENA_BLOCK ? sz : NIF_ARENA_BLOCK);
        NifArenaBlock *nb = malloc(block_sz);
        nb->next  = NULL;
        nb->ptr   = nb->data;
        nb->limit = nb->data + (block_sz - sizeof(NifArenaBlock));
        b->next   = nb;
        a->current = nb;
        b = nb;
    }
    void *p = b->ptr;
    b->ptr += sz;
    return p;
}

void *nif_arena_alloc_aligned(NifArena *a, size_t sz, size_t align) {
    NifArenaBlock *b = a->current;
    uintptr_t addr = (uintptr_t)b->ptr;
    uintptr_t aligned = (addr + align - 1) & ~(align - 1);
    size_t padding = aligned - addr;
    if (b->ptr + padding + sz > b->limit) {
        size_t block_sz = sizeof(NifArenaBlock) + (sz + align > NIF_ARENA_BLOCK ? sz + align : NIF_ARENA_BLOCK);
        NifArenaBlock *nb = malloc(block_sz);
        nb->next  = NULL;
        nb->ptr   = nb->data;
        nb->limit = nb->data + (block_sz - sizeof(NifArenaBlock));
        b->next   = nb;
        a->current = nb;
        return nif_arena_alloc_aligned(a, sz, align);
    }
    b->ptr += padding;
    void *p = b->ptr;
    b->ptr += sz;
    return p;
}

char *nif_arena_strdup(NifArena *a, const char *s) {
    size_t len = strlen(s);
    char *d = nif_arena_alloc(a, len + 1);
    memcpy(d, s, len + 1);
    return d;
}

char *nif_arena_sprintf(NifArena *a, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    char *buf = nif_arena_alloc(a, n + 1);
    va_start(ap, fmt);
    vsnprintf(buf, n + 1, fmt, ap);
    va_end(ap);
    return buf;
}

void nif_arena_reset(NifArena *a) {
    for (NifArenaBlock *b = a->head; b; b = b->next)
        b->ptr = b->data;
    a->current = a->head;
}

void nif_arena_destroy(NifArena *a) {
    NifArenaBlock *b = a->head;
    while (b) {
        NifArenaBlock *next = b->next;
        free(b);
        b = next;
    }
    a->head = a->current = NULL;
}
