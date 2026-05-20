// Self-Hosting Lexer v2.1 — using nif_print_substr

extern nif_print_str(s: string): void
extern nif_print_substr(s: string, start: i32, len: i32): void
extern nif_print_int(n: i32): void
extern nif_putchar(c: i32): void
extern nif_str_len(s: string): i32
extern nif_str_at(s: string, i: i32): i32
extern nif_str_ncmp(a: string, b: string, n: i32): i32
extern nif_read_file(path: string): string

fn is_alpha(c: i32): i32 { if c >= 65 { if c <= 90 { 1 } else { 0 } } else if c >= 97 { if c <= 122 { 1 } else { 0 } } else if c == 95 { 1 } else { 0 } }
fn is_digit(c: i32): i32 { if c >= 48 { if c <= 57 { 1 } else { 0 } } else { 0 } }
fn is_alnum(c: i32): i32 { if is_alpha(c) == 1 { 1 } else { is_digit(c) } }

fn print_tok(kind: i32, src: string, start: i32, len: i32): void {
    if kind == 0 { nif_print_str("ID\t") }
    else if kind == 1 { nif_print_str("INT\t") }
    else if kind == 2 { nif_print_str("STR\t") }
    else if kind == 3 { nif_print_str("KW\t") }
    else if kind == 4 { nif_print_str("OP\t") }
    else { nif_print_str("?\t") }
    nif_print_substr(src, start, len)
    nif_putchar(10)
}

fn is_kw(src: string, start: i32, len: i32): i32 {
    if len == 2 { if nif_str_ncmp(src + start, "fn", 2) == 0 { 1 } else if nif_str_ncmp(src + start, "if", 2) == 0 { 1 } else { 0 } }
    else if len == 3 { if nif_str_ncmp(src + start, "i32", 3) == 0 { 1 } else if nif_str_ncmp(src + start, "f64", 3) == 0 { 1 } else { 0 } }
    else if len == 4 { if nif_str_ncmp(src + start, "impl", 4) == 0 { 1 } else if nif_str_ncmp(src + start, "else", 4) == 0 { 1 } else if nif_str_ncmp(src + start, "true", 4) == 0 { 1 } else { 0 } }
    else if len == 5 { if nif_str_ncmp(src + start, "while", 5) == 0 { 1 } else if nif_str_ncmp(src + start, "false", 5) == 0 { 1 } else { 0 } }
    else if len == 6 { if nif_str_ncmp(src + start, "struct", 6) == 0 { 1 } else if nif_str_ncmp(src + start, "return", 6) == 0 { 1 } else if nif_str_ncmp(src + start, "string", 6) == 0 { 1 } else if nif_str_ncmp(src + start, "extern", 6) == 0 { 1 } else { 0 } }
    else { 0 }
}

fn tokenize(src: string, len: i32): i32 {
    i := 0
    count := 0
    
    while i < len {
        c := nif_str_at(src, i)
        
        if c == 32 { i = i + 1 }
        else if c == 10 { i = i + 1 }
        else if c == 13 { i = i + 1 }
        else if c == 9 { i = i + 1 }
        
        else if c == 47 {
            if i + 1 < len { if nif_str_at(src, i+1) == 47 { i = i + 2; while i < len { if nif_str_at(src, i) == 10 { i = i + 1; break } else { i = i + 1 } } } else { print_tok(4, src, i, 1); i = i + 1; count = count + 1 } }
            else { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        }
        
        else if c == 34 {
            start := i
            i = i + 1
            while i < len { if nif_str_at(src, i) == 34 { i = i + 1; break } else { i = i + 1 } }
            print_tok(2, src, start, i - start)
            count = count + 1
        }
        
        else if is_alpha(c) == 1 || c == 95 {
            start := i
            i = i + 1
            while i < len { if is_alnum(nif_str_at(src, i)) == 1 { i = i + 1 } else { break } }
            tok_len := i - start
            if is_kw(src, start, tok_len) == 1 { print_tok(3, src, start, tok_len) }
            else { print_tok(0, src, start, tok_len) }
            count = count + 1
        }
        
        else if is_digit(c) == 1 {
            start := i
            i = i + 1
            while i < len { if is_digit(nif_str_at(src, i)) == 1 { i = i + 1 } else { break } }
            print_tok(1, src, start, i - start)
            count = count + 1
        }
        
        else if c == 43 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 45 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 42 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 40 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 41 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 123 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 125 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 58 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 59 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 44 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 46 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else if c == 61 { print_tok(4, src, i, 1); i = i + 1; count = count + 1 }
        else { i = i + 1 }
    }
    count
}

fn main(): i32 {
    src: string = nif_read_file("examples/02_pi.nf")
    len := nif_str_len(src)
    nif_print_str("=== Lexing examples/02_pi.nf ===\n")
    tokens := tokenize(src, len)
    nif_print_str("=== ")
    nif_print_int(tokens)
    nif_print_str(" tokens ===\n")
    0
}
