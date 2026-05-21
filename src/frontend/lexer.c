#include "niflang/core.h"
#include "niflang/tok.h"
#include "niflang/lexer.h"
#include <ctype.h>
#include <inttypes.h>

/* Keyword table */
typedef struct { const char *name; NifTokKind kind; } Keyword;

static Keyword keywords[] = {
    {"as",       TOK_AS},
    {"asm",      TOK_ASM},
    {"break",    TOK_BREAK},
    {"class",    TOK_CLASS},
    {"comptime", TOK_COMPTIME},
    {"continue", TOK_CONTINUE},
    {"else",     TOK_ELSE},
    {"enum",     TOK_ENUM},
    {"extend",   TOK_EXTEND},
    {"extern",   TOK_EXTERN},
    {"false",    TOK_FALSE},
    {"fn",       TOK_FN},
    {"for",      TOK_FOR},
    {"if",       TOK_IF},
    {"impl",     TOK_IMPL},
    {"import",   TOK_IMPORT},
    {"let",      TOK_LET},
    {"loop",     TOK_LOOP},
    {"macro",    TOK_MACRO},
    {"module",   TOK_MODULE},
    {"mut",      TOK_MUT},
    {"null",     TOK_NULL},
    {"origin",   TOK_ORIGIN},
    {"protocol", TOK_PROTOCOL},
    {"pub",      TOK_PUB},
    {"return",   TOK_RETURN},
    {"self",     TOK_SELF},
    {"string",   TOK_IDENT},   /* 'string' is a type keyword, handled in parser */
    {"spawn",    TOK_SPAWN},
    {"sync",     TOK_SYNC},
    {"struct",   TOK_STRUCT},
    {"super",    TOK_SUPER},
    {"true",     TOK_TRUE},
    {"while",    TOK_WHILE},
    {NULL, 0}
};

/* Token spelling table */
static const char *spellings[] = {
    [TOK_EOF]          = "EOF",
    [TOK_ERROR]        = "ERROR",
    [TOK_INT]          = "INT",
    [TOK_FLOAT]        = "FLOAT",
    [TOK_STRING]       = "STRING",
    [TOK_CHAR]         = "CHAR",
    [TOK_IDENT]        = "IDENT",
    [TOK_ASM]          = "asm",
    [TOK_BREAK]        = "break",
    [TOK_CLASS]        = "class",
    [TOK_COMPTIME]     = "comptime",
    [TOK_CONTINUE]     = "continue",
    [TOK_ELSE]         = "else",
    [TOK_ENUM]         = "enum",
    [TOK_EXTEND]       = "extend",
    [TOK_EXTERN]       = "extern",
    [TOK_FALSE]        = "false",
    [TOK_FN]           = "fn",
    [TOK_FOR]          = "for",
    [TOK_IF]           = "if",
    [TOK_IMPL]         = "impl",
    [TOK_IMPORT]       = "import",
    [TOK_LET]          = "let",
    [TOK_LOOP]         = "loop",
    [TOK_SPAWN]        = "spawn",
    [TOK_SYNC]         = "sync",
    [TOK_MACRO]        = "macro",
    [TOK_MODULE]       = "module",
    [TOK_MUT]          = "mut",
    [TOK_NULL]         = "null",
    [TOK_ORIGIN]       = "origin",
    [TOK_PROTOCOL]     = "protocol",
    [TOK_PUB]          = "pub",
    [TOK_RETURN]       = "return",
    [TOK_SELF]         = "self",
    [TOK_STRUCT]       = "struct",
    [TOK_SUPER]        = "super",
    [TOK_TRUE]         = "true",
    [TOK_WHILE]        = "while",
    [TOK_LPAREN]       = "(",
    [TOK_RPAREN]       = ")",
    [TOK_LBRACKET]     = "[",
    [TOK_RBRACKET]     = "]",
    [TOK_LBRACE]       = "{",
    [TOK_RBRACE]       = "}",
    [TOK_COLON]        = ":",
    [TOK_SEMI]         = ";",
    [TOK_COMMA]        = ",",
    [TOK_DOT]          = ".",
    [TOK_DOTDOT]       = "..",
    [TOK_DOTDOTDOT]    = "...",
    [TOK_ARROW]        = "->",
    [TOK_FATARROW]     = "=>",
    [TOK_DOUBLECOLON]  = "::",
    [TOK_COLONEQ]      = ":=",
    [TOK_PLUS]         = "+",
    [TOK_MINUS]        = "-",
    [TOK_STAR]         = "*",
    [TOK_SLASH]        = "/",
    [TOK_PERCENT]      = "%",
    [TOK_EQ]           = "=",
    [TOK_EQEQ]         = "==",
    [TOK_NOT]          = "!",
    [TOK_NOTEQ]        = "!=",
    [TOK_LT]           = "<",
    [TOK_GT]           = ">",
    [TOK_LTEQ]         = "<=",
    [TOK_GTEQ]         = ">=",
    [TOK_AMPAMP]       = "&&",
    [TOK_PIPEPIPE]     = "||",
    [TOK_AMP]          = "&",
    [TOK_PIPE]         = "|",
    [TOK_CARET]        = "^",
    [TOK_TILDE]        = "~",
    [TOK_SHL]          = "<<",
    [TOK_SHR]          = ">>",
    [TOK_PLUSEQ]       = "+=",
    [TOK_MINUSEQ]      = "-=",
    [TOK_STAREQ]       = "*=",
    [TOK_SLASHEQ]      = "/=",
    [TOK_QUES]         = "?",
    [TOK_QUESQUES]     = "??",
    [TOK_AS]           = "as",
    [TOK_AT]           = "@",
    [TOK_HASH]         = "#",
};

