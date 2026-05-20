#include "niflang/core.h"

#define INTERN_CAP 256
#define FNV_OFFSET  2166136261u
#define FNV_PRIME   16777619u

static uint32_t fnv1a(const char *s, size_t len) {
    uint32_t h = FNV_OFFSET;
    for (size_t i = 0; i < len; i++) {
        h ^= (uint8_t)s[i];
        h *= FNV_PRIME;
    }
    return h;
}

void nif_intern_init(NifIntern *it, NifArena *arena) {
    it->cap     = INTERN_CAP;
    it->count   = 0;
    it->arena   = arena;
    it->buckets = nif_arena_alloc(arena, INTERN_CAP * sizeof(NifInternEntry *));
    memset(it->buckets, 0, INTERN_CAP * sizeof(NifInternEntry *));
}

const char *nif_intern(NifIntern *it, const char *s, size_t len) {
    uint32_t hash = fnv1a(s, len);
    size_t idx = hash % it->cap;

    for (NifInternEntry *e = it->buckets[idx]; e; e = e->next) {
        if (e->hash == hash && e->len == len && memcmp(e->str, s, len) == 0)
            return e->str;
    }

    char *copy = nif_arena_alloc(it->arena, len + 1);
    memcpy(copy, s, len);
    copy[len] = '\0';

    NifInternEntry *e = nif_arena_alloc(it->arena, sizeof(NifInternEntry));
    e->str  = copy;
    e->len  = len;
    e->hash = hash;
    e->next = it->buckets[idx];
    it->buckets[idx] = e;
    it->count++;
    return copy;
}

const char *nif_intern_cstr(NifIntern *it, const char *s) {
    return nif_intern(it, s, strlen(s));
}
