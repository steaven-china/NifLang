#include <string.h>
#include <stdlib.h>
static char* _strdup(const char *s) { size_t l=strlen(s)+1; char *c=malloc(l); memcpy(c,s,l); return c; }
/* niflang-lsp — minimal Language Server
 * JSON-RPC over stdin/stdout. Reports parse errors as diagnostics.
 * Usage: niflang-lsp
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ── JSON helpers (minimal, no library) ──────────────── */
static char buf[65536];
static int buf_len;

static void json_start(void) { buf_len = 0; }
static void json_end(FILE *out) {
    fprintf(out, "Content-Length: %d\r\n\r\n", buf_len);
    fwrite(buf, 1, buf_len, out);
    fflush(out);
}
static void j_str(const char *s) {
    buf_len += snprintf(buf + buf_len, sizeof(buf) - buf_len, "\"%s\"", s);
}
static void j_int(int n) {
    buf_len += snprintf(buf + buf_len, sizeof(buf) - buf_len, "%d", n);
}
static void j_raw(const char *s) {
    buf_len += snprintf(buf + buf_len, sizeof(buf) - buf_len, "%s", s);
}
static void j_obj(const char *pairs) {
    buf_len += snprintf(buf + buf_len, sizeof(buf) - buf_len, "{%s}", pairs);
}
static void j_arr(const char *items) {
    buf_len += snprintf(buf + buf_len, sizeof(buf) - buf_len, "[%s]", items);
}

/* ── Niflang parser (lightweight, for LSP) ──────────── */
#include "niflang/core.h"
#include "niflang/ast.h"
#include "niflang/lexer.h"
#include "niflang/parser.h"

typedef struct {
    int line, col, end_line, end_col;
    char *msg;
} Diag;

static Diag *diags; static int ndiag;

static void diag_add(int line, int col, const char *msg) {
    diags = realloc(diags, (ndiag + 1) * sizeof(Diag));
    diags[ndiag].line = line;
    diags[ndiag].col = col;
    diags[ndiag].end_line = line;
    diags[ndiag].end_col = col + 1;
    diags[ndiag].msg = _strdup(msg);
    ndiag++;
}

static void parse_and_diag(const char *src, const char *uri) {
    /* Free old diags */
    for (int i = 0; i < ndiag; i++) free(diags[i].msg);
    free(diags); diags = NULL; ndiag = 0;

    NifArena arena; nif_arena_init(&arena);
    NifIntern intern; nif_intern_init(&intern, &arena);
    NifErrorList errors; nif_error_init(&errors);

    NifLexer lexer;
    nif_lexer_init(&lexer, &arena, &intern, &errors);
    nif_lexer_start(&lexer, src, uri);

    NifParser parser;
    nif_parser_init(&parser, &lexer, &arena, &intern, &errors);
    nif_parser_parse(&parser);

    /* Convert NifError to Diag */
    for (int i = 0; i < errors.count; i++) {
        NifError *e = &errors.items[i];
        diag_add(e->loc.line, e->loc.col, e->msg);
    }

    nif_error_free(&errors);
    nif_arena_destroy(&arena);
}

/* ── LSP message handling ───────────────────────────── */
static char *read_msg(void) {
    static char header[256];
    int content_length = 0;

    while (fgets(header, sizeof(header), stdin)) {
        if (strncmp(header, "Content-Length:", 15) == 0)
            content_length = atoi(header + 15);
        if (header[0] == '\r' || header[0] == '\n') break;
    }

    if (content_length <= 0 || content_length > 65536) return NULL;
    char *body = malloc(content_length + 1);
    fread(body, 1, content_length, stdin);
    body[content_length] = '\0';
    return body;
}

/* Extract string value for a JSON key. Very naive. */
static char *json_get_str(const char *json, const char *key) {
    char search[128];
    snprintf(search, sizeof(search), "\"%s\":\"", key);
    char *p = strstr(json, search);
    if (!p) return NULL;
    p += strlen(search);
    char *end = strchr(p, '"');
    if (!end) return NULL;
    size_t len = end - p;
    char *val = malloc(len + 1);
    memcpy(val, p, len); val[len] = '\0';
    return val;
}

static int json_get_int(const char *json, const char *key) {
    char search[128];
    snprintf(search, sizeof(search), "\"%s\":", key);
    char *p = strstr(json, search);
    if (!p) return 0;
    p += strlen(search);
    return atoi(p);
}

