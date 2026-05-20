// Mini program: Compute fib(40) recursively and print timing info
extern printf(fmt: string, ...): i32

fn fib(n: i32): i32 {
    if n < 2 { n }
    else { fib(n-1) + fib(n-2) }
}

fn main(): i32 {
    printf("Computing fib(0..20):\n")
    i := 0
    while i <= 20 {
        printf("fib(%d) = %d\n", i, fib(i))
        i = i + 1
    }
    printf("fib(40) = %d\n", fib(40))
    0
}
