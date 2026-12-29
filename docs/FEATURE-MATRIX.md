# DUAL — Feature and Implementation Status

**Checked against repository source:** 2026-12-23  
**Purpose:** Distinguish implemented behavior from architecture proposals. A design entry is not an implemented feature.

Legend:
- **Implemented (prototype):** present in current source; still subject to hardening.
- **Designed:** documented, not implemented.
- **Planned:** proposed extension not yet specified or implemented.
- **Unverified:** code exists but has not passed the required build/integration tests in this development session.

## 1. What exists right now

| Component / feature | Current state | Evidence / limitation |
|---|---|---|
| Compiler implementation | C source using standard library | `compiler/dualc.c`; monolithic prototype |\n| Source buffer module | Initial standalone C11 module added | `compiler/source.c/.h` validates UTF-8 and maps byte offsets to line/scalar columns; wired into `make test`, but not yet integrated into the compiler or executed in this session |
| CLI | `check`, `run`, `build -o` | `run` executes the bundled VM; `build` writes DUAL bytecode, not C/native code |
| Universal lexical model | Designed | Unicode 17.0 proposal: XID identifiers, NFC, numeric families, operator aliases, whitespace and security policy; implementation pending |
| Formal grammar | Designed | `docs/GRAMMAR.md` defines proposed EBNF and identifies the smaller parser subset; full grammar is not implemented |
| AST parser | Experimental / unverified | `compiler/parser.c/.h` builds a bounded AST for the initial syntax subset; `tests/parser_test.c` added to `make test`; not wired into CLI and not executed in this session |
| Universal semantic dictionary | Designed | `docs/DUAL-UNIVERSAL-SEMANTICS.md`: proposed meaning/rules for characters, literals, keywords, types, operators, control flow, hardware and conformance; not implemented as a complete language |\n| Lexer | Experimental standalone lexer with UTF-8 validation, ASCII identifiers, numeric token forms, strings/chars, comments and longest-match operators | Not integrated with bootstrap compiler; no Unicode identifiers, NFC, or INDENT/DEDENT; requires build/test validation |
| Bilingual keywords | `tarea/task`, `sea/let`, `imprimir/print` | Small initial subset only |
| Parser | Bootstrap parser still emits bytecode directly; separate experimental recursive-descent parser now builds a bounded AST for `task/tarea main()`, `let/sea`, `print/imprimir`, integer expressions and comparisons | New parser is not connected to CLI/VM; no indentation blocks, semantic name/type analysis, or general grammar support; requires build/test validation |
| Types | Signed 64-bit integer values in VM | No static type system or hardware types yet |
| Operators | Arithmetic and comparisons | Runtime overflow and division-by-zero checks; parser/lexer needs further hardening |
| Runtime | Stack-based bytecode VM | Prototype only; fixed-size global arrays |
| Tests | Shell smoke tests for hello, bilingual subset, equality, divide-by-zero | Must be run on supported C11 compilers and expanded |
| Build system | Minimal Makefile | Builds `dualc`; no install/package target |
| Documentation | Core design, syntax subset, architecture, unified architecture | Several advanced constructs remain proposals |

The current prototype is useful as a bootstrap experiment. It is **not yet** the unified compiler described in the architecture document.

## 2. User-requested capabilities: complete status

### Unified bilingual language
| Requirement | State |
|---|---|
| One language and one parser for ES/EN | Designed; parser currently recognizes only three keyword pairs |
| Mix Spanish and English in one file | Partially implemented for the initial subset |
| Software keywords: task/if/else/repeat/while/print/return/or_fail | Designed; only task and print pairs currently work, plus let/sea |
| Indentation-sensitive blocks | Designed; current indentation is ignored |
| Preserve comments and formatting | Line comments are lexed; source-preserving rewrite is not implemented |

### Microcontrollers and firmware
| Requirement | State |
|---|---|
| pin, input/entrada, output/salida | Designed; not implemented |
| on/off, wait/esperar | Designed; not implemented |
| on_change/al_cambiar | Designed; not implemented |
| read_analog/leer_analogico | Designed; not implemented |
| debounce/filtro | Designed; not implemented |
| ESP32, AVR, RP2040 targets | Architecture only; no target backend or HAL |
| Automatic volatile pin/register access | Required by architecture; not implemented |

### Digital circuits / HDL
| Requirement | State |
|---|---|
| circuit/circuito declarations | Designed; not implemented |
| clock/reloj, reset/reiniciar | Designed; not implemented |
| on_rise/al_subir, on_fall/al_bajar | Designed; not implemented |
| Verilog generation | Architecture only; no emitter |
| Cycle simulator and ASCII waveforms | Architecture only; no simulator |

