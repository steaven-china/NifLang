// Niflang v5 — 全自动指针 & 类型推导

extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

Vec3 :: { x: f64, y: f64, z: f64 }

impl Vec3 {
    dot(other: Vec3): f64 { x*other.x + y*other.y + z*other.z }
}

impl i32 {
    double(): i32 { self * 2 }
}

fn fib_loop(n: i32): i32 {
    a := 0; b := 1; i := 0
    while i < n { t := a+b; a = b; b = t; i = i+1 }
    a
}

fn main(): i32 {
    x := 42
    a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }
    
    printf("v5: %d*2=%d dot=%f fib40=%d\n", x, x.double(), a.dot(b), fib_loop(40))
    0
}
