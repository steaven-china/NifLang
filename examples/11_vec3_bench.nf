// Example 11: Vector length benchmark — 30M sqrt calls
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

Vec3 :: { x: f64, y: f64, z: f64 }

impl Vec3 {
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
}

fn main(): i32 {
    n := 10000000
    i := 0
    sum: f64 = 0.0
    v := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    
    while i < n {
        v = Vec3 { x: 1.0 + i * 0.0000001, y: 2.0, z: 3.0 }
        sum = sum + v.len()
        i = i + 1
    }
    
    printf("10M vector lengths: sum = %.6f\n", sum)
    0
}
