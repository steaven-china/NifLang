# Niflang 函数与方法

## 函数定义

```nif
fn add(a: i32, b: i32): i32 {
    a + b                   // 最后表达式自动返回
}
```

### 语法

```
fn 函数名(参数1: 类型1, 参数2: 类型2, ...): 返回类型 {
    函数体
}
```

### 返回值

- 函数体最后一个表达式的值自动作为返回值
- 也可显式使用 `return`：

```nif
fn max(a: i32, b: i32): i32 {
    if a > b { return a }
    b
}
```

### 参数

- 每个参数需显式标注类型
- 目前不支持默认参数
- 支持变参（仅 `extern` 函数）

## 递归函数

```nif
fn fib(n: i32): i32 {
    if n < 2 { n }
    else { fib(n-1) + fib(n-2) }
}
```

递归深度受栈空间限制，实测支持 20+ 层递归调用。

## 方法（impl）

Niflang 通过 `impl` 块为类型添加方法，这是 POP（Protocol-Oriented Programming，协议导向编程）的核心。

### 为结构体添加方法

```nif
Vec3 :: { x: f64, y: f64, z: f64 }

impl Vec3 {
    dot(other: Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
}
```

### 自动传引用

调用结构体方法时，结构体参数自动以指针方式传递：

```nif
a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }

// 编译器自动将 a 传为 &a
d := a.dot(b)           // 等价于 C 的 dot(&a, b)
```

方法体内部，`x` 自动解析为 `self->x`，无需显式写 `self.x`。

### 为内置类型添加方法

```nif
impl i32 {
    double(): i32 { self * 2 }
    fib(): i32 {
        if self < 2 { self }
        else { (self - 1).fib() + (self - 2).fib() }
    }
}

fn main(): i32 {
    x := 21
    y := x.double()         // 42
    z := 35.fib()           // 递归 Fibonacci
    0
}
```

### self 关键字

- 在 `impl` 块中，`self` 指代被调用的实例
- 方法参数中不需要显式声明 `self`，编译器自动注入
- 可直接使用字段名访问 `self` 的字段

### 显式指针参数

```nif
impl Vec3 {
    // 显式要求传入指针
    dot(other: &Vec3): f64 {
        x * other.x + y * other.y + z * other.z
    }
}
```

## 变参函数（extern）

仅 `extern` 声明支持变参：

```nif
extern printf(fmt: string, ...): i32

printf("x=%d y=%f\n", x, y)
```

## 函数调用约定

- C 后端：遵循 System V AMD64 ABI
- x64 后端：整数参数通过 `RDI/RSI/RDX/RCX/R8/R9`，浮点通过 `XMM0-XMM7`
- 返回值：整数在 `RAX`，浮点在 `XMM0`

## 示例

```nif
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

Vec3 :: { x: f64, y: f64, z: f64 }

impl Vec3 {
    dot(other: Vec3): f64 {
        x*other.x + y*other.y + z*other.z
    }
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
    norm(): Vec3 {
        l := len()
        Vec3 { x: x/l, y: y/l, z: z/l }
    }
}

fn fib_loop(n: i32): i32 {
    a := 0; b := 1; i := 0
    while i < n { t := a+b; a = b; b = t; i = i+1 }
    a
}

fn main(): i32 {
    a := Vec3 { x: 3.0, y: 4.0, z: 0.0 }
    n := a.norm()
    printf("|a| = %f, |n| = %f\n", a.len(), n.len())
    printf("fib(40) = %d\n", fib_loop(40))
    0
}
```
