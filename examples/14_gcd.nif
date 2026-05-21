// Mini program 2: GCD + LCM calculator
extern printf(fmt: string, ...): i32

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

fn main(): i32 {
    printf("gcd(48, 18) = %d\n", gcd(48, 18))
    printf("gcd(1071, 462) = %d\n", gcd(1071, 462))
    printf("lcm(12, 18) = %d\n", lcm(12, 18))
    printf("lcm(7, 13) = %d\n", lcm(7, 13))

    // Verify with loop
    i := 1
    while i <= 10 {
        j := i
        while j <= 10 {
            g := gcd(i, j)
            l := lcm(i, j)
            printf("gcd(%d,%d)=%d  lcm=%d\n", i, j, g, l)
            j = j + 1
        }
        i = i + 1
    }
    0
}
