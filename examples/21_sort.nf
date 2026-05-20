// Array test 3: bubble sort with array assignment
extern printf(fmt: string, ...): i32

fn main(): i32 {
    a := [5, 2, 8, 1, 9, 3]
    n := 6
    
    printf("Before: ")
    i := 0
    while i < n { printf("%d ", a[i]); i = i + 1 }
    printf("\n")
    
    // Bubble sort
    i = 0
    while i < n {
        j := 0
        while j < n - 1 {
            if a[j] > a[j + 1] {
                t := a[j]
                a[j] = a[j + 1]
                a[j + 1] = t
            }
            j = j + 1
        }
        i = i + 1
    }
    
    printf("After:  ")
    i = 0
    while i < n { printf("%d ", a[i]); i = i + 1 }
    printf("\n")
    
    // Float array swap
    b := [3.3, 1.1, 2.2]
    printf("Float before: ")
    i = 0
    while i < 3 { printf("%.1f ", b[i]); i = i + 1 }
    printf("\n")
    
    // Swap first two
    t2: f64 = b[0]
    b[0] = b[1]
    b[1] = t2
    
    printf("Float after:  ")
    i = 0
    while i < 3 { printf("%.1f ", b[i]); i = i + 1 }
    printf("\n")
    
    0
}
