extern printf(fmt: string, ...): i32

Vec3 :: {
    x: f64
    y: f64
    z: f64
}

impl Vec3 {
    cross(other: &Vec3): Vec3 {
        Vec3 {
            x: y * other.z - z * other.y,
            y: z * other.x - x * other.z,
            z: x * other.y - y * other.x
        }
    }
}

fn main(): i32 {
    a := Vec3 { x: 3.0, y: 4.0, z: 0.0 }
    b := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    c := a.cross(&b)
    printf("cross: (%f, %f, %f)\n", c.x, c.y, c.z)
    0
}
