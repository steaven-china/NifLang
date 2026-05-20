// Mini program 3: Calculate e (Euler's number) via Taylor series
extern printf(fmt: string, ...): i32

fn factorial(n: i32): i32 {
    result := 1
    i := 1
    while i <= n {
        result = result * i
        i = i + 1
    }
    result
}

fn main(): i32 {
    n := 10
    i := 0
    e: f64 = 0.0

    while i <= n {
        fact := factorial(i)
        term: f64 = 1.0 / fact
        e = e + term
        i = i + 1
    }

    printf("e ≈ %.10f (%d terms)\n", e, n + 1)
    printf("e  = 2.718281828459045...\n")
    0
}
