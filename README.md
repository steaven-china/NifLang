# Niflang v0.22.2

**TypeScript feel, C speed.** A statically-typed, function-oriented language that compiles to native code via C, directly to x86_64 assembly, or directly to ELF binaries.

```
fn main(): i32 { 42 }   →   0.36s π(100M)  ·  3 backends  ·  12/12 tests green
```

## Quick Start

```bash
make
./niflang run examples/01_basic.nif              # C backend (gcc)
./niflang run examples/01_basic.nif --cc tcc     # C backend (tcc)
./niflang run examples/01_basic.nif --target x64 # x64 asm direct
./niflang run examples/01_basic.nif --target elf # ELF binary direct (no gcc/as/ld)
```

## Language Syntax

### Variables & Types

```nif
x := 42                    // type inference
y: i32 = 42                // explicit type
z := 3.14                  // float literal → f64
s := "hello"               // string literal
```

Types: `i8 i16 i32 i64 u8 u16 u32 u64 f32 f64 bool string char void`

### Functions

```nif
fn add(a: i32, b: i32): i32 {
    a + b                  // last expression = return
}

fn fib(n: i32): i32 {
    if n < 2 { n }
    else { fib(n-1) + fib(n-2) }
}
```

### Control Flow

```nif
if x > 0 {
    printf("positive\n")
} else {
    printf("not positive\n")
}

while i < n {
    sum = sum + 1.0
    i = i + 1
}

for i in 10 {
    printf("%d ", i)
}
```

### Structs & Methods

```nif
Vec3 :: { x: f64, y: f64, z: f64 }

impl Vec3 {
    dot(other: Vec3): f64 {
        x*other.x + y*other.y + z*other.z    // self implicit
    }
    len(): f64 {
        sqrt(x*x + y*y + z*z)
    }
}

a := Vec3 { x: 1.0, y: 2.0, z: 3.0 }
b := Vec3 { x: 4.0, y: 5.0, z: 6.0 }
d := a.dot(b)              // auto-&, no explicit pointer
```

### Arrays

```nif
arr := [10, 20, 30, 40, 50]
sum := 0
i := 0
while i < 5 { sum = sum + arr[i]; i = i + 1 }
```

### Extern FFI

```nif
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

printf("sqrt(2) = %f\n", sqrt(2.0))
```

### Imports

```nif
import std/math
import std/fs
import std/path
import std/time
```

## Backends

| Backend | Command | π 100M | Notes |
|---------|---------|--------|-------|
| C → gcc | default | 0.19s | Full optimization |
| C → tcc | `--cc tcc` | 0.51s | Fast compile |
| x64 asm | `--target x64` | 0.36s | No C compiler needed |
| ELF direct | `--target elf` | TBD | Zero external deps |

## Tools

### nifexec — Run like a script

```bash
nifexec hello.nif            # Compile + run, auto-detects .nif extension
chmod +x hello.nif           # Shebang: #!/usr/bin/env nifexec
```

### nifmt — Code formatter

```bash
nifmt hello.nif              # Format to stdout
```

## Performance

π 100M Leibniz terms (lower is better):

| Implementation | Time | Ratio |
|---------------|------|-------|
| Rust (--release) | 0.12s | 0.6x |
| C (gcc -O2) | 0.19s | 1.0x |
| **Niflang x64** | **0.36s** | 1.9x |
| C (tcc) | 0.51s | 2.7x |
| Hand ASM | 0.73s | 3.8x |
| Python | 23.3s | 123x |

## Self-Hosting

Niflang compiles a lexer written in Niflang that correctly tokenizes Niflang source:

```bash
./niflang compile examples/self_lexer2.nif -o /tmp/sl.c
gcc -O2 -o /tmp/sl /tmp/sl.c lib/nif_runtime.c
/tmp/sl
# KW  extern
# ID  printf
# OP  (
# ...85 tokens correct
```