static char *json_get_str_field(const char *json, const char *key, const char *field) {
    /* For nested objects: find key, then find field inside */
    char search[128];
    snprintf(search, sizeof(search), "\"%s\":{", key);
    char *p = strstr(json, search);
    if (!p) return NULL;
    return json_get_str(p, field);
}

static void send_diagnostics(const char *uri) {
    json_start();

    /* Build diagnostics array */
    char diag_buf[65536] = "";
    for (int i = 0; i < ndiag; i++) {
        char item[512];
        Diag *d = &diags[i];
        snprintf(item, sizeof(item),
            "%s{\"range\":{\"start\":{\"line\":%d,\"character\":%d},"
            "\"end\":{\"line\":%d,\"character\":%d}},"
            "\"severity\":1,\"source\":\"niflang\",\"message\":",
            i > 0 ? "," : "", 
            d->line - 1, d->col - 1,
            d->end_line - 1, d->end_col - 1);
        strcat(diag_buf, item);
        /* Append message string (escaped) */
        strcat(diag_buf, "\"");
        for (char *s = d->msg; *s; s++) {
            if (*s == '"') strcat(diag_buf, "\\\"");
            else if (*s == '\\') strcat(diag_buf, "\\\\");
            else if (*s == '\n') strcat(diag_buf, "\\n");
            else { char tmp[2] = {*s, 0}; strcat(diag_buf, tmp); }
        }
        strcat(diag_buf, "\"}");
    }

    j_raw("{\"jsonrpc\":\"2.0\",\"method\":\"textDocument/publishDiagnostics\",\"params\":{");
    j_raw("\"uri\":"); j_str(uri); j_raw(",");
    j_raw("\"diagnostics\":"); j_arr(diag_buf);
    j_raw("}}");

    json_end(stdout);
}

int main(void) {
    setbuf(stdout, NULL);
    setbuf(stderr, NULL);

    char *root_uri = NULL;
    char *src = NULL;
    char *uri = NULL;

    for (;;) {
        char *msg = read_msg();
        if (!msg) break;

        char *method = json_get_str(msg, "method");
        int id = json_get_int(msg, "id");

        if (method && strcmp(method, "initialize") == 0) {
            root_uri = json_get_str_field(msg, "params", "rootUri");
            if (!root_uri) root_uri = json_get_str_field(msg, "params", "rootPath");

            json_start();
            j_raw("{\"jsonrpc\":\"2.0\",\"id\":"); j_int(id);
            j_raw(",\"result\":{\"capabilities\":{\"textDocumentSync\":{\"openClose\":true,\"change\":1}}}}");
            json_end(stdout);
        }
        else if (method && strcmp(method, "textDocument/didOpen") == 0) {
            char *new_uri = json_get_str_field(msg, "params", "uri");
            char *text = json_get_str_field(msg, "params", "text");
            /* Strip file:// prefix */
            if (new_uri && strncmp(new_uri, "file://", 7) == 0)
                memmove(new_uri, new_uri + 7, strlen(new_uri) - 6);

            free(src); free(uri);
            src = text; uri = new_uri;
            parse_and_diag(src, uri);
            send_diagnostics(uri);
        }
        else if (method && strcmp(method, "textDocument/didChange") == 0) {
            char *text = json_get_str_field(msg, "params", "contentChanges");
            /* contentChanges is an array, get first element's text */
            if (text && uri) {
                /* Hack: just find "text":"..." in the array */
                char *t = strstr(msg, "\"text\":\"");
                if (t) {
                    t += 8; /* skip "text":" */
                    char *end = strchr(t, '"');
                    if (end) {
                        size_t len = end - t;
                        free(src);
                        src = malloc(len + 1);
                        memcpy(src, t, len); src[len] = '\0';
                    }
                }
                parse_and_diag(src, uri);
                send_diagnostics(uri);
            }
        }
        else if (method && strcmp(method, "shutdown") == 0) {
            json_start();
            j_raw("{\"jsonrpc\":\"2.0\",\"id\":"); j_int(id);
            j_raw(",\"result\":null}");
            json_end(stdout);
        }
        else if (method && strcmp(method, "exit") == 0) {
            break;
        }

        free(method);
        free(msg);
    }

    free(src); free(uri); free(root_uri);
    for (int i = 0; i < ndiag; i++) free(diags[i].msg);
    free(diags);
    return 0;
}
