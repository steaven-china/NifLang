// Niflang v5 — Structs + methods (auto-&, no explicit pointers)

extern printf(fmt: string, ...): i32

Vec3 :: { x: f64, y: f64, z: f64 }

impl Vec3 {
    dot(other: Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
}

extern sqrt(x: f64): f64

fn main(): i32 {
    a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }
    
    printf("dot = %f\n", a.dot(b))
    printf("len = %f\n", a.len())
    
    0
}
