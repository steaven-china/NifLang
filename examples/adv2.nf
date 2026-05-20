extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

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
    l := fib_loop(40)
    printf("fib(40): %d\n", l)
    
    a := Vec3 { x: 3.0, y: 4.0, z: 0.0 }
    b := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    c := a.cross(&b)
    printf("cross: (%f, %f, %f)\n", c.x, c.y, c.z)
    
    n := a.norm()
    printf("norm: (%f, %f, %f)\n", n.x, n.y, n.z)
    0
}
