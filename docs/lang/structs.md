# Niflang 结构体

## 定义结构体

使用 `::` 语法定义结构体类型：

```nif
Vec3 :: { x: f64, y: f64, z: f64 }

Person :: {
    name: string
    age: i32
    score: f64
}
```

> 旧语法 `struct Name { ... }` 已废弃，请使用 `::` 语法。

## 结构体字面量

```nif
a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
p := Person { name: "Alice", age: 30, score: 95.5 }
```

字段按名称赋值，顺序不限（但建议按定义顺序）。

## 字段访问

```nif
a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }

printf("x = %f\n", a.x)
printf("y = %f\n", a.y)

// 嵌套访问（如果字段是结构体）
c := a.cross(b)
printf("cross.x = %f\n", c.x)
```

## 方法（impl 块）

```nif
impl Vec3 {
    // 访问自身字段时不需要 self. 前缀
    dot(other: Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
    
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
    
    // 返回新结构体
    norm(): Vec3 {
        l := len()
        Vec3 { x: x/l, y: y/l, z: z/l }
    }
    
    // 接受指针参数
    cross(other: &Vec3): Vec3 {
        Vec3 {
            x: y * other.z - z * other.y,
            y: z * other.x - x * other.z,
            z: x * other.y - y * other.x
        }
    }
}
```

### 方法中的 self

- `self` 指向当前实例，类型为 `impl` 左侧的类型
- 在方法体中可直接使用字段名（编译器自动解析为 `self->field`）
- 需要显式使用 `self` 时（如 `self * 2`），直接使用 `self` 关键字

### 自动传引用

调用结构体方法时，编译器自动将结构体传为指针：

```nif
a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }

// 编译器自动：a.len() → len(&a)
length := a.len()
```

这避免了不必要的结构体拷贝，同时保持语法简洁。

## 为内置类型实现方法

```nif
impl i32 {
    double(): i32 { self * 2 }
    square(): i32 { self * self }
}

fn main(): i32 {
    x := 5
    y := x.double()         // 10
    z := 7.square()         // 49
    0
}
```

## 结构体作为函数参数和返回值

```nif
fn make_vec3(x: f64, y: f64, z: f64): Vec3 {
    Vec3 { x: x, y: y, z: z }
}

fn scale(v: Vec3, s: f64): Vec3 {
    Vec3 { x: v.x*s, y: v.y*s, z: v.z*s }
}

fn main(): i32 {
    a := make_vec3(1.0, 2.0, 3.0)
    b := scale(a, 2.0)
    printf("b = (%.1f, %.1f, %.1f)\n", b.x, b.y, b.z)
    0
}
```

## 限制

- 当前不支持结构体嵌套定义
- 不支持结构体继承
- 结构体字段不能有自己的默认值（必须在构造时赋值）
- 结构体目前按值返回（C 后端通过复制返回）

## 完整示例

```nif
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
    
    printf("dot(a,b) = %.1f\n", a.dot(b))
    printf("|a| = %.6f\n", a.len())
    
    c := a.cross(b)
    printf("a x b = (%.1f, %.1f, %.1f)\n", c.x, c.y, c.z)
    
    n := a.norm()
    printf("|a/|a|| = %.6f\n", n.len())
    
    0
}
```
