# DUAL — Unified Language and Multi-Backend Architecture

**Status:** Architecture proposal, version 0.2  
**Implementation language:** ISO C11  
**Source:** `.dual`  
**CLI executable:** `dual` (the compiler driver; `dualc` may remain a compatibility alias during transition)  
**Core policy:** one lexer, one parser, one semantic model, multiple verified backends.

This document defines DUAL as a general-purpose language intended for the full range of computing and software development: desktop and mobile applications, web, servers, games, AI, networking, automation, operating systems, drivers, embedded firmware, robotics, digital circuits, and future computing domains. It is a design contract, not a claim that every domain or target is already implemented.

## 1. Non-negotiable architecture

1. Spanish and English are lexical aliases in one language, not dialects or separate parsers.
2. All targets share source loading, lexing, parsing, name resolution, type checking, diagnostics, and a typed intermediate representation (TIR).
3. Target-specific behavior is explicit in the program and target configuration. A backend must never silently reinterpret unsupported behavior.
4. Every supported domain is represented in one language and shared AST/TIR through explicit domain constructs, effects, capabilities, and target profiles; no domain-specific dialects or unrelated frontends.
5. The compiler core is ISO C11 and uses no third-party compiler frameworks or runtime dependencies.
6. Builds and tests must work offline when the required local C11 bootstrap compiler and target toolchains are installed.
7. A feature is implemented only after positive, negative, and target-specific tests pass.

## 2. Unified compilation pipeline

```text
.dual source files
  -> source manager (UTF-8, spans, include/module graph)
  -> lexer (ES/EN alias normalization + indentation tokens)
  -> single parser
  -> AST (general software + systems + web + mobile + game + AI + network + embedded + circuit nodes)
  -> resolver and semantic analysis
  -> strict type/effect/capability checking
  -> typed, target-independent DUAL IR
  -> IR verifier
  -> target lowering
       |-> hosted C11 backend (PC)
       |-> embedded C11 backend (ESP32 / AVR / RP2040)
       |-> synthesizable Verilog backend
       |-> cycle-accurate circuit simulator
       |-> source-preserving language swap (token stream)
  -> artifact writer / optional local toolchain invocation
```

The parser does not fork by target or application domain. It creates domain-tagged nodes; semantic analysis checks whether each node is legal for the selected target. A project may combine compatible application, systems, networking, AI, embedded, and circuit components, while each build selects an entry point and target profile and rejects incompatible dependencies. Interoperability between domains must be explicit and type/effect checked.

## 3. Front end and bilingual vocabulary

### 3.1 Canonical token identity

The lexer maps each spelling to one canonical token kind before parsing. For example, `si` and `if` both become `TOK_IF`; the parser never branches on language. The original spelling and byte span remain attached to the token so diagnostics and `dual swap` can preserve or translate source text.

Keywords are case-sensitive. Keyword matching occurs only for complete identifiers. Strings, comments, and longer identifiers are never translated. A reserved-word table is generated from one checked-in vocabulary definition to prevent lexer, formatter, and swap-tool drift.

### 3.2 Required vocabulary

| Spanish | English | Canonical meaning |
|---|---|---|
| `tarea` | `task` | Function/task declaration |
| `si` | `if` | Conditional |
| `sino` | `else` | Alternative |
| `repetir` | `repeat` | Count/range repetition (exact grammar defined by Core spec) |
| `mientras` | `while` | Conditional loop |
| `imprimir` | `print` | Hosted output operation |
| `devolver` | `return` | Return from function |
| `o_si_falla` | `or_fail` | Explicit failure propagation/handler operator |
| `pin` | `pin` | Hardware pin declaration/reference |
| `entrada` | `input` | Input pin direction |
| `salida` | `output` | Output pin direction |
| `encender` | `on` | Drive/assert logical high |
| `apagar` | `off` | Drive/deassert logical low |
| `esperar` | `wait` | Delay in an embedded execution context |
| `al_cambiar` | `on_change` | Pin-change event |
| `leer_analogico` | `read_analog` | ADC read |
| `filtro` | `debounce` | Input debounce/filter configuration |
| `circuito` | `circuit` | Synthesizable circuit declaration |
| `reloj` | `clock` | Clock signal |
| `reiniciar` | `reset` | Reset signal/semantics |
| `al_subir` | `on_rise` | Rising-edge sequential process |
| `al_bajar` | `on_fall` | Falling-edge sequential process |