const char *nif_tok_spelling(NifTokKind k) {
    if (k < TOK_COUNT) return spellings[k];
    return "?";
}

/* --- Helpers --- */

static inline bool is_ident_start(char c) {
    return isalpha((unsigned char)c) || c == '_';
}

static inline bool is_ident_cont(char c) {
    return isalnum((unsigned char)c) || c == '_';
}

static void skip_whitespace(NifLexer *l) {
    for (;;) {
        char c = *l->ptr;
        switch (c) {
        case ' ': case '\t': case '\r':
            l->ptr++; l->col++;
            break;
        case '\n':
            l->ptr++; l->line++; l->col = 1;
            break;
        case '/':
            if (l->ptr[1] == '/') {
                l->ptr += 2; l->col += 2;
                while (*l->ptr && *l->ptr != '\n') { l->ptr++; l->col++; }
            } else if (l->ptr[1] == '*') {
                l->ptr += 2; l->col += 2;
                while (*l->ptr && !(*l->ptr == '*' && l->ptr[1] == '/')) {
                    if (*l->ptr == '\n') { l->line++; l->col = 1; }
                    else { l->col++; }
                    l->ptr++;
                }
                if (*l->ptr) { l->ptr += 2; l->col += 2; } // skip */
            } else return;
            break;
        default: return;
        }
    }
}

static NifToken make_tok(NifLexer *l, NifTokKind kind, const char *start, int len) {
    return (NifToken){
        .kind = kind,
        .start = start,
        .len = len,
        .loc = { .file = l->filename, .line = l->line, .col = l->col - len },
        .val = { .i64 = 0 }
    };
}

static NifToken read_number(NifLexer *l) {
    const char *start = l->ptr;
    int base = 10;

    if (*l->ptr == '0') {
        char next = l->ptr[1];
        if (next == 'x' || next == 'X') { base = 16; l->ptr += 2; }
        else if (next == 'b' || next == 'B') { base = 2; l->ptr += 2; }
        else if (next == 'o' || next == 'O') { base = 8; l->ptr += 2; }
    }

    bool is_float = false;
    while (isalnum((unsigned char)*l->ptr) || *l->ptr == '.' || *l->ptr == '_') {
        if (*l->ptr == '_') { l->ptr++; continue; }
        if (*l->ptr == '.' && !is_float) { is_float = true; l->ptr++; continue; }
        if (base == 16 && (*l->ptr == 'p' || *l->ptr == 'P') && !is_float) { is_float = true; l->ptr++; continue; }
        if (!isxdigit((unsigned char)*l->ptr)) break;
        l->ptr++;
    }

    /* Check for exponent */
    if (!is_float && (*l->ptr == 'e' || *l->ptr == 'E')) {
        is_float = true;
        l->ptr++;
        if (*l->ptr == '+' || *l->ptr == '-') l->ptr++;
        while (isdigit((unsigned char)*l->ptr)) l->ptr++;
    }

    /* Check for float suffix */
    if (!is_float && (*l->ptr == 'f' || *l->ptr == 'F')) {
        is_float = true; l->ptr++;
    }

    int len = (int)(l->ptr - start);
    NifToken tok = make_tok(l, is_float ? TOK_FLOAT : TOK_INT, start, len);
    l->col += len;

    if (is_float) {
        tok.val.f64 = strtod(start, NULL);
    } else {
        tok.val.i64 = strtoull(start, NULL, base);
    }
    return tok;
}

