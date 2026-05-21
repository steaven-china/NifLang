# Niflang — Development Log

## 2026-05-21 — v0.22.2: Readable over "Agent Friendly"

> **勘误**: "Agent Friendly" 这名字大概是凌晨三点神志不清的时候起的，现已改名为 **"Readable"（可读性友好）**。虽然 AI 智能体确实能读我们的 AST JSON，但首先它得是人类能读懂的语言。抱歉，Agent。

## 2026-05-21 (late) — v0.23: Self-hosting tokenizer + nifexec + ELF

### Self-hosting tokenizer 🔥
- **Niflang-written tokenizer compiles and runs**: `examples/self_parser.nif` scans .nif files
- Confirmed: `&&` short-circuits in Niflang (critical for safe tokenization)
- Limitation: no pointer arithmetic → keyword detection needs `nif_substr`

### nifexec — script runner
- `./nifexec foo.nif` auto-runs (like `python foo.py`)
- Auto-detects when invoked as `nifexec` and enters `run` mode
- Shebang support: `#!/usr/bin/env nifexec`

### ELF target
- `--target elf` produces standalone Linux binaries (via as + gcc)
- printf/libc fully working: `Hello from Niflang ELF!`
- pi 100M = 3.1415926436 correct on ELF

### nifmt — code formatter
- Token-based formatter in 60 lines of C
- Proper indentation, handles comments and braces

### Mach-O generator
- `src/elf/macho_gen.c`: minimal Mach-O x86_64 writer
- Untested on real macOS, ready for cross-compilation

### Standard library expansion
- 20 modules: +http, +time, +fmt, +trig, +random, +stats, +set, +sort
- 13 test suites, ~70 assertions, ALL GREEN on IR backend
- New runtime functions: strcat, strfind, substr, dir_list, getenv, getcwd, atoi, atof, time_ms, rand, srand, path_is_dir, path_exists, file_size

### Language features
- `*T` pointer type syntax: `fn sum(arr: *i32, n: i32): i32`
- `spawn`/`sync` keywords (fork-based concurrency) on C backend
- `for i in N` syntax on all backends (C, x64, IR)
- `import std/math` bare-name import (looks up `lib/std/math.nif`)

### IR backend optimizations
- xmm12-15 rotating save stack (no push/pop for float)
- Simple int path (no push/pop for IDENT/INT operands)
- pi 100M: 0.39s (matches x64 backend!)
- Function return type table for float detection

### Bug fixes
- is_prime(4) returned true (fixed by test-driven debugging)
- C backend: missing `for` loop support (fixed)
- AST JSON crash on `extern` declarations (union field overlap)
- Float params received from GP instead of XMM registers
- Stack frame increased from 256→1024 bytes

> **版本号吐槽**: 之前的 v1/v2/v3/v4/v5 这种「版本大跃进」式命名法，现在回头看也像是神志不清的产物。现已改为正经的三段式语义化版本（v0.22.2），**其实只花了一个礼拜（甚至三天）**，但版本号看起来已经像是个十年老项目了。这就是"fake it till you make it"吧。

## 2026-05-20 — The Day We Shipped v5

### Language Design (from conversation)
- Five pillars: Pluggable, Readable, Adhesive, Lang is Lib, Private Runtime
- FOP (Function-Oriented) + POP (Protocol-Oriented)
- TypeScript-flavored syntax, minimal keywords: `fn` `impl` `::` `:=`
- Zero `&` in method calls, auto-reference
- `origin` / `._source` as optional explicit pointer control (later simplified away)

### Parser (C, recursive descent)
- Fixed: top-level assignment bug (stuck-token recovery in parse_block)
- Fixed: two-printf field-access bug (same root cause)
- Fixed: struct literal misidentification (`n {` vs `Vec3 {`)
- Added: `:=` as single token, `::` type syntax, `extern` single-line

### C Backend
- Full System V ABI code generation
- Type inference: struct/int/float/string/pointer
- Auto-& for struct method calls
- Impl field auto-resolution (x → self->x)
- Auto-return last expression
- `--cc gcc|tcc` flag support

### x64 Backend (GAS, Intel syntax)
- 8.5s → 0.64s π (13x improvement over the day)
- Key milestones:
  - SSE float arithmetic (addsd/mulsd/divsd)
  - Push/pop-based expression evaluation (correctness first)
  - cvtsi2sd for int→float conversion (THE critical fix)
  - xorpd for float negation (not neg rax!)
  - GP register caching → removed (flush interaction bug)
  - XMM register caching → removed (clobbered by expression eval)
  - Printf via libc with proper System V ABI (XMM0 for floats, RSI/RDX for ints)
  - `main` entry point → `leave; ret` for CRT compatibility

### Self-Hosting
- Runtime library: `nif_runtime.c` (strings, file I/O, allocator)
- Niflang lexer written IN Niflang (~90 lines)
- Compiled by niflang → C → gcc → binary
- Successfully tokenizes Niflang source files

### Benchmarks (π 100M Leibniz terms)
| Implementation | Time | Notes |
|---------------|------|-------|
| Rust (--release) | 0.12s | LLVM, auto-vectorized |
| C (gcc -O2) | 0.19s | Gold standard |
| Niflang x64 | 0.64s | Hand-written codegen, ~5500 lines |
| C (tcc) | 0.51s | No optimization |
| Hand ASM | 0.73s | Naive register allocation |
| Python | 23.3s | 126x slower |

### Remaining Work
- [ ] x64: register allocation for loop variables (→ 0.2s)
- [ ] x64: loop unrolling + SIMD packetization
- [ ] x64: `break`/`continue` support
- [ ] x64: full struct method call support
- [ ] Runtime: array/slice types, map
- [ ] Standard library
- [ ] LSP server

## 2026-05-20 (late) — v0.6.1: Symbol Table, Recursive Calls, Newton sqrt

### x64 Backend v6.1
- **Symbol table (FnInfo)**: Two-pass codegen. Pass 1 builds function table (name, mangled, is_extern, is_vararg, returns_float). Pass 2 emits code using table lookups.
- **Self-defined function calls**: Newton sqrt with float64 param/return works correctly on x64. Float params via XMM0, float return via XMM0 → RAX.
- **Recursive method calls**: `fib()` on `i32` works correctly (20 deep!). `is_float_expr(EXPR_METHOD)` uses fn_lookup instead of hardcoded `return 1`.
- **Float negation**: Fixed ordering — `movq xmm0, rax` BEFORE `mov rax, mask`.
- **π 100M**: 0.36s (down from 0.64s, 1.8x improvement).

### Known Issues
- **04_iterative_fib**: GP register conflict across loop iterations. Root cause: flush() generates compile-time register save instructions, but registers are reused across iterations. Fix requires callee-save r12-r15 in emit_fn OR liveness-aware register allocation.
- **03_struct.len()**: struct method calling extern `sqrt` returns 0 (field access inside impl broken on x64).

### Examples (x64 pass/fail)
| Example | Status | Notes |
|---------|--------|-------|
| 01_basic | ✅ | Arithmetic |
| 02_pi (10M) | ✅ | Float while loop |
| 03_struct | ⚠️ | dot=32 ✓, len=0 ✗ |
| 04_iterative_fib | ❌ | GP cache conflict |
| 05_recursive_fib | ✅ | Method calls correct |
| 06_newton_sqrt | ✅ | Self-fn + extern sqrt |
| pi (100M) | ✅ | 0.36s |
| self_lexer2 | ✅ | 85 tokens correct |
