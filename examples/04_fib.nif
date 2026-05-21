// Niflang v5 — If/else + while control flow

extern printf(fmt: string, ...): i32

fn fib(n: i32): i32 {
    a := 0
    b := 1
    i := 0
    while i < n {
        t := a + b
        a = b
        b = t
        i = i + 1
    }
    a
}

fn main(): i32 {
    n := 10
    i := 0
    
    while i <= n {
        f := fib(i)
        if f > 20 {
            printf("fib(%d) = %d (large!)\n", i, f)
        } else {
            printf("fib(%d) = %d\n", i, f)
        }
        i = i + 1
    }
    
    printf("fib(40) = %d\n", fib(40))
    0
}
