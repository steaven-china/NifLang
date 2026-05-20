// Niflang v5 — Basic arithmetic + printf

extern printf(fmt: string, ...): i32

fn main(): i32 {
    x := 42
    y := x * 2 + 10
    
    printf("x = %d, y = %d\n", x, y)
    printf("sum = %d\n", x + y)
    
    0
}
