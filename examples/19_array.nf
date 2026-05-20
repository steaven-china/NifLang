// Array test 1: basic array literal and indexing
extern printf(fmt: string, ...): i32

fn main(): i32 {
    a := [10, 20, 30, 40, 50]
    
    printf("a[0] = %d\n", a[0])
    printf("a[1] = %d\n", a[1])
    printf("a[2] = %d\n", a[2])
    printf("a[3] = %d\n", a[3])
    printf("a[4] = %d\n", a[4])
    
    // Sum with loop
    sum := 0
    i := 0
    while i < 5 {
        sum = sum + a[i]
        i = i + 1
    }
    printf("sum = %d\n", sum)
    0
}
