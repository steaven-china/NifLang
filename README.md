# Niflang v0.6.1

**TypeScript feel, C speed.** A statically-typed, function-oriented language that compiles to native code via C or directly to x86_64 assembly.

```
fn main(): i32 { 42 }   →   0.64s π(100M)  ·  5 backends  ·  self-hosting
```

## Quick Start

```bash
make
./niflang run examples/01_basic.nif              # C backend (gcc)
./niflang run examples/01_basic.nif --cc tcc     # C backend (tcc)
./niflang run examples/01_basic.nif --target x64 # x64 asm direct
```

## Language Syntax

### Variables & Types

```nf
x := 42                    // type inference
y: i32 = 42                // explicit type
z := 3.14                  // float literal → f64
s := "hello"               // string literal
```

Types: `i8 i16 i32 i64 u8 u16 u32 u64 f32 f64 bool string char void`

### Functions

```nf
fn add(a: i32, b: i32): i32 {
    a + b                  // last expression = return
}

fn fib(n: i32): i32 {
    if n < 2 { n }
    else { fib(n-1) + fib(n-2) }
}
```

### Control Flow

```nf
if x > 0 {
    printf("positive\n")
} else {
    printf("not positive\n")
}

while i < n {
    sum = sum + 1.0
    i = i + 1
}
```

### Structs & Methods

```nf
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

### Extern FFI

```nf
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

printf("sqrt(2) = %f\n", sqrt(2.0))
```

## Backends

| Backend | Command | π 100M | Notes |
|---------|---------|--------|-------|
| C → gcc | default | 0.19s | Full optimization |
| C → tcc | `--cc tcc` | 0.51s | Fast compile |
| x64 asm | `--target x64` | 0.67s | No C compiler needed |

## Performance

π 100M Leibniz terms (lower is better):

| Implementation | Time | Ratio |
|---------------|------|-------|
| Rust (--release) | 0.12s | 0.6x |
| C (gcc -O2) | 0.19s | 1.0x |
| **Niflang x64** | **0.67s** | 3.5x |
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
make test               # Run examples
./niflang compile <in> -o <out>      # Compile to C
./niflang compile <in> --target x64 -o <out>  # Compile to ASM
./niflang run <in>                   # Compile + run (C backend)
./niflang ast <in> --json            # Dump AST as JSON
./niflang tokens <in>                # Dump tokens
```

## Architecture

```
Source (.nif) → Lexer → Parser → AST → [C backend | x64 backend]
                                          ↓              ↓
                                       C code      x86_64 GAS
                                          ↓              ↓
                                    gcc / tcc      as + ld
                                          ↓              ↓
                                       binary        binary
```

The compiler is ~5,500 lines of C with zero external dependencies (except gcc/as/ld for final compilation). Both backends share the same frontend.

## File Structure

```
niflang/
├── Makefile
├── README.md
├── include/niflang/     # Core headers (AST, lexer, parser, codegen)
├── src/
│   ├── core/            # Arena allocator, string interning, error reporting
│   ├── ast/             # AST construction + JSON serialization
│   ├── frontend/        # Lexer + recursive descent parser
│   ├── codegen/         # C backend + x64 backend
│   └── main.c           # CLI entry point
├── lib/
│   └── nif_runtime.c    # Runtime library for self-hosting
├── examples/            # Example programs (01-05)
└── bindings/
    └── niflang.h        # Single-header C API (Lang is Lib)
```

## Language Design

- **FOP** (Function-Oriented): functions are the primary abstraction
- **POP** (Protocol-Oriented): `impl` blocks for methods
- **Zero-overhead**: all abstractions resolved at compile time
- **Auto-reference**: method calls auto-`&` struct parameters
- **Type inference**: `:=` infers from initializer
- **No GC, no hidden allocation**: explicit memory model

## Known Limitations

- No array/slice types yet
- No module system
- x64 backend: no register allocation (uses push/pop memory)
- Self-hosting lexer: `is_alpha` logic needs fix for lowercase

## License

MIT