## Building

```bash
make                    # Build compiler (requires gcc)
make test               # Run basic tests
./niflang compile <in> -o <out>                # Compile to C
./niflang compile <in> --target x64 -o <out>   # Compile to ASM
./niflang compile <in> --target elf -o <out>   # Compile to ELF binary
./niflang run <in>                             # Compile + run (C backend)
./niflang ast <in> --json                      # Dump AST as JSON
./niflang tokens <in>                          # Dump tokens
```

## Architecture

```
Source (.nif) → Lexer → Parser → AST → [C backend | x64 backend | ELF backend]
                                           ↓              ↓              ↓
                                        C code      x86_64 GAS      ELF binary
                                           ↓              ↓              ↓
                                     gcc / tcc      as + ld        chmod +x
                                           ↓              ↓              ↓
                                        binary        binary        binary
```

The compiler is ~9,200 lines of C with zero external dependencies (except gcc/as/ld for C backend). All backends share the same frontend.

## File Structure

```
niflang/
├── Makefile
├── README.md
├── CHANGELOG.md
├── include/niflang/        # Core headers (AST, lexer, parser, codegen)
├── src/
│   ├── core/               # Arena allocator, string interning, error reporting
│   ├── ast/                # AST construction + JSON serialization
│   ├── frontend/           # Lexer + recursive descent parser
│   ├── codegen/            # C backend + x64 backend + IR backend
│   ├── elf/                # ELF/Mach-O binary generators (zero external deps)
│   ├── lsp/                # LSP server (WIP)
│   ├── tools/              # nifmt code formatter
│   └── main.c              # CLI entry point
├── lib/
│   ├── nif_runtime.c       # Runtime library for self-hosting
│   └── std/                # Standard library (math, fs, path, string, json, ...)
├── examples/               # 23 example programs (01-23)
├── tests/                  # Test suite (array, control, math, fs, path, ...)
└── bindings/
    └── niflang.h           # Single-header C API (Lang is Lib)
```

## Standard Library

| Module | Import | Functions |
|--------|--------|-----------|
| math | `import std/math` | gcd, lcm, factorial, is_prime, pow_i32, hypot |
| fs | `import std/fs` | fs_read, fs_write, fs_exists |
| path | `import std/path` | is_dir, exists, file_size, list_dir |
| env | `import std/env` | getenv, cwd |
| string | `import std/string` | strlen, strcmp, is_alpha, is_digit |
| json | `import std/json` | JSON builder for LSP |
| time | `import std/time` | time_ms, time_sec |
| random | `import std/random` | rand_int, rand_seed, rand_range |
| trig | `import std/trig` | sin, cos, tan, asin, PI, deg2rad |
| sort | `import std/sort` | sort_bubble, sort_is_sorted |
| stats | `import std/stats` | stats_mean, stats_variance, stats_stddev |
| set | `import std/set` | set_has |
| array | `import std/array` | array_sum, array_min, array_max, array_find |
| test | `import std/test` | assert_eq_i32, assert_eq_f64, assert_true |

## Language Design

- **FOP** (Function-Oriented): functions are the primary abstraction
- **POP** (Protocol-Oriented): `impl` blocks for methods on any type
- **Zero-overhead**: all abstractions resolved at compile time
- **Auto-reference**: method calls auto-`&` struct parameters
- **Type inference**: `:=` infers from initializer
- **No GC, no hidden allocation**: explicit memory model
- **Pluggable**: lexer/parser/codegen are swappable
- **Readable**: AST JSON export for tooling, human-readable syntax
- **Lang is Lib**: embeddable single-header C API

## Known Limitations

- Module system: import is text-level inline (no namespaces yet)
- x64 backend: no register allocation (uses push/pop memory)
- ELF backend: minimal, no dynamic linking
- Array type in function params: array as param uses raw pointer
- No closures or lambdas
- No generics/templates

## License

MIT
