// Break/continue test
extern printf(fmt: string, ...): i32

fn main(): i32 {
    // continue: skip even numbers, print odds
    printf("Odd numbers < 10: ")
    i := 0
    while i < 10 {
        i = i + 1
        if i - (i / 2) * 2 == 0 { continue }  // even → skip
        printf("%d ", i)
    }
    printf("\n")
    // Expected: 1 3 5 7 9

    // break: exit loop early
    printf("Numbers until 5: ")
    j := 0
    while j < 10 {
        if j == 5 { break }
        printf("%d ", j)
        j = j + 1
    }
    printf("\n")
    // Expected: 0 1 2 3 4

    // Search with break
    target := 7
    k := 0
    found := 0
    while k < 10 {
        if k == target {
            found = 1
            break
        }
        k = k + 1
    }
    if found == 1 {
        printf("Found %d!\n", target)
    } else {
        printf("Not found\n")
    }

    0
}
