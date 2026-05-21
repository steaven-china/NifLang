# Niflang v0.24

**Write once, run anywhere.** A statically-typed, function-oriented language
compiling to native code via C, x86_64 assembly, IR, or standalone ELF binaries.

```
fn main(): i32 { 42 }   →   ./a.out  →  exit 42
```

## Quick Start

```bash
# Build (zero dependencies beyond gcc)
make

# Run a program (compile + execute)
./niflang run examples/01_basic.nif

# Compile to standalone ELF
./niflang run examples/pi.nif --target elf

# Script mode (like python)
./nifexec examples/mandelbrot.nif

# Or add a shebang:
echo '#!/usr/bin/env nifexec' > hello.nif
echo 'extern printf(fmt: string, ...): i32' >> hello.nif
echo 'fn main(): i32 { printf("hi\n"); 0 }' >> hello.nif
chmod +x hello.nif && ./hello.nif
```

## Language (90-second tour)

```nf
// Types: i32, f64, string, bool
x := 42
y: f64 = 3.14

// Functions — last expression = return
fn add(a: i32, b: i32): i32 { a + b }

// Control flow
if x > 0 { printf("positive\n") }
while i < n { sum = sum + 1.0; i = i + 1 }
for i in 10 { printf("%d\n", i) }

// Structs + methods
Vec3 :: { x: f64, y: f64, z: f64 }
impl Vec3 {
    dot(other: Vec3): f64 { x*other.x + y*other.y + z*other.z }
    len(): f64 { sqrt(x*x + y*y + z*z) }
}

// Arrays
a := [1, 2, 3]
a[0] = 99
for i in 3 { printf("%d\n", a[i]) }

// Pointer types
fn sum(arr: *i32, n: i32): i32 {
    s := 0; i := 0; while i < n { s = s + arr[i]; i = i + 1 }; s
}

// FFI
extern printf(fmt: string, ...): i32
extern sqrt(x: f64): f64

// Imports
import std/math
printf("gcd=%d\n", gcd(48, 18))
```

## Backends

| Target | Description | π 100M |
|--------|-------------|--------|
| `--target c` | C source (gcc/tcc) | 0.19s |
| `--target x64` | GAS assembly | 0.38s |
| `--target ir` | IR pipeline | 0.39s |
| `--target elf` | Standalone ELF binary | same |
| `--target macho` | macOS Mach-O | — |

## Self-Hosting

Niflang includes a tokenizer written IN Niflang that can tokenize Niflang source files.
It correctly parses its own 300-line source into 1,116 classified tokens.

```bash
./niflang compile examples/self_parser.nif -o /tmp/sp.asm --target ir
as /tmp/sp.asm -o /tmp/sp.o && gcc -o /tmp/sp /tmp/sp.o lib/nif_runtime.c
/tmp/sp  # parses 01_basic.nif → 63 tokens correct
```

## Standard Library (20 modules)

`import std/math` `import std/string` `import std/json` `import std/array`
`import std/fs` `import std/path` `import std/env` `import std/process`
`import std/random` `import std/time` `import std/trig` `import std/set`
`import std/sort` `import std/stats` `import std/http` `import std/fmt`
`import std/os` `import std/test` `import std/thread` `import std/prelude`

## Architecture

```
.nif source → Lexer → Parser → AST
                              ├─ C backend → C → gcc → binary
                              ├─ x64 backend → GAS → as + ld
                              ├─ IR backend → IR → x64
                              └─ ELF wrapper → standalone executable
```

~4,000 lines of C, ~200 lines of Niflang, zero external dependencies (beyond gcc/as).

## Why v0.24?

Niflang was built in a single 29-hour coding session (2026-05-20 12:00 → 05-21 17:00).
Each major breakthrough got a version bump:

```
v0.5   parser works              v0.15  stdlib 20 modules
v0.7   clean codegen             v0.20  ELF standalone binaries
v0.8   arrays + sort + for       v0.21  nifexec script runner
v0.11  IR matches x64 speed      v0.23  self-hosting tokenizer
v0.12  spawn/sync concurrency    v0.24  PUBLIC RELEASE 🚀
```

No monthly cycles. No roadmap meetings. Just continue x 100 times.
Version numbers track breakthroughs, not calendar time.

- **TypeScript feel, C speed** — familiar syntax, native performance
- **No GC, no runtime** — compiles to bare metal or C
- **Self-hosting capable** — tokenizer written in itself
- **Minimal keywords** — fn, impl, if, while, for, break, continue, return, struct, extern, import, spawn, sync
- **Batteries included** — 20 stdlib modules

## Building from source

```bash
git clone https://github.com/steaven-china/niflang.git
cd niflang
make
./niflang run examples/01_basic.nif
```

## License

MIT

### LLM USE WARNING

This project uses some LLM magic to do the coding.

So yeah, feel free to think of it as a little experiment: **just how far can an LLM agent run away in coding?**