### Types, safety, and memory
| Requirement | State |
|---|---|
| text/text and number/numero | Planned; not implemented |
| bit and bits[N] | Designed; not implemented |
| u8/u16/u32 | Designed; not implemented |
| Strict static type checking | Designed; not implemented |
| Reject dynamic allocation in circuits/hardware profiles | Designed; not implemented |
| Volatile lowering | Designed; not implemented |
| Memory ownership/borrowing/unsafe rules | Not finalized |

### Backends and commands
| Requirement | State |
|---|---|
| `dual run` transpile C11, compile, execute | Not implemented; current VM run is different |
| `dual build --target pc` | Not implemented; current build emits bytecode |
| ESP32/AVR/RP2040 C firmware generation | Not implemented |
| Verilog target | Not implemented |
| `dual sim` | Not implemented |
| `dual swap --to es/en` | Not implemented |
| Multi-backend shared IR | Designed; no AST/TIR yet |

## 3. Immediate engineering sequence

1. Stabilize the bootstrap compiler and add a `dual` executable name while retaining `dualc` compatibility.
2. Replace direct parse-to-bytecode with a real token stream, AST, and source spans.
3. Implement UTF-8-aware source positions and bilingual keyword normalization.
4. Make indentation a real lexical/parser feature, with deterministic diagnostics.
5. Add semantic analysis, symbol scopes, and strict type checking.
6. Define and implement the typed DUAL IR plus verifier.
7. Implement hosted C11 generation and test generated C with a locally installed C11 compiler.
8. Add fixed-width types and freestanding restrictions before embedded lowering.
9. Add target descriptions/HALs and embedded C11 output.
10. Add circuit elaboration, Verilog generation, then deterministic simulation.
11. Add token-span-based `swap` only after lexer trivia/source preservation is reliable.

## 4. Additional capabilities to design and add

These additions support the stated goal of a practical systems language. They are proposals, not promises of immediate implementation.

### Core language
- Strings with explicit encoding, length, and ownership semantics.
- Arrays, slices, tuples, structs, enums, and tagged unions.
- Modules, visibility, package boundaries, and deterministic offline imports.
- Generics/parametric types and compile-time constants.
- Pattern matching and exhaustive-match checking.
- Closures only if their capture and allocation rules can be made explicit.
- Documentation comments and a built-in documentation generator.

### Safety and systems programming
- Explicit ownership/borrowing or another formally specified lifetime model.
- Bounds-checked indexing by default, with narrowly scoped unsafe operations.
- Integer overflow modes and checked conversions specified per type.
- Atomics, memory ordering, critical sections, and interrupt-safe APIs.
- FFI with explicit ABI declarations and safe wrapper boundaries.
- Capability-based access to files, network, devices, privileged instructions, and MMIO.
- No hidden heap allocation in freestanding/circuit profiles.

### Compiler and developer experience
- AST/TIR dumps, structured diagnostics, and machine-readable output.
- Formatter that preserves comments and supports stable formatting.
- Linter, test runner, package manifest, lockfile, and offline vendor directory.
- Reproducible builds, deterministic artifact manifests, and debug/source maps.
- Compile-time evaluation with resource limits.
- Optimizer passes validated against an unoptimized reference execution.
- Fuzzing harnesses for lexer/parser/IR and regression corpus.

### Hardware and circuits
- Explicit pin capabilities, voltage/electrical constraints, pull-ups, and alternate functions.
- Timers, PWM, interrupts, DMA, SPI, I2C, UART, CAN, USB, and watchdog APIs through target descriptions.
- Fixed-capacity buffers and compile-time arrays for embedded work.
- Clock-domain crossing declarations and checks for multi-clock circuits.
- Parameterized modules, reusable components, testbenches, assertions, and waveform export (VCD).
- Four-state simulation (0/1/X/Z) after the two-state model is stable.
- Timing constraints and synthesis reports as external-tool integrations, not hidden compiler behavior.
- FPGA support through documented Verilog/SystemVerilog output boundaries.

## 5. Engineering rules

- Never mark a feature complete because a keyword is recognized.
- Every feature needs grammar, semantics, positive tests, negative tests, and target tests.
- Never claim native executable or firmware output when only source/bytecode was emitted.
- Never claim Verilog is synthesizable until representative output passes a documented synthesis/lint flow.
- The compiler core remains ISO C11 with no third-party dependencies.
- External platform toolchains are optional local tools; the compiler never downloads them.
- Keep the source language unified. Target restrictions belong in semantic analysis and target lowering, not separate language dialects.
