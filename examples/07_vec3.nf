// Example 07: Struct methods — Vec3 with cross product
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

Vec3 :: { x: f64, y: f64, z: f64 }

impl Vec3 {
    dot(other: Vec3): f64 {
        x*other.x + y*other.y + z*other.z
    }
    cross(other: Vec3): Vec3 {
        Vec3 {
            x: y*other.z - z*other.y,
            y: z*other.x - x*other.z,
            z: x*other.y - y*other.x
        }
    }
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
    norm(): Vec3 {
        l := len()
        Vec3 { x: x/l, y: y/l, z: z/l }
    }
}

fn main(): i32 {
    a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }

    printf("a = (%.1f, %.1f, %.1f)\n", a.x, a.y, a.z)
    printf("b = (%.1f, %.1f, %.1f)\n", b.x, b.y, b.z)
    printf("dot(a,b) = %.1f\n", a.dot(b))
    printf("|a| = %.6f\n", a.len())

    c := a.cross(b)
    printf("a x b = (%.1f, %.1f, %.1f)\n", c.x, c.y, c.z)

    n := a.norm()
    printf("a/|a| = (%.6f, %.6f, %.6f)\n", n.x, n.y, n.z)

    // Verify: normalized vector should have length 1
    printf("|a/|a|| = %.6f\n", n.len())

    0
}
