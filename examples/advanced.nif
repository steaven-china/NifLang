// Advanced benchmark suite
extern printf(fmt: string, ...): i32

// ========== Test 1: Recursive Fibonacci ==========

impl i32 {
    fib(): i32 {
        if self < 2 {
            self
        } else {
            (self - 1).fib() + (self - 2).fib()
        }
    }
}

// ========== Test 2: Struct-heavy math ==========

Vec3 :: {
    x: f64
    y: f64
    z: f64
}

impl Vec3 {
    dot(other: &Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
    cross(other: &Vec3): Vec3 {
        Vec3 {
            x: y * other.z - z * other.y,
            y: z * other.x - x * other.z,
            z: x * other.y - y * other.x
        }
    }
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
    norm(): Vec3 {
        l := len()
        Vec3 { x: x / l, y: y / l, z: z / l }
    }
}

extern sqrt(x: f64): f64

// ========== Test 3: While loop intensive ==========

fn fib_loop(n: i32): i32 {
    a := 0
    b := 1
    i := 0
    while i < n {
        t := a + b
        a = b
        b = t
        i = i + 1
    }
    a
}

fn main(): i32 {
    printf("=== Niflang Advanced Benchmarks ===\n\n")
    
    // Fib(35) recursive
    r := 35.fib()
    printf("fib(35) recursive: %d\n", r)
    
    // Fib(40) loop  
    l := fib_loop(40)
    printf("fib(40) loop:     %d\n", l)
    
    // Vec3 operations
    a := Vec3 { x: 3.0, y: 4.0, z: 0.0 }
    b := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    
    d := a.dot(&b)
    c := a.cross(&b)
    n := a.norm()
    
    printf("dot:  %f\n", d)
    printf("cross: (%f, %f, %f)\n", c.x, c.y, c.z)
    printf("norm: (%f, %f, %f) len=%f\n", n.x, n.y, n.z, n.len())
    
    // Stress: 5M cross products in loop
    sum := Vec3 { x: 0.0, y: 0.0, z: 0.0 }
    i := 0
    while i < 5000000 {
        sum = sum.cross(&b)
        i = i + 1
    }
    printf("5M cross sum: (%f, %f, %f)\n", sum.x, sum.y, sum.z)
    
    0
}
