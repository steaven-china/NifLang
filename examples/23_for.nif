// For loop test
extern printf(fmt: string, ...): i32

fn main(): i32 {
    // Basic for loop
    printf("Count 0..4: ")
    for i in 5 {
        printf("%d ", i)
    }
    printf("\n")

    // For with break
    printf("Break at 5: ")
    for i in 10 {
        printf("%d ", i)
        if i == 4 { break }
    }
    printf("\n")

    // For with continue
    printf("Even numbers < 10: ")
    for i in 10 {
        if i - (i / 2) * 2 == 0 { printf("%d ", i) }
    }
    printf("\n")

    // Sum via for
    sum := 0
    for i in 101 {
        sum = sum + i
    }
    printf("Sum 0..100 = %d\n", sum)

    0
}
