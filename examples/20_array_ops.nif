// Array test 2: read-only operations
extern printf(fmt: string, ...): i32

fn main(): i32 {
    // Integer array
    a := [5, 2, 8, 1, 9, 3, 7, 4, 6, 0]
    n := 10
    
    // Print all
    printf("Array:  ")
    i := 0
    while i < n {
        printf("%d ", a[i])
        i = i + 1
    }
    printf("\n")
    
    // Sum
    sum := 0
    i = 0
    while i < n { sum = sum + a[i]; i = i + 1 }
    printf("Sum   = %d\n", sum)
    
    // Min
    min := a[0]
    i = 1
    while i < n {
        if a[i] < min { min = a[i] }
        i = i + 1
    }
    printf("Min   = %d\n", min)
    
    // Max
    max := a[0]
    i = 1
    while i < n {
        if a[i] > max { max = a[i] }
        i = i + 1
    }
    printf("Max   = %d\n", max)
    
    // Search
    target := 7
    i = 0
    found := -1
    while i < n {
        if a[i] == target { found = i }
        i = i + 1
    }
    if found >= 0 {
        printf("Found %d at index %d\n", target, found)
    } else {
        printf("%d not found\n", target)
    }
    
    // Float array
    b := [1.1, 2.2, 3.3, 4.4, 5.5]
    printf("Floats: ")
    i = 0
    while i < 5 {
        printf("%.1f ", b[i])
        i = i + 1
    }
    printf("\n")
    
    0
}
