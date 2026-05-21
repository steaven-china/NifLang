// Array test 2: bubble sort + float array
extern printf(fmt: string, ...): i32

fn main(): i32 {
    // Integer sort
    a := [5, 2, 8, 1, 9, 3]
    n := 6
    
    printf("Before sort: ")
    i := 0
    while i < n {
        printf("%d ", a[i])
        i = i + 1
    }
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
    
    printf("After sort:  ")
    i = 0
    while i < n {
        printf("%d ", a[i])
        i = i + 1
    }
    printf("\n")
    
    // Float array
    b := [1.5, 2.5, 3.5]
    printf("Float array: ")
    i = 0
    while i < 3 {
        printf("%.1f ", b[i])
        i = i + 1
    }
    printf("\n")
    
    0
}
