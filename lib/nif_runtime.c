/* nif_runtime v2 — for self-hosting lexer */
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Allocator */
void *nif_alloc(int64_t size) { return malloc(size); }
void nif_free(void *p) { free(p); }

/* Memory */
void nif_memcpy(void *d, const void *s, int64_t n) { memcpy(d, s, n); }

/* Strings */
int64_t nif_str_len(const char *s) { return strlen(s); }
int64_t nif_str_at(const char *s, int64_t i) { return (unsigned char)s[i]; }
int64_t nif_str_cmp(const char *a, const char *b) { return strcmp(a, b); }
int64_t nif_str_ncmp(const char *a, const char *b, int64_t n) { return strncmp(a, b, n); }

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
void nif_print_substr(const char *s, int64_t start, int64_t len) {
    for (int64_t i = 0; i < len; i++) putchar(s[start + i]);
}
void nif_print_str(const char *s) { printf("%s", s); }
void nif_print_int(int64_t n) { printf("%ld", n); }
void nif_print_float(double x) { printf("%f", x); }

/* fs */
char *nif_fs_read(const char *path) { return nif_read_file(path); }
int64_t nif_fs_write(const char *path, const char *data) {
    FILE *f = fopen(path, "w");
    if (!f) return -1;
    size_t len = strlen(data);
    size_t written = fwrite(data, 1, len, f);
    fclose(f);
    return (int64_t)written;
}
int64_t nif_fs_exists(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f) { fclose(f); return 1; }
    return 0;
}

/* os */
void nif_exit(int64_t code) { exit((int)code); }
