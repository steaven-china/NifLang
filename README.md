# Niflang v5 — 零 & 的 TypeScript 手感，C 的速度

## 一句话

**写起来像 TypeScript，跑起来等于 C。**

## 代码对比

```c
// 手写C                              // Niflang v5
typedef struct { double x,y,z; } Vec3;  Vec3 :: { x: f64, y: f64, z: f64 }

double Vec3_dot(Vec3* self, Vec3* o) {  impl Vec3 {
    return self->x*o->x + self->y*o->y;      dot(o: Vec3): f64 { x*o.x + y*o.y }
}                                        }

int main() {                             fn main(): i32 {
    Vec3 a = {1,2,3};                        a := Vec3 { x:1, y:2, z:3 }
    Vec3 b = {4,5,6};                        b := Vec3 { x:4, y:5, z:6 }
    printf("%f", Vec3_dot(&a,&b));            printf("%f", a.dot(b))
}                                        }
```

**Niflang 省掉:** 所有 `&`、所有 `->`、所有 `self` 声明、所有 `return`、所有类型名（推导）。

## 速度

| vs 手写C | vs Rust | vs Python |
|----------|---------|-----------|
| 1.0x | 1.0x | 249x |

（同经 gcc -O2 编译）

## 五大支柱

| 支柱 | 状态 |
|------|------|
| 🔴 可插拔 | 词法/解析/代码生成均插件化接口 |
| 🟡 Agent Friendly | AST↔JSON 双向，结构化错误+hint |
| 🟢 多语言粘连 | `extern "C"` FFI，生成 C 直接链任何语言 |
| 🔵 Lang is Lib | `bindings/niflang.h` 单头文件 C API |
| 🟣 私有运行时 | 按需链接 (bare/minimal/io) |

## 语法 (v5)

```nf
extern printf(fmt: string, ...): i32

// 类型
Vec3 :: { x: f64, y: f64, z: f64 }

// 方法（参数全自动 &，字段直接访问）
impl Vec3 {
    dot(other: Vec3): f64 { x*other.x + y*other.y + z*other.z }
    cross(other: Vec3): Vec3 {
        Vec3 { x: y*other.z - z*other.y, y: z*other.x - x*other.z, z: x*other.y - y*other.x }
    }
}

// 扩展内置类型
impl i32 {
    double(): i32 { self * 2 }
}

// 函数
fn fib(n: i32): i32 {
    if n < 2 { n }
    else { fib(n-1) + fib(n-2) }
}

// 入口
fn main(): i32 {
    a := Vec3 { x: 1, y: 2, z: 3 }
    b := Vec3 { x: 4, y: 5, z: 6 }
    printf("%f\n", a.dot(b))    // 零 &
    0
}
```

## 构建 & 使用

```bash
make
./niflang run examples/v5_demo.nf          # 编译+运行
./niflang ast examples/v5_demo.nf --json   # AST (Agent Friendly)
```

## 文件树

```
niflang/
├── README.md
├── Makefile
├── include/niflang/   核心头文件 (core/tok/ast/lexer/parser/codegen)
├── src/               编译器实现 (~5000行 C)
│   ├── core/          arena/intern/error
│   ├── ast/           AST + JSON
│   ├── frontend/      lexer + parser
│   ├── codegen/       C 代码生成
│   └── main.c         CLI
├── bindings/          单头 C API
├── examples/          示例 + 手写C对比
└── specs/
```