The complete vocabulary table is a language-level registry. Additional words such as `sea/let`, `variable/var`, types, visibility, and logical operators remain defined by the core language specification.

### 3.3 Indentation and layout

Indentation is syntax, not formatting decoration. The lexer emits `NEWLINE`, `INDENT`, and `DEDENT` tokens. A block begins after a header ending in a colon; its first nonblank statement establishes the indentation width. Tabs used for indentation are rejected. Blank lines and comment-only lines do not alter the indentation stack. Inconsistent dedents are errors with source locations.

Recommended indentation is four spaces. Newlines inside balanced delimiters do not terminate an expression. The parser consumes layout tokens for every domain, including circuit blocks.

## 4. Unified AST and typed IR

The AST contains ordinary language constructs plus explicit domain nodes:

- Hosted: function, local binding, call, branch, loop, return, error propagation.
- Embedded: pin declaration, digital read/write, ADC read, wait, pin-change handler, debounce configuration.
- Circuit: circuit/module declaration, ports, signals, clock/reset declarations, edge-triggered process, combinational assignment, fixed-width arithmetic.

No backend infers hardware intent from an ordinary software loop. Hardware is declared explicitly using `circuit/circuit` and typed ports/signals.

The TIR is independent of Spanish/English spelling and source formatting. Every value has a type and target-relevant layout. Side effects are explicit: IO, volatile memory, clocked state, allocation, blocking, and failure propagation are represented as effects. Circuit TIR uses explicit bit widths, signedness, clock domains, reset behavior, and combinational/sequential boundaries.

The IR verifier rejects invalid states before any backend runs. Backends consume verified IR, not raw source or untyped AST.

## 5. Type system and memory domains

### 5.1 Required types

| Type | Meaning |
|---|---|
| `texto / text` | UTF-8 text for hosted software |
| `numero / number` | Hosted numeric type; exact representation is target ABI-defined and documented |
| `bit` | One logical bit |
| `bits[N]` | Exactly N bits; N must be a positive compile-time constant supported by the target |
| `u8`, `u16`, `u32` | Unsigned fixed-width integers |

The language may add signed fixed-width integers and wider unsigned types, but their overflow, conversion, alignment, and layout rules must be specified before use. Circuit widths are never inferred from the host machine's `int`.

### 5.2 Domain/effect rules

The checker tracks at least these effects: `Alloc`, `IO`, `VolatileRead`, `VolatileWrite`, `Wait`, `ClockedState`, `Unsafe`, and `Fail`.

- Circuit code is statically bounded and synthesizable. Dynamic allocation, dynamically sized strings, recursion without a proven static bound, unbounded loops, OS calls, and general-purpose runtime facilities are compile-time errors.
- Any build selecting a hardware target applies the target's freestanding restrictions to reachable code. Dynamic allocation is forbidden in circuit regions and in firmware unless a future explicitly specified allocator capability is enabled; the initial embedded profile forbids it.
- `texto/text` is hosted-only unless a future fixed-capacity text type is specified. It is not silently lowered to heap strings on embedded targets.
- `numero/number` is not a hardware-width type. Hardware interfaces must use `bit`, `bits[N]`, and fixed-width integer types.
- Unsafe pointer/register operations require an explicit unsafe boundary and target capability.

### 5.3 Volatile hardware access

Pin and memory-mapped register operations are represented as volatile effects in IR. The embedded C backend emits C11 `volatile` accesses for the corresponding register and pin expressions, including reads and writes; it must not mark unrelated ordinary variables volatile. Register definitions come from a checked-in target description/HAL layer or explicit user declarations with validated address, width, and alignment. Volatile is not a substitute for atomics, memory barriers, or interrupt synchronization.

