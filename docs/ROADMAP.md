# DUAL — Development Roadmap

Milestones are completed only when implementation, positive/negative tests, documentation, and offline verification agree. The detailed current-state ledger is [FEATURE-MATRIX.md](FEATURE-MATRIX.md); the authoritative multi-backend design is [UNIFIED-ARCHITECTURE.md](UNIFIED-ARCHITECTURE.md).

## Phase 0 — Project foundation
- [x] Establish project identity and non-negotiable design principles.
- [x] Record the bilingual single-language requirement.
- [x] Record C11 and offline-first constraints.
- [x] Define the unified multi-backend architecture.
- [x] Publish feature-by-feature implementation status.
- [ ] Ratify the core syntax and semantics.

## Phase 1 — Bootstrap compiler stabilization
- [x] Initial C11 compiler prototype.
- [x] Initial bytecode VM and basic arithmetic.
- [x] Initial bilingual aliases for task/let/print.
- [x] Add `dual` executable build name; retain `dualc` compatibility name.
- [ ] Compile with strict C11 flags on at least two compilers.
- [ ] Run and expand regression tests.
- [ ] Fix arithmetic, token-boundary, buffer, and diagnostic edge cases.
- [ ] Define a stable CLI exit-code contract.

## Phase 2 — Real front end
- [ ] Source manager with bounded file loading and source spans.
- [ ] UTF-8 validation and documented identifier policy.
- [ ] Central bilingual keyword registry.
- [ ] Lexer with comments, trivia preservation, and indentation tokens.
- [ ] Parser producing an AST (no code generation during parsing).
- [ ] AST ownership and error recovery.
- [ ] Structured diagnostics with line, column, and source excerpts.
- [ ] Parser tests for malformed indentation, mixed-language files, and errors.

## Phase 3 — Semantic core and IR
- [ ] Nested scopes, name resolution, and duplicate/unknown symbol diagnostics.
- [ ] Static type system and explicit conversion rules.
- [ ] Control flow: if/else, repeat, while, return.
- [ ] Error/result semantics for `or_fail`.
- [ ] Typed target-independent DUAL IR.
- [ ] IR verifier and invariant tests.
- [ ] Effects/capabilities for allocation, IO, volatile, blocking, unsafe, and clocked state.

## Phase 4 — Hosted PC backend
- [ ] Hosted C11 runtime contract.
- [ ] C11 source generation from verified IR.
- [ ] `dual build --target pc` emits C11 and a manifest.
- [ ] `dual run` uses a local C11 compiler to compile and execute generated C.
- [ ] Generated-C tests and source mapping.
- [ ] No implicit download or hidden compiler fallback.

## Phase 5 — Core language and runtime
- [ ] Strings, arrays, structs, enums, and modules.
- [ ] Memory ownership/borrowing and explicit unsafe boundaries.
- [ ] Bounds checking and checked integer conversions.
- [ ] Error propagation and deterministic cleanup.
- [ ] Standard library with offline dependency policy.
- [ ] Generics and compile-time evaluation after core semantics stabilize.

## Phase 6 — Embedded firmware
- [ ] Fixed-width types: bit, bits[N], u8/u16/u32 and conversion rules.
- [ ] Freestanding C11 lowering and no-heap embedded profile.
- [ ] Volatile MMIO/pin access lowering.
- [ ] Target description format and validation.
- [ ] GPIO, debounce, ADC, timers, waits, and event handlers.
- [ ] ESP32, AVR, and RP2040 HAL/target profiles.
- [ ] Emit source/build metadata; invoke only explicitly configured local toolchains.
- [ ] Firmware conformance tests and generated-code inspection.

## Phase 7 — Digital circuits and HDL
- [ ] Final circuit grammar, ports, widths, clock and reset semantics.
- [ ] Circuit-specific static/synthesizability checks.
- [ ] Clocked and combinational IR.
- [ ] Verilog-2001 backend with deterministic output.
- [ ] Circuit testbench language and reference models.
- [ ] Two-state cycle/event simulator.
- [ ] ASCII waveform renderer and UTF-8 fallback.
- [ ] Optional VCD traces and four-state logic in a later milestone.
- [ ] Validate emitted Verilog with an external locally installed HDL tool.

## Phase 8 — Developer toolchain
- [ ] `dual check/run/build/sim/swap` stable CLI.
- [ ] Source-preserving ES/EN swap using lexer spans/trivia.
- [ ] Formatter, linter, AST/TIR dumps, and machine-readable diagnostics.
- [ ] Offline project manifest, lockfile, and local vendor support.
- [ ] Test runner and documentation generator.
- [ ] VS Code extension integrated with the official `dual` executable.

## Phase 9 — Systems, concurrency, and broader platforms
- [ ] Atomics, memory ordering, tasks, and synchronization.
- [ ] Interrupt-safe primitives and critical sections.
- [ ] C ABI and FFI.
- [ ] Capability-checked filesystem, network, process, and device APIs.
- [ ] Native machine-code/object backends and executable formats.
- [ ] x86-64, AArch64, ARM32, and RISC-V target support.
- [ ] OS, kernel, driver, boot, and firmware integration.

## Phase 10 — Reliability and maturity
- [ ] Lexer/parser/IR fuzzing and security review.
- [ ] Reproducible clean offline builds.
- [ ] Differential tests between VM, C11, and simulator where semantics overlap.
- [ ] Optimizer correctness and performance benchmarks.
- [ ] ABI and target conformance suites.
- [ ] Stable language release and compatibility policy.

## Release rule

A keyword, CLI option, directory, generated source file, or design document alone does not constitute feature support. A milestone is complete only when the feature has defined semantics, a real implementation, automated tests, documented limitations, and verified offline behavior.