static char unescape_char(const char **s) {
    char c = *(*s)++;
    switch (c) {
    case 'n':  return '\n';
    case 'r':  return '\r';
    case 't':  return '\t';
    case '\\': return '\\';
    case '\'': return '\'';
    case '"':  return '"';
    case '0':  return '\0';
    case 'x': {
        char hi = *(*s)++, lo = *(*s)++;
        return (char)((isdigit((unsigned char)hi) ? hi - '0' : tolower((unsigned char)hi) - 'a' + 10) << 4 |
                      (isdigit((unsigned char)lo) ? lo - '0' : tolower((unsigned char)lo) - 'a' + 10));
    }
    default: return c;
    }
}

static NifToken read_string(NifLexer *l) {
    l->ptr++; // skip opening "
    const char *start = l->ptr;
    /* For now just scan to closing quote. Arena-allocated copies handled later. */
    while (*l->ptr && *l->ptr != '"') {
        if (*l->ptr == '\\') { l->ptr++; if (*l->ptr) l->ptr++; }
        else if (*l->ptr == '\n') { l->line++; l->col = 0; l->ptr++; }
        else { l->ptr++; }
    }
    int len = (int)(l->ptr - start);
    if (*l->ptr == '"') l->ptr++; // skip closing "
    l->col += len + 2;

    /* Build actual string in arena */
    char *buf = nif_arena_alloc(l->arena, len + 1);
    const char *s = start;
    char *d = buf;
    while (s < start + len) {
        if (*s == '\\') { s++; *d++ = unescape_char(&s); }
        else { *d++ = *s++; }
    }
    *d = '\0';

    NifToken tok = make_tok(l, TOK_STRING, buf, (int)(d - buf));
    return tok;
}

static NifToken read_char(NifLexer *l) {
    l->ptr++; // skip '
    char val;
    if (*l->ptr == '\\') { l->ptr++; val = unescape_char(&l->ptr); }
    else { val = *l->ptr++; }
    if (*l->ptr == '\'') l->ptr++;
    l->col += 3;
    NifToken tok = make_tok(l, TOK_CHAR, l->ptr - 2, 1);
    tok.val.i64 = (unsigned char)val;
    return tok;
}

static NifToken read_ident(NifLexer *l) {
    const char *start = l->ptr;
    while (is_ident_cont(*l->ptr)) l->ptr++;
    int len = (int)(l->ptr - start);
    l->col += len;

    /* Check keywords */
    for (Keyword *kw = keywords; kw->name; kw++) {
        if ((int)strlen(kw->name) == len && memcmp(kw->name, start, len) == 0) {
            return make_tok(l, kw->kind, start, len);
        }
    }

    /* Intern the identifier */
    const char *name = nif_intern(l->intern, start, len);
    NifToken tok = make_tok(l, TOK_IDENT, name, len);
    return tok;
}

/* --- Public API --- */

void nif_lexer_init(NifLexer *l, NifArena *arena, NifIntern *intern, NifErrorList *errors) {
    memset(l, 0, sizeof(*l));
    l->arena = arena;
    l->intern = intern;
    l->errors = errors;
    l->col = 1;
    l->line = 1;
}

void nif_lexer_start(NifLexer *l, const char *source, const char *filename) {
    l->src = source;
    l->ptr = source;
    l->filename = filename;
    l->line = 1;
    l->col = 1;
    l->has_peeked = false;
}