## 6. Embedded programming model

The embedded domain provides typed pin declarations and operations. Conceptual example (the exact grammar is finalized in the language specification):

```dual
tarea main()
    pin led: salida
    pin boton: entrada filtro 25ms

    al_cambiar(boton)
        si boton = encender
            encender(led)
        sino
            apagar(led)
```

- Pin identifiers are resolved against a target pin map. Unknown pins and unsupported capabilities are errors.
- Direction and electrical capabilities are checked at compile time where target metadata permits.
- `on_change` handlers have a defined execution context and must not block unless the target/runtime explicitly supports it.
- `debounce` is a typed time/filter configuration with documented units and sampling semantics; it is not an untyped magic delay.
- `read_analog` returns a target-described ADC sample type/range. Resolution, reference voltage, and sampling constraints are target metadata.
- `wait` uses explicit duration units and target timer capabilities.
- Interrupt-safe sharing requires atomics or an explicitly defined critical-section primitive.

The first embedded backend should use a small DUAL-owned hardware abstraction layer (HAL) with target-specific pin maps and register descriptions. Vendor SDKs may be used by an external final toolchain if the selected platform requires them, but the DUAL compiler core does not link to them or download them.

## 7. Circuit / HDL model

A `circuit/circuit` declaration describes synthesizable hardware, not a software task. Ports and internal signals have explicit widths. Sequential processes must declare a clock edge and reset behavior. Combinational logic must be complete for every output path; inferred latches are rejected unless a future explicit latch construct is approved.

Conceptual example:

```dual
circuito Contador
    entrada reloj: bit
    entrada reiniciar: bit
    salida valor: bits[8]

    al_subir(reloj)
        si reiniciar = encender
            valor <- bits[8](0)
        sino
            valor <- valor + bits[8](1)
```

The final syntax and reset polarity/synchrony must be explicit in the source; the example illustrates structure only.

The Verilog backend must:
- Emit synthesizable, deterministic Verilog (initial profile: Verilog-2001 subset).
- Preserve exact widths and signedness.
- Separate combinational and edge-triggered logic.
- Emit explicit clock/reset sensitivity and reset behavior.
- Reject unsupported constructs rather than emitting simulation-only or vendor-specific behavior silently.
- Include source-location comments and stable module/port naming.

## 8. Backends and target profiles

| Target | Backend output | Execution/build contract |
|---|---|---|
| `pc` | Portable hosted C11 source | `dual run` invokes a locally installed C11 compiler to build a temporary executable, then runs it; `dual build` emits C11 by default and may optionally invoke the host compiler |
| `esp32` | Freestanding embedded C11 + DUAL HAL bindings | Emits source and build metadata; final firmware link/flash uses a locally installed ESP-IDF/toolchain, never downloaded implicitly |
| `avr` | Freestanding embedded C11 + AVR HAL bindings | Emits source and build metadata; final firmware link uses a locally installed AVR toolchain |
| `rp2040` | Freestanding embedded C11 + RP2040 HAL bindings | Emits source and build metadata; final firmware link uses a locally installed Pico SDK/toolchain |
| `verilog` | Synthesizable `.v` modules | No C compiler required; external synthesis/place-and-route is optional and separate |

Important distinction: generating portable C11 is not the same as producing a native executable or flashed firmware. Toolchain invocation is an explicit driver step and reports the exact missing local tool. The compiler must not claim that firmware was built or flashed when it only emitted C.

The C11 backend is a deliberate portable code-generation route requested for this architecture. It does not change the requirement that the DUAL compiler itself is built in ISO C11 without third-party dependencies. It also does not authorize GCC/Clang as an undisclosed backend: the chosen local C compiler is an explicit target tool used to compile emitted C.

## 8.1 General-purpose domain strategy

DUAL is not defined as a language for only one class of machine. Its long-term scope is general-purpose computing. The following is the intended domain coverage; it is a roadmap taxonomy, not a statement of current support.

