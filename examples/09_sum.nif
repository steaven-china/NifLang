// Example 09: Iterative summation benchmark
extern printf(fmt: string, ...): i32

fn main(): i32 {
    n := 50000000
    i := 0
    sum: f64 = 0.0
    
    while i < n {
        sum = sum + 1.0 / (1.0 + i * 0.0000001)
        i = i + 1
    }
    
    printf("50M iterations: sum = %.6f\n", sum)
    0
}
