#include "niflang/core.h"

void nif_error_init(NifErrorList *el) {
    el->items = NULL;
    el->count = 0;
    el->cap   = 0;
}

void nif_error_push(NifErrorList *el, NifErrKind kind, NifLoc loc,
                    const char *code, const char *msg, const char *hint, int severity) {
    if (el->count >= el->cap) {
        el->cap = el->cap == 0 ? 8 : el->cap * 2;
        el->items = realloc(el->items, el->cap * sizeof(NifError));
    }
    el->items[el->count++] = (NifError){
        .kind     = kind,
        .loc      = loc,
        .code     = code,
        .msg      = msg,
        .hint     = hint,
        .severity = severity,
    };
}

bool nif_has_error(NifErrorList *el) {
    for (int i = 0; i < el->count; i++)
        if (el->items[i].severity >= 1) return true;
    return false;
}

void nif_error_print(NifErrorList *el, FILE *fp) {
    static const char *kinds[] = {"", "lexer", "parse", "sema", "codegen"};
    for (int i = 0; i < el->count; i++) {
        NifError *e = &el->items[i];
        fprintf(fp, "%s", e->severity >= 1 ? "error" : "warning");
        if (e->code) fprintf(fp, "[%s]", e->code);
        fprintf(fp, "[%s]", kinds[e->kind]);
        if (e->loc.file) fprintf(fp, " %s:%d:%d", e->loc.file, e->loc.line, e->loc.col);
        else if (e->loc.line) fprintf(fp, " at line %d", e->loc.line);
        fprintf(fp, ": %s", e->msg);
        if (e->hint) fprintf(fp, " (hint: %s)", e->hint);
        fprintf(fp, "\n");
    }
}

void nif_error_json(NifErrorList *el, FILE *fp) {
    fputs("{\"errors\":[", fp);
    for (int i = 0; i < el->count; i++) {
        NifError *e = &el->items[i];
        if (i > 0) fputc(',', fp);
        fprintf(fp, "{");
        fprintf(fp, "\"severity\":%d,", e->severity);
        fprintf(fp, "\"code\":\"%s\",", e->code ? e->code : "");
        fprintf(fp, "\"msg\":\"%s\",", e->msg);
        fprintf(fp, "\"hint\":\"%s\",", e->hint ? e->hint : "");
        fprintf(fp, "\"line\":%d,", e->loc.line);
        fprintf(fp, "\"col\":%d,", e->loc.col);
        fprintf(fp, "\"file\":\"%s\"", e->loc.file ? e->loc.file : "");
        fputs("}", fp);
    }
    fputs("],\"ok\":", fp);
    fputs(nif_has_error(el) ? "false}" : "true}", fp);
}

void nif_error_free(NifErrorList *el) {
    free(el->items);
    el->items = NULL;
    el->count = el->cap = 0;
}
