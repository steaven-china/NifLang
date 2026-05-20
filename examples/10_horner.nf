// Example 10: Polynomial evaluation (Horner's method) — 20M iterations
extern printf(fmt: string, ...): i32

fn horner(x: f64, n: i32): f64 {
    // Evaluate 1 + 2x + 3x^2 + 4x^3 + 5x^4 + 6x^5
    result: f64 = 6.0
    i := 5
    while i > 0 {
        result = result * x + i
        i = i - 1
    }
    result
}

fn main(): i32 {
    n := 20000000
    i := 0
    sum: f64 = 0.0
    
    while i < n {
        x: f64 = 0.5 + i * 0.00000001
        sum = sum + horner(x, 0)
        i = i + 1
    }
    
    printf("20M Horner evals: sum = %.6f\n", sum)
    0
}
