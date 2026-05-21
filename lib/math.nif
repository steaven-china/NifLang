// Niflang Standard Library — math.nf
// Functions that work with current x64 codegen (no auto-return from if-bodies)

extern nif_print_str(s: string): void
extern nif_print_int(n: i32): void
extern nif_print_float(x: f64): void

/* ── Integer Math ─────────────────────────────────── */

fn abs_i32(x: i32): i32 { if x < 0 { x * (-1) } else { x } }

fn min_i32(a: i32, b: i32): i32 { if a < b { a } else { b } }

fn max_i32(a: i32, b: i32): i32 { if a > b { a } else { b } }

fn gcd(a: i32, b: i32): i32 {
    x := a
    y := b
    while y != 0 {
        t := y
        y = x - (x / y) * y
        x = t
    }
    x
}

fn lcm(a: i32, b: i32): i32 {
    a / gcd(a, b) * b
}

fn factorial(n: i32): i32 {
    result := 1
    i := 1
    while i <= n {
        result = result * i
        i = i + 1
    }
    result
}

fn is_prime(n: i32): i32 {
    if n < 2 { 0 }
    else {
        found := 0
        i := 2
        while i * i <= n {
            if n - (n / i) * i == 0 { found = 1 }
            i = i + 1
        }
        if found == 1 { 0 }
        else { 1 }
    }
}

fn pow_i32(base: i32, exp: i32): i32 {
    result := 1
    i := 0
    while i < exp {
        result = result * base
        i = i + 1
    }
    result
}

/* ── Float Math ───────────────────────────────────── */
extern sqrt(x: f64): f64

fn abs_f64(x: f64): f64 { if x < 0.0 { -x } else { x } }
fn min_f64(a: f64, b: f64): f64 { if a < b { a } else { b } }
fn max_f64(a: f64, b: f64): f64 { if a > b { a } else { b } }

fn pow_f64(base: f64, exp: i32): f64 {
    result: f64 = 1.0
    i := 0
    while i < exp {
        result = result * base
        i = i + 1
    }
    result
}

fn hypot(x: f64, y: f64): f64 { sqrt(x*x + y*y) }
fn deg2rad(deg: f64): f64 { deg * 3.141592653589793 / 180.0 }
fn rad2deg(rad: f64): f64 { rad * 180.0 / 3.141592653589793 }
