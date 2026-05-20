extern printf(fmt: string, ...): i32

impl i32 {
    double(): i32 { self * 2 }
}

fn {
    main(): i32 {
        x := 21
        y := x.double()
        printf("%d doubled = %d\n", x, y)
        0
    }
}
