// A simple Niflang program demonstrating:
// - Functions
// - Structs and methods (FOP)
// - Protocol implementation (POP)
// - External C FFI
// - Type extension (global extensibility)

extern "C" {
    fn printf(fmt: *u8, ...): i32
}

struct Vec3 {
    x: f64
    y: f64
    z: f64
}

// Method on Vec3 (FOP style — function attached to type)
fn (v: &Vec3) length(): f64 {
    let x2 = v.x * v.x
    let y2 = v.y * v.y
    let z2 = v.z * v.z
    return sqrt(x2 + y2 + z2)
}

// Another method
fn (v: &Vec3) dot(other: &Vec3): f64 {
    return v.x * other.x + v.y * other.y + v.z * other.z
}

// Protocol definition
protocol Printable {
    fn print(): void
}

// Implement protocol for Vec3
impl Vec3: Printable {
    fn print(): void {
        printf("Vec3(%f, %f, %f)\n", x, y, z)
    }
}

// Extend i32 with a method (global extensibility!)
extend i32 {
    fn double(): i32 {
        return self * 2
    }
}

// Main entry point
fn main(): i32 {
    let a = Vec3 { x: 1.0, y: 2.0, z: 3.0 }
    let b = Vec3 { x: 4.0, y: 5.0, z: 6.0 }
    
    let d = a.dot(&b)
    printf("dot product: %f\n", d)
    
    let x: i32 = 21
    let doubled = x.double()
    printf("21 doubled = %d\n", doubled)
    
    return 0
}
