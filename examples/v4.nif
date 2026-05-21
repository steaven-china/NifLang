// Niflang v4 — Explicit &+origin, copy-by-default, field-direct-in-impl

extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

// 类型（type alias）
Vec3 :: {
    x: f64
    y: f64
    z: f64
}

// 方法（impl 内字段直接访问，self 隐含）
impl Vec3 {
    length(): f64 {
        sqrt(x * x + y * y + z * z)
    }
    
    // 传引用必须显式 &
    dot(other: &Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
}

// 扩展内置类型
impl i32 {
    double(): i32 { self * 2 }
}

// 函数（fn 可单独用，不需 fn{} 包裹）
fn main(): i32 {
    a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }   // := 拷贝
    b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }
    
    d := a.dot(&b)        // 传引用显式 &
    printf("dot: %f\n", d)
    
    // origin 创建可变引用
    x := 21
    px := origin x         // px 是 &mut i32 指向 x
    printf("orig: %d\n", px._source)    // ._source 解引用
    
    x2 := x.double()
    printf("double: %d\n", x2)
    
    0
}
