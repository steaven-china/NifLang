# Niflang 外部函数接口 (FFI)

## extern 声明

使用 `extern` 声明外部（C 语言）函数：

```nif
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64
extern malloc(size: u64): *u8
extern free(ptr: *u8): void
```

## 语法

```
extern 函数名(参数1: 类型1, 参数2: 类型2, ...): 返回类型
```

- 参数类型需与 C 函数签名匹配
- 变参函数使用 `...` 标记（如 `printf`）
- 返回 `void` 的 C 函数在 Niflang 中声明为返回 `void`

## 常用 C 库函数

```nif
// 标准 I/O
extern printf(fmt: string, ...): i32
extern scanf(fmt: string, ...): i32
extern puts(s: string): i32
extern getchar(): i32

// 数学
extern sqrt(x: f64): f64
extern sin(x: f64): f64
extern cos(x: f64): f64
extern pow(x: f64, y: f64): f64

// 内存
extern malloc(size: u64): *u8
extern free(ptr: *u8): void
extern memcpy(dst: *u8, src: *u8, n: u64): *u8

// 文件
extern fopen(path: string, mode: string): *u8
extern fclose(fp: *u8): i32
extern fread(buf: *u8, size: u64, n: u64, fp: *u8): u64
extern fwrite(buf: *u8, size: u64, n: u64, fp: *u8): u64
```

## 调用约定

- C 后端：直接生成 C 函数调用，由 gcc/tcc 编译
- x64 后端：遵循 System V AMD64 ABI
  - 整数参数：`RDI`, `RSI`, `RDX`, `RCX`, `R8`, `R9`
  - 浮点参数：`XMM0` - `XMM7`
  - 整数返回：`RAX`
  - 浮点返回：`XMM0`

## 字符串传递

Niflang 的 `string` 类型对应 C 的 `char*`，可直接传递给 C 函数：

```nif
extern printf(fmt: string, ...): i32

fn main(): i32 {
    name := "Niflang"
    printf("Hello, %s!\n", name)
    0
}
```

## 指针类型

```nif
extern malloc(size: u64): *u8
extern free(ptr: *u8): void

fn main(): i32 {
    p := malloc(100)       // p: *u8
    // ...
    free(p)
    0
}
```

## 运行时库 (nif_runtime.c)

自举所需的运行时函数：

```nif
extern nif_print_str(s: string): void
extern nif_print_int(n: i32): void
extern nif_putchar(c: i32): void
extern nif_str_len(s: string): i32
extern nif_str_at(s: string, i: i32): i32
extern nif_str_ncmp(a: string, b: string, n: i32): i32
extern nif_read_file(path: string): string
```

这些函数在 `lib/nif_runtime.c` 中实现，用于自举编译器的标准库部分。

## 完整示例

```nif
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64
extern malloc(size: u64): *u8
extern free(ptr: *u8): void

fn main(): i32 {
    // 数学函数
    x := sqrt(2.0)
    printf("sqrt(2) = %.6f\n", x)
    
    // 内存分配
    p := malloc(64)
    printf("allocated at %p\n", p)
    free(p)
    
    0
}
```

## 注意事项

- 变参函数仅支持 `extern` 声明，Niflang 函数不支持变参
- C 结构体需手动在 Niflang 中重新定义
- 函数指针尚不支持
