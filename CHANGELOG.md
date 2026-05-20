# Niflang — Development Log

## 2026-05-20 — The Day We Shipped v5

### Language Design (from conversation)
- Five pillars: Pluggable, Agent Friendly, Adhesive, Lang is Lib, Private Runtime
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
