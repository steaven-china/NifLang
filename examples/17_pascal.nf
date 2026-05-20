// Mini program: Pascal's triangle (first 12 rows)
extern printf(fmt: string, ...): i32

fn binomial(n: i32, k: i32): i32 {
    if k == 0 { 1 }
    else if k == n { 1 }
    else { binomial(n-1, k-1) + binomial(n-1, k) }
}

fn main(): i32 {
    n := 0
    while n < 12 {
        // Print leading spaces
        s := n
        while s < 12 {
            printf("   ")
            s = s + 1
        }
        // Print coefficients
        k := 0
        while k <= n {
            b := binomial(n, k)
            if b < 10 { printf("  %d ", b) }
            else if b < 100 { printf(" %d ", b) }
            else { printf("%d ", b) }
            k = k + 1
        }
        printf("\n")
        n = n + 1
    }
    0
}
