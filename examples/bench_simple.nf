extern printf(fmt: string, ...): i32

fn main(): i32 {
    i := 0
    n := 100
    
    while i < n {
        i = i + 1
    }
    
    printf("done: %d\n", i)
    0
}
