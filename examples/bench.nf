// Speed benchmark — compute dot product in a loop

extern printf(fmt: string, ...): i32

Vec3 :: {
    x: f64
    y: f64
    z: f64
}

impl Vec3 {
    dot(other: &Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
}

fn main(): i32 {
    a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }
    
    sum := 0.0
    n := 10000000
    
    i := 0
    while i < n {
        sum = sum + a.dot(&b)
        i = i + 1
    }
    
    printf("sum: %f\n", sum)
    0
}
