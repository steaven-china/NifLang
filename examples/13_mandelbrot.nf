// Mini program 1: Mandelbrot ASCII art (40x20)
extern printf(fmt: string, ...): i32

fn mandelbrot(cx: f64, cy: f64): i32 {
    zx: f64 = 0.0
    zy: f64 = 0.0
    iter := 0
    escaped := 0

    while iter < 50 {
        if zx*zx + zy*zy > 4.0 { escaped = iter }
        tmp := zx*zx - zy*zy + cx
        zy = 2.0*zx*zy + cy
        zx = tmp
        iter = iter + 1
    }
    escaped
}

fn main(): i32 {
    y := 0
    while y < 20 {
        x := 0
        while x < 40 {
            cx: f64 = x * 0.08 - 2.0
            cy: f64 = y * 0.08 - 1.0
            m := mandelbrot(cx, cy)
            if m == 0 { printf("#") }
            else if m < 5 { printf("@") }
            else if m < 10 { printf("%%") }
            else if m < 20 { printf("*") }
            else if m < 30 { printf(".") }
            else { printf(" ") }
            x = x + 1
        }
        printf("\n")
        y = y + 1
    }
    0
}
