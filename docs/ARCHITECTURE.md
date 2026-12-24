# DUAL — Compiler and Toolchain Architecture

**Status:** Legacy baseline; superseded by [Unified Language and Multi-Backend Architecture](UNIFIED-ARCHITECTURE.md)  
**Implementation language:** ISO C11  
**Compiler:** `dualc`

## 1. Compilation pipeline

The intended pipeline is:

```text
.dual source
    |
    v
Source manager + diagnostics
    |
    v
Lexer (bilingual keyword normalization)
    |
    v
Parser
    |
    v
AST
    |
    v
Name resolution + semantic analysis
    |
    v
Static type checking
    |
    v
Typed intermediate representation (IR)
    |
    v
IR validation + optimization
    |
    v
Target lowering
    |
    v
Native code generation
    |
    v
Object/executable writer + linker
    |
    v
Native program
```

Every stage must have explicit input/output contracts and tests. Errors must stop invalid programs before unsafe code generation.

## 2. Compiler modules

| Module | Responsibility |
|---|---|
| Source manager | Read source, track files and source spans. |
| Diagnostics | Structured errors, warnings, and notes. |
| Lexer | Tokenize UTF-8 source and normalize bilingual aliases. |
| Parser | Build syntax tree and recover from syntax errors. |
| AST | Typed node definitions and ownership rules. |
| Resolver | Resolve names, scopes, imports, and visibility. |
| Semantic analyzer | Validate declarations and language rules. |
| Type checker | Infer and validate static types. |
| IR | Target-independent typed representation. |
| IR verifier | Enforce IR invariants before optimization/codegen. |
| Optimizer | Apply individually testable transformations. |
| Target description | Define architecture, ABI, features, and limits. |
| Backend | Lower IR and emit native machine instructions. |
| Object writer | Emit the selected object/executable format. |
| Linker | Resolve symbols and produce final artifacts. |
| Driver | CLI, build orchestration, and target selection. |

## 3. Repository boundaries

- `compiler/`: compiler implementation and target-independent logic.
- `runtime/`: optional runtime facilities required by language features.
- `standard_library/`: DUAL standard modules.
- `memory/`: allocation and resource-management support.
- `concurrency/`: scheduler and synchronization facilities where required.
- `platform/`: operating-system and ABI interfaces.
- `hardware/`: documented target-specific hardware interfaces.
- `build_system/`: offline project build orchestration.
- `tools/`: formatter, test driver, documentation and translation tools.
- `tests/`: unit, integration, conformance, negative, and target tests.
- `examples/`: runnable, verified DUAL programs.
- `documentation/`: user and contributor documentation.

Directories should be added when they contain real implementation or a clearly scoped specification. Empty scaffolding is not a deliverable.

## 4. IR requirements

The IR must be:
- Independent of source-language spelling, so Spanish and English are semantically identical.
- Typed and verifiable.
- Explicit about control flow.
- Explicit about memory operations and side effects.
- Suitable for optimization without losing safety-relevant information.
- Lowerable to multiple architectures.
- Versioned internally if persisted or cached.

The IR representation will be designed before backend implementation. It must not merely mirror AST syntax.

## 5. Backend strategy

Backends are project-owned and target-specific. Each backend must define:
- Target triple and supported CPU features.
- Data layout and alignment.
- Calling conventions and ABI.
- Register and instruction constraints.
- Object or executable format.
- Relocations and symbol handling.
- Unsupported IR operations and diagnostics.

The first target will be chosen to match the initial development host and enable a small end-to-end executable. Additional targets follow only after backend tests exist.

## 6. Executable and linking strategy

DUAL must not use GCC or Clang as a hidden code-generation backend. The project will own machine-code emission and the final executable/linking path.

A C11 host compiler is required initially to build the compiler itself. That bootstrap compiler is not required to compile or run generated DUAL programs.

The initial target's object format, relocation handling, system ABI, and linking approach must be specified before implementation. System-provided operating-system interfaces may be used where documented; third-party compiler frameworks and runtime libraries are not part of the core toolchain.

## 7. Offline build policy

- All required source and support files are in the repository or explicitly vendored with license and provenance.
- The build must not fetch dependencies.
- Tests must run without Internet access.
- Generated artifacts go into a local build directory.
- Build inputs and compiler flags are documented.
- A clean checkout must be sufficient to build once the documented C11 bootstrap compiler is installed.

## 8. Testing layers

1. Lexer unit tests, including bilingual aliases and malformed UTF-8.
2. Parser tests, including syntax errors and recovery.
3. Semantic and type-checker positive/negative tests.
4. IR verifier tests.
5. Optimizer equivalence tests.
6. Backend instruction and ABI tests.
7. Executable integration tests.
8. Offline clean-build tests.
9. Cross-target conformance tests.
10. Fuzzing and security tests for untrusted source and binary input.

No backend is considered usable based only on emitting bytes; generated programs must be executed or validated against target-specific tests.


> **Architecture authority:** The unified architecture document is now the authoritative design for the single bilingual front end, hosted/embedded C11 backends, Verilog generation, circuit simulation, source-preserving language swap, and the `dual` CLI. This file is retained as historical compiler-pipeline background; resolve conflicts in favor of `UNIFIED-ARCHITECTURE.md`.
