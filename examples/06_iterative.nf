// Example 06: Newton's method for sqrt
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

fn newton_sqrt(x: f64): f64 {
    guess := x
    i := 0
    while i < 10 {
        guess = guess - (guess*guess - x) / (2.0*guess)
        i = i + 1
    }
    guess
}

fn main(): i32 {
    a: f64 = newton_sqrt(2.0)
    b: f64 = sqrt(2.0)
    printf("sqrt(2):  newton=%.10f  libc=%.10f\n", a, b)

    a = newton_sqrt(3.0)
    b = sqrt(3.0)
    printf("sqrt(3):  newton=%.10f  libc=%.10f\n", a, b)

    a = newton_sqrt(10.0)
    b = sqrt(10.0)
    printf("sqrt(10): newton=%.10f  libc=%.10f\n", a, b)

    a = newton_sqrt(100.0)
    b = sqrt(100.0)
    printf("sqrt(100):newton=%.10f  libc=%.10f\n", a, b)

    0
}