static NifToken lexer_next_inner(NifLexer *l) {
    skip_whitespace(l);

    if (*l->ptr == '\0') {
        return make_tok(l, TOK_EOF, l->ptr, 0);
    }

    char c = *l->ptr;

    /* Numbers */
    if (isdigit((unsigned char)c) || (c == '.' && isdigit((unsigned char)l->ptr[1]))) {
        return read_number(l);
    }

    /* Strings */
    if (c == '"') return read_string(l);
    if (c == '\'') return read_char(l);

    /* Identifiers */
    if (is_ident_start(c)) return read_ident(l);

    /* Operators and punctuation */
    char c2 = l->ptr[1];
    char c3 = l->ptr[2];

#define T1(ch, kind) do { l->ptr++; l->col++; return make_tok(l, kind, l->ptr-1, 1); } while(0)
#define T2(ch1, ch2, kind1, kind2) do { \
    if (c2 == (ch2)) { l->ptr += 2; l->col += 2; return make_tok(l, kind2, l->ptr-2, 2); } \
    T1(c, kind1); \
} while(0)

    switch (c) {
    case '(': T1(c, TOK_LPAREN);
    case ')': T1(c, TOK_RPAREN);
    case '[': T1(c, TOK_LBRACKET);
    case ']': T1(c, TOK_RBRACKET);
    case '{': T1(c, TOK_LBRACE);
    case '}': T1(c, TOK_RBRACE);
    case ':':
        if (c2 == ':') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_DOUBLECOLON, l->ptr-2, 2); }
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_COLONEQ, l->ptr-2, 2); }
        T1(c, TOK_COLON);
    case ';': T1(c, TOK_SEMI);
    case ',': T1(c, TOK_COMMA);
    case '@': T1(c, TOK_AT);
    case '#': T1(c, TOK_HASH);

    case '.':
        if (c2 == '.' && c3 == '.') { l->ptr += 3; l->col += 3; return make_tok(l, TOK_DOTDOTDOT, l->ptr-3, 3); }
        if (c2 == '.') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_DOTDOT, l->ptr-2, 2); }
        T1(c, TOK_DOT);

    case '+':
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_PLUSEQ, l->ptr-2, 2); }
        T1(c, TOK_PLUS);

    case '-':
        if (c2 == '>') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_ARROW, l->ptr-2, 2); }
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_MINUSEQ, l->ptr-2, 2); }
        T1(c, TOK_MINUS);

    case '*':
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_STAREQ, l->ptr-2, 2); }
        T1(c, TOK_STAR);

    case '/':
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_SLASHEQ, l->ptr-2, 2); }
        T1(c, TOK_SLASH);

    case '%': T1(c, TOK_PERCENT);

    case '=':
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_EQEQ, l->ptr-2, 2); }
        if (c2 == '>') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_FATARROW, l->ptr-2, 2); }
        T1(c, TOK_EQ);

    case '!':
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_NOTEQ, l->ptr-2, 2); }
        T1(c, TOK_NOT);

    case '<':
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_LTEQ, l->ptr-2, 2); }
        if (c2 == '<') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_SHL, l->ptr-2, 2); }
        T1(c, TOK_LT);

    case '>':
        if (c2 == '=') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_GTEQ, l->ptr-2, 2); }
        if (c2 == '>') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_SHR, l->ptr-2, 2); }
        T1(c, TOK_GT);

    case '&':
        if (c2 == '&') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_AMPAMP, l->ptr-2, 2); }
        T1(c, TOK_AMP);

    case '|':
        if (c2 == '|') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_PIPEPIPE, l->ptr-2, 2); }
        T1(c, TOK_PIPE);

    case '^': T1(c, TOK_CARET);
    case '~': T1(c, TOK_TILDE);

    case '?':
        if (c2 == '?') { l->ptr += 2; l->col += 2; return make_tok(l, TOK_QUESQUES, l->ptr-2, 2); }
        T1(c, TOK_QUES);

    default:
        l->ptr++; l->col++;
        return make_tok(l, TOK_ERROR, l->ptr-1, 1);
    }

#undef T1
#undef T2
}

NifToken nif_lexer_next(NifLexer *l) {
    if (l->has_peeked) {
        l->has_peeked = false;
        return l->peeked;
    }
    NifToken t = lexer_next_inner(l);
    return t;
}

NifToken nif_lexer_peek(NifLexer *l) {
    if (!l->has_peeked) {
        l->peeked = lexer_next_inner(l);
        l->has_peeked = true;
    }
    return l->peeked;
}
