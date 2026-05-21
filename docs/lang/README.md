# Niflang 语言文档

> **版本**: v0.6.1  
> **类型**: 静态类型、函数式面向、编译型语言  
> **后端的**: C / x86_64 汇编

Niflang 是一门追求「TypeScript 手感，C 性能」的系统编程语言。

## 快速导航

| 文档 | 内容 |
|------|------|
| [syntax.md](syntax.md) | 词法与语法基础：变量、表达式、运算符、字面量 |
| [types.md](types.md) | 类型系统：标量、复合、指针、类型推导 |
| [functions.md](functions.md) | 函数定义、递归、方法、自动传引用 |
| [structs.md](structs.md) | 结构体定义、impl 块、字段访问 |
| [control-flow.md](control-flow.md) | if/else、while、for、break、continue |
| [arrays.md](arrays.md) | 数组字面量、索引访问、赋值、遍历 |
| [ffi.md](ffi.md) | extern 声明、与 C 互操作、变参函数 |
| [cli.md](cli.md) | 命令行工具、编译后端、AST/Token 导出 |
| [stdlib.md](stdlib.md) | 标准库模块、数学函数、运行时 |
| [philosophy.md](philosophy.md) | 设计哲学：FOP、POP、零开销、自举 |

## 30 秒上手

```nif
// hello.nif
extern printf(fmt: string, ...): i32

fn main(): i32 {
    printf("Hello, Niflang!\n")
    0
}
```

```bash
./niflang run hello.nif
```

## 一句话特性

- **`:=` 类型推导** — 编译器自动推断变量类型
- **`impl` 方法** — 为任意类型添加方法（包括基础类型如 `i32`）
- **自动 `&` 传引用** — 调用方法时结构体自动传指针，无需显式 `&`
- **最后表达式即返回值** — 函数无需 `return`，最后一个表达式自动返回
- **零外部依赖** — 编译器自身约 5500 行 C，零运行时库依赖

## 性能基准 (π 1亿项莱布尼茨级数)

| 实现 | 时间 |
|------|------|
| Rust (--release) | 0.12s |
| C (gcc -O2) | 0.19s |
| Niflang → C (gcc) | 0.19s |
| Niflang → x64 | 0.36s |
| C (tcc) | 0.51s |
| Python | 23.3s |

---

详见各子文档。
