// Test program for lib/math.nf
extern printf(fmt: string, ...): i32

fn abs_i32(x: i32): i32 { if x < 0 { x * (-1) } else { x } }
fn min_i32(a: i32, b: i32): i32 { if a < b { a } else { b } }
fn max_i32(a: i32, b: i32): i32 { if a > b { a } else { b } }
fn gcd(a: i32, b: i32): i32 { x := a; y := b; while y != 0 { t := y; y = x - (x / y) * y; x = t }; x }
fn lcm(a: i32, b: i32): i32 { a / gcd(a, b) * b }
fn factorial(n: i32): i32 { result := 1; i := 1; while i <= n { result = result * i; i = i + 1 }; result }

fn is_prime(n: i32): i32 {
    if n < 2 { 0 }
    else {
        found := 0; i := 2
        while i * i <= n {
            if n - (n / i) * i == 0 { found = 1 }
            i = i + 1
        }
        if found == 1 { 0 }
        else { 1 }
    }
}

fn pow_i32(base: i32, exp: i32): i32 { result := 1; i := 0; while i < exp { result = result * base; i = i + 1 }; result }
extern sqrt(x: f64): f64
fn hypot(x: f64, y: f64): f64 { sqrt(x*x + y*y) }
fn deg2rad(deg: f64): f64 { deg * 3.141592653589793 / 180.0 }

fn main(): i32 {
    printf("=== Integer Math ===\n")
    printf("abs(-5)=%d min(3,7)=%d max(3,7)=%d\n", abs_i32(-5), min_i32(3,7), max_i32(3,7))
    printf("gcd(48,18)=%d lcm(12,18)=%d\n", gcd(48,18), lcm(12,18))
    printf("factorial(5)=%d factorial(8)=%d\n", factorial(5), factorial(8))
    printf("pow(2,10)=%d pow(3,5)=%d\n", pow_i32(2,10), pow_i32(3,5))
    
    printf("Primes < 50: ")
    n := 2
    while n < 50 {
        if is_prime(n) == 1 { printf("%d ", n) }
        n = n + 1
    }
    printf("\n")

    printf("hypot(3,4)=%.1f deg2rad(180)=%.6f deg2rad(90)=%.6f\n", hypot(3.0,4.0), deg2rad(180.0), deg2rad(90.0))
    0
}
