// Example 08: Benchmark — Newton sqrt 40M iterations
extern printf(fmt: string, ...): i32

fn newton_sqrt(x: f64): f64 {
    guess := x
    i := 0
    while i < 8 {
        guess = guess - (guess*guess - x) / (2.0*guess)
        i = i + 1
    }
    guess
}

fn main(): i32 {
    n := 10000000
    i := 0
    sum: f64 = 0.0

    while i < n {
        val: f64 = 1.0 + i * 0.0000001  // slowly increasing
        s := newton_sqrt(val)
        sum = sum + s
        i = i + 1
    }

    printf("10M Newton sqrts: sum=%.6f\n", sum)
    0
}
