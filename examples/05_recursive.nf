// Niflang v5 — Recursive fibonacci

extern printf(fmt: string, ...): i32

impl i32 {
    fib(): i32 {
        if self < 2 { self }
        else { (self - 1).fib() + (self - 2).fib() }
    }
}

fn main(): i32 {
    i := 0
    while i <= 20 {
        printf("fib(%d) = %d\n", i, i.fib())
        i = i + 1
    }
    0
}
