extern printf(fmt: string, ...): i32

fn main(): i32 {
    n := 100000000
    sum := 0.0
    sign := 1.0
    i := 0
    
    while i < n {
        sum = sum + sign / (2.0 * i + 1.0)
        sign = sign * (-1.0)
        i = i + 1
    }
    
    printf("pi = %.10f (%d terms)\n", 4.0*sum, n)
    0
}
