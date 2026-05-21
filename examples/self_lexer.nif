// Niflang lexer — written in Niflang!
// This compiles via niflang → C → gcc → self-hosted lexer

extern nif_putchar(c: i32): void
extern nif_print_str(s: string): void
extern nif_print_int(n: i32): void
extern nif_str_len(s: string): i32
extern nif_str_at(s: string, i: i32): i32
extern nif_str_cmp(a: string, b: string): i32
extern nif_alloc(size: i32): i32

// Keyword table (simplified)
fn is_keyword(s: string): i32 {
    if nif_str_cmp(s, "fn") == 0 { 1 }
    else if nif_str_cmp(s, "impl") == 0 { 1 }
    else if nif_str_cmp(s, "struct") == 0 { 1 }
    else if nif_str_cmp(s, "extern") == 0 { 1 }
    else if nif_str_cmp(s, "if") == 0 { 1 }
    else if nif_str_cmp(s, "else") == 0 { 1 }
    else if nif_str_cmp(s, "while") == 0 { 1 }
    else if nif_str_cmp(s, "for") == 0 { 1 }
    else if nif_str_cmp(s, "return") == 0 { 1 }
    else if nif_str_cmp(s, "true") == 0 { 1 }
    else if nif_str_cmp(s, "false") == 0 { 1 }
    else if nif_str_cmp(s, "i32") == 0 { 1 }
    else if nif_str_cmp(s, "f64") == 0 { 1 }
    else if nif_str_cmp(s, "string") == 0 { 1 }
    else { 0 }
}

fn is_digit(c: i32): i32 { if c >= 48 { if c <= 57 { 1 } else { 0 } } else { 0 } }
fn is_alpha(c: i32): i32 {
    if c >= 65 { if c <= 90 { 1 } else { 0 } }
    else if c >= 97 { if c <= 122 { 1 } else { 0 } }
    else if c == 95 { 1 }
    else { 0 }
}

// Tokenize a source string
fn tokenize(src: string): i32 {
    len := nif_str_len(src)
    i := 0
    count := 0
    
    while i < len {
        c := nif_str_at(src, i)
        
        // Skip whitespace
        if c == 32 { i = i + 1 }
        else if c == 10 { i = i + 1 }
        else if c == 13 { i = i + 1 }
        else if c == 9 { i = i + 1 }
        
        // Skip comments
        else if c == 47 {
            next := nif_str_at(src, i + 1)
            if next == 47 {
                i = i + 2
                while i < len {
                    if nif_str_at(src, i) == 10 { i = i + 1; break }
                    else { i = i + 1 }
                }
            } else { i = i + 1 }
        }
        
        // Identifiers & keywords
        else if is_alpha(c) == 1 {
            start := i
            i = i + 1
            while i < len {
                d := nif_str_at(src, i)
                if is_alpha(d) == 1 { i = i + 1 }
                else if is_digit(d) == 1 { i = i + 1 }
                else { break }
            }
            // Print token (simplified)
            count = count + 1
        }
        
        // Numbers
        else if is_digit(c) == 1 {
            i = i + 1
            while i < len {
                if is_digit(nif_str_at(src, i)) == 1 { i = i + 1 }
                else { break }
            }
            count = count + 1
        }
        
        // Operators (simplified)
        else if c == 43 { i = i + 1; count = count + 1 }
        else if c == 45 { i = i + 1; count = count + 1 }
        else if c == 42 { i = i + 1; count = count + 1 }
        else if c == 47 { i = i + 1; count = count + 1 }
        else if c == 61 { i = i + 1; count = count + 1 }
        else if c == 40 { i = i + 1; count = count + 1 }
        else if c == 41 { i = i + 1; count = count + 1 }
        else if c == 123 { i = i + 1; count = count + 1 }
        else if c == 125 { i = i + 1; count = count + 1 }
        else if c == 58 { i = i + 1; count = count + 1 }
        else if c == 59 { i = i + 1; count = count + 1 }
        else if c == 44 { i = i + 1; count = count + 1 }
        else { i = i + 1 }
    }
    count
}

fn main(): i32 {
    // Embedded test source
    src := "fn main(): i32 { x := 42; while x > 0 { x = x - 1 }; x }"
    nif_print_str("Lexing: ")
    nif_print_str(src)
    nif_print_str("\n")
    
    tokens := tokenize(src)
    nif_print_str("Token count: ")
    nif_print_int(tokens)
    nif_print_str("\n")
    0
}
