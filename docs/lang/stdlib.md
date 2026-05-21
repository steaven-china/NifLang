# Niflang 标准库与运行时

## 运行时库 (lib/nif_runtime.c)

自举所需的 C 运行时函数，编译自举程序时需要链接。

### 字符串操作

| 函数 | 签名 | 说明 |
|------|------|------|
| `nif_print_str` | `(s: string): void` | 打印字符串 |
| `nif_print_int` | `(n: i32): void` | 打印整数 |
| `nif_putchar` | `(c: i32): void` | 打印字符 |
| `nif_str_len` | `(s: string): i32` | 字符串长度 |
| `nif_str_at` | `(s: string, i: i32): i32` | 取第 i 个字符 |
| `nif_str_ncmp` | `(a: string, b: string, n: i32): i32` | 比较前 n 个字符 |
| `nif_read_file` | `(path: string): string` | 读取文件内容 |
| `nif_print_substr` | `(s: string, start: i32, len: i32): void` | 打印子串 |

## 标准库模块

### std/math

数学函数模块：

```nif
import std/math
```

| 函数 | 签名 | 说明 |
|------|------|------|
| `gcd` | `(a: i32, b: i32): i32` | 最大公约数 |
| `lcm` | `(a: i32, b: i32): i32` | 最小公倍数 |
| `factorial` | `(n: i32): i32` | 阶乘 |
| `is_prime` | `(n: i32): i32` | 素数判断 (1=true, 0=false) |
| `pow_i32` | `(base: i32, exp: i32): i32` | 整数幂 |
| `hypot` | `(a: f64, b: f64): f64` | 直角三角形斜边 |

### C 数学库 (extern)

```nif
extern sqrt(x: f64): f64
extern sin(x: f64): f64
extern cos(x: f64): f64
extern pow(x: f64, y: f64): f64
extern fabs(x: f64): f64
extern floor(x: f64): f64
extern ceil(x: f64): f64
extern atan(x: f64): f64
extern exp(x: f64): f64
extern log(x: f64): f64
extern log10(x: f64): f64
```

### C 标准 I/O

```nif
extern printf(fmt: string, ...): i32
extern scanf(fmt: string, ...): i32
extern puts(s: string): i32
extern getchar(): i32
extern putchar(c: i32): i32
extern sprintf(buf: string, fmt: string, ...): i32
```

### C 标准库

```nif
extern malloc(size: u64): *u8
extern free(ptr: *u8): void
extern calloc(n: u64, size: u64): *u8
extern realloc(ptr: *u8, size: u64): *u8
extern memcpy(dst: *u8, src: *u8, n: u64): *u8
extern memmove(dst: *u8, src: *u8, n: u64): *u8
extern memset(ptr: *u8, c: i32, n: u64): *u8
extern strcmp(a: string, b: string): i32
extern strlen(s: string): u64
extern strcpy(dst: string, src: string): string
extern strcat(dst: string, src: string): string
extern atoi(s: string): i32
extern atof(s: string): f64
extern exit(code: i32): void
extern abort(): void
extern rand(): i32
extern srand(seed: u32): void
extern time(t: *u64): u64
extern clock(): u64
```

## C API (bindings/niflang.h)

将 Niflang 编译器嵌入 C/C++ 项目：

```c
#define NIFLANG_IMPL
#include "niflang.h"

NifCompiler *c = nif_new();
NifResult r = nif_compile(c, source, "test.nif");
if (r.success) {
    printf("%s\n", r.output);
}
nif_result_free(&r);
nif_destroy(c);
```

### API 概览

| 函数 | 说明 |
|------|------|
| `nif_new()` | 创建编译器实例 |
| `nif_compile(c, source, filename)` | 编译源码 → C 代码 |
| `nif_compile_file(c, path)` | 编译文件 → C 代码 |
| `nif_ast_json(c, source, filename)` | 解析 → AST JSON |
| `nif_tokens_json(c, source, filename)` | 词法分析 → Token JSON |
| `nif_add_plugin(c, plugin)` | 注册插件 |
| `nif_set_runtime(c, mode)` | 设置运行时模式 |
| `nif_result_free(&r)` | 释放结果 |
| `nif_destroy(c)` | 销毁编译器 |

### 运行时模式

```c
NIF_RUNTIME_NONE     // 无运行时
NIF_RUNTIME_BARE     // _start + 调用约定 (~200 字节)
NIF_RUNTIME_MINIMAL  // + 分配器 + panic (~2KB)
NIF_RUNTIME_IO       // + 打印/读取 (~8KB)
```

## nifexec Runtime（开发中）

Niflang 正在开发独立的 nifexec 运行时，目标：

- 零依赖执行 Niflang 编译产物
- 内置内存管理器
- 标准库预链接
- 更小的二进制体积

当前状态：设计与原型阶段。
