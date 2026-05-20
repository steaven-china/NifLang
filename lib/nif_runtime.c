/* nif_runtime — minimal runtime for self-hosting */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Allocator */
void *nif_alloc(int64_t size) { return malloc(size); }
void nif_free(void *p) { free(p); }

/* Strings */
int64_t nif_str_len(const char *s) { return strlen(s); }
int64_t nif_str_at(const char *s, int64_t i) { return (unsigned char)s[i]; }
int64_t nif_str_cmp(const char *a, const char *b) { return strcmp(a, b); }

/* I/O */
void nif_putchar(int64_t c) { putchar((char)c); }
char *nif_read_file(const char *path) {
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
void nif_print_int(int64_t n) { printf("%ld", n); }
void nif_print_str(const char *s) { printf("%s", s); }