| Domain family | Intended applications | Likely implementation boundary |
|---|---|---|
| Desktop and command-line | Native apps, utilities, developer tools | Hosted runtime and native platform integrations |
| Mobile | Android, iOS, and other mobile platforms | Platform ABI, UI bridges, packaging and signing toolchains |
| Web | Frontend, browser execution, WebAssembly, web services | Browser/Wasm and server targets with explicit host APIs |
| Backend and cloud | APIs, databases, workers, distributed services | Hosted native/Wasm runtimes, networking and deployment tooling |
| Games and graphics | Game logic, engines, rendering, audio, physics | Native runtime, graphics/audio APIs and GPU interoperability |
| AI and data | Inference, training integrations, numerical and data pipelines | CPU/GPU/accelerator libraries through defined ABI and runtime interfaces |
| Systems | Operating systems, kernels, drivers, filesystems, runtimes | Freestanding profiles, ABI definitions and privileged capability gates |
| Networking and security | Protocols, clients, servers, diagnostics and security tools | Socket/device APIs, cryptographic primitives and constrained capabilities |
| Embedded and IoT | Firmware, sensors, controllers and connected devices | Freestanding backends, HALs and locally installed vendor toolchains |
| Robotics and automation | Control, motion, sensors and industrial interfaces | Real-time/runtime profiles and device-specific HALs |
| Digital hardware | FPGA logic and digital circuits | Hardware IR, Verilog/SystemVerilog boundaries and simulation |
| Scientific and high-performance computing | Numerical workloads, parallel processing and simulation | Optimized native backends and explicit accelerator interfaces |

A shared language does not mean every construct runs everywhere. A browser UI, kernel interrupt handler, FPGA process, and hosted database service have fundamentally different execution and safety constraints. DUAL must express those differences explicitly and reject unsupported combinations rather than pretending one runtime fits all.

The implementation order is incremental: stabilize the common frontend, type/effect model and IR; deliver a dependable hosted baseline; then add domain profiles and backends one at a time. Platform support is claimed only after conformance tests run on that platform. Interoperability, FFI and external APIs are part of the architecture, but integrations must have documented ownership, error, threading, security and ABI rules.

## 9. CLI contract

The canonical executable is `dual`. During migration, `dualc` may be built as a compatibility alias.

```text
dual check <file.dual>
dual run <file.dual>
dual build <file.dual> --target <pc|esp32|avr|rp2040>
dual build <file.dual> --target verilog
dual sim <file.dual>
dual swap <file.dual> --to <es|en>
```

### Command semantics

- `check`: parse, resolve, type-check, verify and report diagnostics; no output artifact.
- `run`: select the hosted `main`, emit C11 into a secure temporary build directory, invoke the configured local C11 compiler, then execute the result. It refuses embedded-only or circuit-only entry points.
- `build --target pc`: emit portable hosted C11 and a manifest describing compiler options, target assumptions, and required runtime pieces. Optional native linking is a separate explicit mode.
- `build --target esp32|avr|rp2040`: emit freestanding C11, HAL bindings, and build metadata. Invoke a local vendor toolchain only when explicitly requested/configured.
- `build --target verilog`: emit one or more `.v` files and a manifest; reject software-only constructs in the selected circuit.
- `sim`: elaborate a circuit into the simulator's event/cycle model, run a bounded number of cycles (CLI option and source testbench define the bound), and render stable ASCII traces. Example glyphs: `_`, `▁`, `▔`; provide an ASCII-only fallback for terminals without UTF-8. Simulation is not proof of synthesizability.
- `swap`: rewrite only keyword tokens recorded by the lexer. Preserve indentation, line endings, comments, string contents, whitespace, and all non-keyword text byte-for-byte. It must be idempotent; unknown or ambiguous tokens remain unchanged and are reported if relevant.

CLI exit codes are stable and documented: 0 success, 1 source/semantic/build failure, 2 usage error, 3 missing or failed external tool, 4 simulation/runtime failure. The exact mapping may be refined before CLI 1.0 but must be consistent across platforms.

## 10. Circuit simulation and waveforms

