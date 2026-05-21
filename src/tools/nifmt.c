/* nifmt — Niflang formatter, token-based */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char *src; static int pos, len;
static int peek(void) { return pos < len ? src[pos] : -1; }
static int next(void) { return pos < len ? src[pos++] : -1; }

static void format(FILE *out, int indent) {
    int need_nl = 0;
    while (pos < len) {
        int c = peek();
        if (c == '/' && pos+1 < len && src[pos+1] == '/') { while (pos<len && src[pos]!='\n') pos++; continue; }
        if (c == '\n' || c == '\r') { next(); need_nl = 1; continue; }
        if (c == ' ' || c == '\t') { next(); if (!need_nl) fputc(' ', out); continue; }
        if (need_nl) {
            if (c == '}') indent--;
            fputc('\n', out);
            for (int i = 0; i < indent; i++) fputs("    ", out);
            need_nl = 0;
        }
        if (c == '{') { fputs(" {\n", out); indent++; next(); continue; }
        if (c == '}') { indent--; fputc('\n', out); for(int i=0;i<indent;i++) fputs("    ",out); fputc('}', out); next(); need_nl=0; continue; }
        fputc(c, out); next();
    }
    fputc('\n', out);
}

int main(int argc, char **argv) {
    if (argc < 2) { fprintf(stderr, "nifmt <file>\n"); return 1; }
    FILE *f = fopen(argv[1], "r");
    if (!f) { perror(argv[1]); return 1; }
    fseek(f, 0, SEEK_END); len = ftell(f); fseek(f, 0, SEEK_SET);
    src = malloc(len + 1); fread(src, 1, len, f); src[len] = 0; fclose(f);
    pos = 0; format(stdout, 0); free(src);
    return 0;
}
