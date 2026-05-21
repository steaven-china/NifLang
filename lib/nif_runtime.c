#include <unistd.h>
#include <sys/stat.h>
#include <dirent.h>
#include <time.h>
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

/* ── Process ────────────────────────────────────── */
char *nif_process_exec(const char *cmd) {
    char buf[4096]; char *result = NULL; size_t rl = 0;
    FILE *f = popen(cmd, "r");
    if (!f) { char *e = malloc(1); e[0] = 0; return e; }
    while (fgets(buf, sizeof(buf), f)) {
        size_t l = strlen(buf);
        result = realloc(result, rl + l + 1);
        memcpy(result + rl, buf, l); rl += l;
    }
    pclose(f);
    if (result) result[rl] = 0; else { result = malloc(1); result[0] = 0; }
    return result;
}
int64_t nif_process_exit_code(const char *cmd) {
    return (int64_t)system(cmd);
}

/* ── Sleep ──────────────────────────────────────── */
void nif_sleep_ms(int64_t ms) {
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000 };
    nanosleep(&ts, NULL);
}

int64_t nif_rand(void) { return (int64_t)rand(); }
void nif_srand(int64_t seed) { srand((unsigned)seed); }

/* ── String ──────────────────────────────────────── */
char *nif_strcat(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    char *r = malloc(la + lb + 1);
    memcpy(r, a, la); memcpy(r + la, b, lb + 1);
    return r;
}
int64_t nif_str_find(const char *s, const char *sub) {
    const char *p = strstr(s, sub);
    return p ? (int64_t)(p - s) : -1;
}
char *nif_substr(const char *s, int64_t start, int64_t len) {
    size_t sl = strlen(s);
    if (start < 0 || start >= (int64_t)sl) { char *e=malloc(1); e[0]=0; return e; }
    if (len < 0 || start + len > (int64_t)sl) len = sl - start;
    char *r = malloc(len + 1);
    memcpy(r, s + start, len); r[len] = 0;
    return r;
}

/* ── Path ────────────────────────────────────────── */
int64_t nif_path_is_dir(const char *p) {
    struct stat st;
    return (stat(p, &st) == 0 && S_ISDIR(st.st_mode)) ? 1 : 0;
}
int64_t nif_path_exists(const char *p) {
    struct stat st;
    return stat(p, &st) == 0 ? 1 : 0;
}
int64_t nif_file_size(const char *p) {
    struct stat st;
    return stat(p, &st) == 0 ? (int64_t)st.st_size : -1;
}

/* ── Directory ────────────────────────────────────── */
#include <dirent.h>
char *nif_dir_list(const char *p) {
    DIR *d = opendir(p);
    if (!d) { char *e=malloc(1); e[0]=0; return e; }
    size_t rl = 0; char *r = NULL;
    struct dirent *de;
    while ((de = readdir(d))) {
        if (!strcmp(de->d_name,".")||!strcmp(de->d_name,"..")) continue;
        size_t nl = strlen(de->d_name);
        r = realloc(r, rl + nl + 2);
        memcpy(r + rl, de->d_name, nl); rl += nl;
        r[rl++] = '\n';
    }
    closedir(d);
    if (r) r[rl] = 0; else { r = malloc(1); r[0] = 0; }
    return r;
}

/* ── Env ──────────────────────────────────────────── */
char *nif_getenv(const char *k) {
    char *v = getenv(k);
    if (!v) { char *e=malloc(1); e[0]=0; return e; }
    size_t l = strlen(v); char *r = malloc(l+1);
    memcpy(r, v, l+1); return r;
}
char *nif_getcwd(void) {
    char buf[4096];
    if (!getcwd(buf, sizeof(buf))) { char *e=malloc(1); e[0]=0; return e; }
    size_t l = strlen(buf); char *r = malloc(l+1);
    memcpy(r, buf, l+1); return r;
}

/* ── Number parsing ───────────────────────────────── */
int64_t nif_atoi(const char *s) { return (int64_t)atol(s); }
double  nif_atof(const char *s) { return atof(s); }

/* ── Time ─────────────────────────────────────────── */
int64_t nif_time_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    return ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}
