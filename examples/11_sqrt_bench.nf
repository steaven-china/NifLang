// Example 11: Pure sqrt benchmark — 20M calls
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

fn main(): i32 {
    n := 20000000
    i := 0
    sum: f64 = 0.0
    
    while i < n {
        x: f64 = 1.0 + i * 0.00000005
        sum = sum + sqrt(x*x + 4.0)
        i = i + 1
    }
    
    printf("20M sqrts: sum = %.6f\n", sum)
    0
}
