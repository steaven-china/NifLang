# Niflang 命令行工具

## 基本用法

```bash
./niflang <命令> <文件> [选项]
```

## 命令

| 命令 | 说明 |
|------|------|
| `run` | 编译并运行（C 后端） |
| `compile` | 编译为输出文件 |
| `ast` | 输出 AST（抽象语法树） |
| `tokens` | 输出词法 Token |

## run — 编译并运行

```bash
./niflang run hello.nif              # C 后端 (gcc)
./niflang run hello.nif --cc tcc     # C 后端 (tcc，更快编译)
./niflang run hello.nif --target x64 # x64 汇编后端
```

默认使用 gcc 编译生成的 C 代码，然后执行。

## compile — 编译为输出

```bash
# 编译为 C 代码
./niflang compile hello.nif -o hello.c

# 编译为 x64 汇编
./niflang compile hello.nif --target x64 -o hello.s
```

手动编译生成的 C 代码：

```bash
./niflang compile hello.nif -o hello.c
gcc -O2 -o hello hello.c lib/nif_runtime.c
./hello
```

## ast — 导出 AST

```bash
./niflang ast hello.nif --json
```

输出 AST 的 JSON 表示，用于调试和工具集成。

## tokens — 导出 Token

```bash
./niflang tokens hello.nif
```

输出词法分析后的 Token 列表。

## 选项

| 选项 | 说明 |
|------|------|
| `--cc gcc` | 使用 gcc 作为 C 编译器（默认） |
| `--cc tcc` | 使用 tcc 作为 C 编译器 |
| `--target c` | C 后端（默认） |
| `--target x64` | x64 汇编后端 |
| `-o <文件>` | 指定输出文件 |
| `--json` | JSON 格式输出（用于 ast/tokens） |

## 构建编译器

```bash
make                    # 构建 niflang 编译器
cmake . -B build && cmake --build build   # CMake 构建
```

## 运行测试

```bash
make test               # 运行所有示例和测试
```

## 性能测试

```bash
./niflang run examples/pi.nif --target x64   # x64 后端
./niflang run examples/pi.nif --cc tcc       # tcc 后端
./niflang run examples/pi.nif                # gcc 后端
```

## 自举测试

```bash
./niflang compile examples/self_lexer2.nif -o /tmp/sl.c
gcc -O2 -o /tmp/sl /tmp/sl.c lib/nif_runtime.c
/tmp/sl
```

## 项目结构

```
niflang/
├── niflang              # 编译器可执行文件
├── niflang-lsp          # LSP 服务器（开发中）
├── Makefile
├── lib/
│   └── nif_runtime.c    # 运行时库
├── include/niflang/     # 核心头文件
│   ├── core.h           # 内存分配、字符串驻留
│   ├── tok.h            # Token 定义
│   ├── ast.h            # AST 节点
│   ├── lexer.h          # 词法分析器
│   ├── parser.h         # 语法分析器
│   ├── ir.h             # 中间表示
│   └── codegen.h        # 代码生成
├── src/
│   ├── core/            # 核心模块
│   ├── ast/             # AST 构造 + JSON
│   ├── frontend/        # 词法 + 语法分析
│   ├── codegen/         # C 后端 + x64 后端
│   └── main.c           # CLI 入口
├── bindings/
│   └── niflang.h        # 单头文件 C API
├── examples/            # 示例程序 (01-23)
└── tests/               # 测试套件
```

## 完整工作流

```bash
# 1. 编写代码
# hello.nif
# extern printf(fmt: string, ...): i32
# fn main(): i32 { printf("Hello\n"); 0 }

# 2. 编译运行
./niflang run hello.nif

# 3. 查看 AST
./niflang ast hello.nif --json

# 4. 编译为 C
./niflang compile hello.nif -o hello.c

# 5. 手动编译 C
gcc -O2 -o hello hello.c lib/nif_runtime.c

# 6. 运行
./hello
```
