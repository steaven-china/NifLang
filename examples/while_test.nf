extern printf(fmt: string, ...): i32

fn main(): i32 {
    i := 0
    while i < 5 {
        printf("%d\n", i)
        i = i + 1
    }
    0
}
