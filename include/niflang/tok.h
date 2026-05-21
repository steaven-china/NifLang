#ifndef NIF_TOK_H
#define NIF_TOK_H

/* Token kinds — sorted by category for agent readability */
typedef enum {
    TOK_EOF = 0,
    TOK_ERROR,

    /* Literals */
    TOK_INT,          // 42, 0xFF
    TOK_FLOAT,        // 3.14, 1e10
    TOK_STRING,       // "hello"
    TOK_CHAR,         // 'x'

    /* Identifiers */
    TOK_IDENT,        // foo_bar

    /* Keywords — alphabetical */
    TOK_ASM,
    TOK_BREAK,
    TOK_CLASS,
    TOK_COMPTIME,
    TOK_CONTINUE,
    TOK_ELSE,
    TOK_ENUM,
    TOK_EXTEND,
    TOK_EXTERN,
    TOK_FALSE,
    TOK_FN,
    TOK_FOR,
    TOK_IF,
    TOK_IMPL,
    TOK_IMPORT,
    TOK_LET,
    TOK_LOOP,
    TOK_SPAWN,
    TOK_SYNC,
    TOK_MACRO,
    TOK_MODULE,
    TOK_MUT,
    TOK_ORIGIN,
    TOK_NULL,
    TOK_PROTOCOL,
    TOK_PUB,
    TOK_RETURN,
    TOK_SELF,
    TOK_STRUCT,
    TOK_SUPER,
    TOK_TRUE,
    TOK_WHILE,

    /* Symbols */
    TOK_LPAREN,       // (
    TOK_RPAREN,       // )
    TOK_LBRACKET,     // [
    TOK_RBRACKET,     // ]
    TOK_LBRACE,       // {
    TOK_RBRACE,       // }

    TOK_COLON,        // :
    TOK_SEMI,         // ;
    TOK_COMMA,        // ,
    TOK_DOT,          // .
    TOK_DOTDOT,       // ..
    TOK_DOTDOTDOT,    // ...
    TOK_ARROW,        // ->
    TOK_FATARROW,     // =>
    TOK_DOUBLECOLON,  // ::
    TOK_COLONEQ,       // :=

    TOK_PLUS,         // +
    TOK_MINUS,        // -
    TOK_STAR,         // *
    TOK_SLASH,        // /
    TOK_PERCENT,      // %
    TOK_EQ,           // =
    TOK_EQEQ,         // ==
    TOK_NOT,          // !
    TOK_NOTEQ,        // !=
    TOK_LT,           // <
    TOK_GT,           // >
    TOK_LTEQ,         // <=
    TOK_GTEQ,         // >=
    TOK_AMPAMP,       // &&
    TOK_PIPEPIPE,     // ||
    TOK_AMP,          // &
    TOK_PIPE,         // |
    TOK_CARET,        // ^
    TOK_TILDE,        // ~
    TOK_SHL,          // <<
    TOK_SHR,          // >>
    TOK_PLUSEQ,       // +=
    TOK_MINUSEQ,      // -=
    TOK_STAREQ,       // *=
    TOK_SLASHEQ,      // /=
    TOK_QUES,         // ?
    TOK_QUESQUES,     // ??
    TOK_AS,           // as
    TOK_AT,           // @
    TOK_HASH,         // #

    TOK_COUNT
} NifTokKind;

typedef struct {
    NifTokKind kind;
    const char *start;   // pointer into source
    int         len;
    NifLoc      loc;
    union {
        uint64_t i64;
        double   f64;
    } val;
} NifToken;

/* Token names — for debug and JSON */
const char *nif_tok_name(NifTokKind k);
const char *nif_tok_spelling(NifTokKind k);

#endif /* NIF_TOK_H */
