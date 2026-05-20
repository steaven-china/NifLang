// Niflang v5 — Floating point + while loop

extern printf(fmt: string, ...): i32

fn main(): i32 {
    pi := 0.0
    sign := 1.0
    i := 0
    
    // Leibniz series: π/4 = 1 - 1/3 + 1/5 - 1/7 + ...
    while i < 10000000 {
        pi = pi + sign / (2.0 * i + 1.0)
        sign = sign * (-1.0)
        i = i + 1
    }
    
    printf("pi = %.10f (10M terms)\n", 4.0 * pi)
    0
}
