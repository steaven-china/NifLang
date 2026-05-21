# Niflang 设计哲学

## 五柱设计

Niflang 的设计围绕五个核心支柱：

### 1. Pluggable（可插拔）

编译器的每个阶段都可替换：
- 词法分析器可自定义
- 解析器可扩展
- 代码生成后端可替换（C / x64 / ELF / IR）
- 通过 `nif_add_plugin()` API 注册插件

### 2. Readable（可读性友好）

- 编译器输出结构化的 AST JSON 和 Token JSON
- 单头文件 C API，易于嵌入其他系统
- 清晰的错误信息，便于自动化处理

### 3. Adhesive（粘合剂）

- 与 C 生态无缝互操作
- `extern` 直接调用 C 库
- 编译为 C 代码，可嵌入任何 C 项目
- "Lang is Lib" — 语言即库

### 4. Lang is Lib（语言即库）

- 编译器本身就是库（`bindings/niflang.h`）
- 单头文件嵌入，无需复杂构建
- 可在任何 C/C++ 项目中调用 Niflang 编译器

```c
#define NIFLANG_IMPL
#include "niflang.h"

NifCompiler *c = nif_new();
NifResult r = nif_compile(c, "fn main(): i32 { 42 }", "test.nif");
```

### 5. Private Runtime（私有运行时）

- 运行时按需链接，非强制
- 四个级别：NONE / BARE / MINIMAL / IO
- 最小可执行体仅 ~200 字节

## 编程范式

### FOP（Function-Oriented Programming，函数导向）

- 函数是首要抽象
- 无类、无继承
- 通过函数组合实现逻辑复用

```nif
fn fib(n: i32): i32 {
    if n < 2 { n }
    else { fib(n-1) + fib(n-2) }
}
```

### POP（Protocol-Oriented Programming，协议导向）

- 通过 `impl` 为类型添加行为
- 不修改类型定义即可扩展功能
- 支持为内置类型（如 `i32`）添加方法

```nif
impl i32 {
    double(): i32 { self * 2 }
}

x := 21
y := x.double()     // 42
```

## 核心设计决策

### 类型推导

```nif
x := 42        // 无需写 : i32
```

减少样板代码，保持类型安全。

### 自动传引用

```nif
a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
a.len()         // 自动传 &a，无需显式写 &
```

隐藏指针细节，保持 C 级性能。

### 最后表达式即返回值

```nif
fn add(a: i32, b: i32): i32 {
    a + b       // 自动返回 a+b
}
```

减少 `return` 关键字，代码更简洁。

### 零隐藏分配

- 无垃圾回收器
- 无隐式堆分配
- 内存行为可预测，适合系统编程

### 零外部依赖

- 编译器自身 ~9200 行 C
- 仅依赖 gcc/as/ld 进行最终链接（C 后端）
- ELF 后端完全零依赖
- 前端后端共享同一套 AST

## 性能哲学

- **零开销抽象**：所有高级特性在编译期消解
- **手动优化路径**：x64 后端手写代码生成，精确控制指令
- **后端的可替换性**：C 后端求稳，x64 后端求极限，ELF 后端求零依赖

## 自举路线

Niflang 的最终目标是完全自举：

1. ✅ C 语言编写编译器 v0.1
2. ✅ x64 后端代码生成
3. ✅ ELF 直接二进制生成
4. ✅ 用 Niflang 编写词法分析器
5. ✅ 用 Niflang 编写解析器（v0.21）
6. ✅ 标准库（math, fs, path, string, json, time, random, trig）
7. ✅ 测试框架（12/12 tests green）
8. ✅ 代码格式化器（nifmt）
9. 🔄 用 Niflang 编写完整编译器（进行中）
10. ⏳ 编译器编译自身

当前状态：
- Niflang 可编译约 105 行的自举词法分析器，正确 tokenize Niflang 源码
- Niflang 可解析自身语法（自举解析器 POC）
- 12/12 测试通过
- ELF 后端可直接生成无依赖的可执行文件

## 工具生态

| 工具 | 状态 | 说明 |
|------|------|------|
| niflang | ✅ | 编译器 |
| nifexec | ✅ | 脚本式运行 |
| nifmt | ✅ | 代码格式化 |
| niflang-lsp | 🔄 | LSP 服务器 |
| nifpkg | ⏳ | 包管理器（计划中） |

## 与类似语言的对比

| 特性 | Niflang | C | Rust | Go | Zig |
|------|---------|---|------|-----|-----|
| 类型推导 | ✅ | ❌ | ✅ | ✅ | ✅ |
| 手动内存 | ✅ | ✅ | ✅(所有权) | ❌(GC) | ✅ |
| 方法系统 | impl | struct+fn | impl | method | 无 |
| 编译目标 | C / x64 / ELF | 机器码 | LLVM | 机器码 | LLVM |
| 依赖数量 | 0 | 0 | 大 | 中 | 小 |
| 代码行数 | ~9.2K | N/A | ~30万 | ~20万 | ~10万 |
| ELF 直接生成 | ✅ | ❌ | ❌ | ❌ | ❌ |
| 自举 | 进行中 | ✅ | ✅ | ✅ | ✅ |

## 设计格言

> "TypeScript feel, C speed."

> "Less ceremony, more performance."

> "Lang is Lib."

> "Zero dependency, zero overhead."