The simulator executes a discrete-event model:
1. Initialize declared signals and reset state.
2. Advance the selected clock by half-period steps.
3. Evaluate combinational logic until stable (with a convergence limit).
4. Trigger sequential processes only on declared edges.
5. Apply nonblocking state updates at the defined simulation phase.
6. Record signal values and timestamps.
7. Stop at the requested cycle/time bound or report oscillation/unknown-state errors.

The initial simulator supports 0/1 values. A future four-state logic model (0/1/X/Z) requires explicit specification. Waveform output is a presentation layer over recorded values, not the simulation engine itself. Testbench input syntax and deterministic scheduling are required before claiming cycle-accurate conformance.

## 11. Source translation and source maps

The lexer retains original byte spans and trivia ranges. `dual swap` edits only keyword spans and writes all untouched byte ranges unchanged. It must preserve comments, quoted strings, indentation, CRLF/LF, and trailing whitespace. Translation does not rename user identifiers or translate string literals. A token table test must verify every alias pair in both directions.

Generated C and Verilog include source mapping comments. Diagnostics from generated artifacts should map back to original `.dual` file, line, and column.

## 12. Target descriptions and capability model

Each target has a checked-in, versioned description containing:
- Architecture, ABI, endianness, pointer width, alignment and integer layout.
- Available memory regions and address spaces.
- Pin identifiers, directions, alternate functions and electrical capabilities.
- ADC resolution/range/reference and timer capabilities.
- Register definitions and access width/alignment.
- Interrupt model, clock domains and reset constraints.
- Supported language features and unsupported-feature diagnostics.

Target metadata is data, not scattered `#ifdef` branches. The compiler validates source against the selected target profile before lowering.

## 13. Proposed repository layout

```text
compiler/
  driver/       CLI and command orchestration
  source/       UTF-8 source manager and spans
  lexer/        bilingual vocabulary and indentation
  parser/       one parser and AST construction
  ast/          node definitions and ownership
  sema/         resolver, type/effect/capability checking
  ir/           typed DUAL IR and verifier
  lower/        target-independent lowering
  backend/
    c11/        hosted and freestanding C11 emitters
    verilog/    synthesizable Verilog emitter
    sim/        cycle/event simulator
  support/      diagnostics, arena, vectors, hashing
targets/
  pc/
  esp32/
  avr/
  rp2040/
  verilog/
runtime/
  hosted/
  embedded/
stdlib/
tests/
  lexer/
  parser/
  sema/
  ir/
  backend/
  sim/
  swap/
examples/
docs/
```

This is a destination layout, not a request to create empty directories. Split the current prototype only when each module has a tested responsibility. Keep a simple top-level build system and avoid external build frameworks.

## 14. Missing decisions that must be closed before implementation

The following details are intentionally not guessed:
- Exact grammar for pin declarations, event handlers, circuit ports, combinational assignments, and testbenches.
- Time units, debounce algorithm, and event scheduling guarantees.
- `or_fail` propagation semantics and error/result types.
- `numero/number` representation and conversion rules on hosted targets.
- Signed fixed-width type set and overflow policy for `bits[N]`.
- Reset polarity, synchronous/asynchronous reset semantics, and initialization rules.
- Whether `repetir/repeat` is a count loop, range loop, or block repetition (must be one clearly specified form).
- Exact temporary-directory security and compiler discovery rules for `dual run`.
- Supported Verilog subset and simulator unknown-state model.

These are specification tasks, not implementation details to improvise inside a backend.

## 15. Definition of done

A target is not supported merely because a file is emitted. For each command and target:
1. The grammar and semantics are specified.
2. Positive and negative conformance tests exist.
3. Generated C compiles with the documented local toolchain, or Verilog passes a documented parser/synthesis validation.
4. Embedded pin/register accesses are verified volatile where required.
5. Circuit widths, clock/reset behavior, and waveform traces match reference tests.
6. Offline clean builds pass.
7. Unsupported features fail with actionable diagnostics.
8. Documentation describes exactly what is generated and what external tools remain necessary.
