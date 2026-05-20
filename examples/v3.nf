// Niflang v3 — Minimal, TypeScript-flavored, FOP/POP

extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

Vec3 :: {
    x: f64
    y: f64  
    z: f64
}

impl Vec3 {
    length(): f64 {
        sqrt(x * x + y * y + z * z)
    }
    
    dot(other: Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
}

impl i32 {
    double(): i32 { self * 2 }
    is_even(): bool { self % 2 == 0 }
}

fn {
    main(): i32 {
        a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
        b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }
        
        d := a.dot(b)
        printf("dot product: %f\n", d)
        
        x := 21
        printf("21 doubled = %d\n", x.double())
        printf("is 21 even? %d\n", x.is_even())
        
        0
    }
}
