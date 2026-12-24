# DUAL — Language Design Specification

**Status:** Draft 0.1 — foundational design  
**Project:** Navaja Labs  
**Source extension:** `.dual`

This document defines the design constraints that guide DUAL. It is not a claim that the language or compiler already implements these features. Details become stable only after they have been specified precisely and validated through implementation and tests.

## 1. Purpose

DUAL is a general-purpose language intended to support application software, services, games and engines, scientific tools, databases, AI systems, automation, networking, operating-system components, drivers, firmware, embedded systems, and other software that can be expressed for a supported target.

The project aims to reduce recurring costs and failure modes in software development: memory and resource errors, type errors, concurrency hazards, portability friction, dependency sprawl, unclear diagnostics, performance bottlenecks, and the gap between high-level development and hardware-level control.

No language can eliminate every software defect or automatically support every device. DUAL will pursue measurable improvements through explicit semantics, compiler validation, safe defaults, target-specific interfaces, and conformance testing.

## 2. Non-negotiable principles

1. **One language.** There are no separate editions or incompatible dialects for beginner, professional, or systems programming.
2. **Bilingual by design.** Spanish and English spellings for language-defined words map to the same token and semantic operation. They may be mixed in one source file.
3. **One semantic model.** Translation between Spanish and English vocabulary must not change program behavior.
4. **High-level and low-level facilities coexist.** Abstractions must not prevent explicit control where a target and permission model allow it.
5. **Static correctness checks.** Types, scopes, visibility, and other statically decidable constraints are checked before code generation.
6. **Safe defaults with explicit escape hatches.** Unsafe operations are visibly marked, constrained, and validated as far as the target permits.
7. **Native output.** DUAL-owned backends generate target machine code. A host C compiler is permitted only to bootstrap the initial C11 implementation of `dualc`.
8. **Offline operation.** Core development and builds must not require network access or fetch dependencies.
9. **Honest portability.** Each target advertises its actual capabilities; unsupported operations produce actionable diagnostics.
10. **Testable evolution.** Language behavior is defined by specification and conformance tests, not by accidental compiler behavior.

## 3. Bilingual language model

Spanish and English are two lexical vocabularies for one language, not separate language modes.

Examples of intended equivalences:

| Spanish spelling | English spelling | Shared meaning |
|---|---|---|
| `tarea` | `task` | Function/task declaration (exact construct to be finalized) |
| `imprimir` | `print` | Standard output operation |
| `si` | `if` | Conditional |
| `sino` | `else` | Alternative branch |
| `repetir` | `repeat` | Repetition construct |
| `texto` | `text` | Text type |
| `numero` | `number` | Numeric type family (exact numeric types to be finalized) |

The table is an initial vocabulary proposal, not yet the complete reserved-word specification. Each pair must resolve to one internal token. Mixing vocabularies is valid:

```dual
tarea main()
    print("Hola desde DUAL")
```

Identifier names are user-defined and must not be translated automatically. String contents, comments, and identifiers are not language keywords. The compiler's translation/display tool must preserve program meaning and source locations.

### 3.1 Lexical policy to define

The formal lexical specification must settle:
- Unicode and UTF-8 handling, including identifier normalization policy.
- Case sensitivity.
- Keyword aliases and collision rules.
- Numeric literal formats and overflow behavior.
- String and character literal escaping.
- Comments and documentation comments.
- Whitespace, indentation, and line-ending behavior.
- Reserved words and contextual words.

No implementation may guess these rules differently in different compiler stages.

## 4. Syntax direction

The syntax should be readable and consistent for new programmers while supporting explicit declarations and low-level constructs. The early prototype explored indentation-based blocks without braces. This remains a design candidate, not a final commitment. Before freezing syntax, compare readability, parser simplicity, formatting stability, multiline expressions, nested blocks, and error recovery.

The specification must settle:
- Block delimiters and indentation rules.
- Function/task declarations and entry points.
- Variable declarations, mutability, and inference.
- Expression precedence and associativity.
- Control flow and pattern matching.
- Type and aggregate declarations.
- Modules, imports, visibility, and package boundaries.
- Generic declarations and constraints.
- Error propagation and resource cleanup.
- Explicit unsafe regions and target-specific declarations.

A syntax feature is not accepted until Spanish and English spellings are defined together and tested for semantic equivalence.

## 5. Type system

The intended type system is static with local type inference. The design will cover:
- Primitive numeric, boolean, text, and unit types.
- Fixed-width signed and unsigned integers.
- Floating-point types with specified precision.
- Arrays, slices, tuples, structures, and enumerations.
- References, pointers, and optional values.
- Functions and callable values.
- Generic types and constrained polymorphism.
- Mutability, visibility, and type conversions.
- FFI-compatible representations.

Implicit conversions must be limited and documented. Numeric overflow, narrowing, alignment, layout, and ABI behavior must be explicit. The compiler must reject invalid conversions rather than silently reinterpret values.

## 6. Memory and resource safety

The memory model must combine safe automatic resource management with explicit control for systems programming.

The design investigation will evaluate ownership/borrowing and lifetime checking, deterministic destruction, scoped resources, arenas, reference-counted or shared resources where appropriate, and explicit raw pointers inside unsafe regions.

Required goals:
- Prevent use-after-free and double-free in safe code.
- Prevent data races in safe concurrent code.
- Make ownership transfer and aliasing rules understandable.
- Provide explicit allocation failure behavior.
- Avoid hidden unbounded allocations in low-level contexts.
- Permit manual allocation and layout control in explicitly unsafe or privileged contexts.
- Never claim safety for operations the compiler cannot verify.

The final model must be internally coherent; multiple competing memory systems must not be bolted together without defined interactions.

## 7. Errors and diagnostics

The language will distinguish recoverable application errors from programmer errors and target/runtime failures. The specification must define error values/results, propagation, cleanup during failure, panic/abort policy, and behavior in environments without a hosted runtime.

Compiler diagnostics should include:
- File, line, and column.
- Clear explanation of the violated rule.
- Relevant source span.
- A practical correction hint where confidence is high.
- Stable diagnostic identifiers for tooling and tests.

Diagnostics should be available in Spanish and English without changing compiler semantics.

## 8. Concurrency

The concurrency model will define tasks, threads, asynchronous operations, synchronization, atomics, channels or message passing, cancellation, and resource shutdown.

Safe concurrency must prevent data races unless code enters an explicitly unsafe boundary. The memory model and atomic ordering rules must be documented and testable. The language must not promise deterministic scheduling unless a target runtime actually guarantees it.

## 9. Low-level and hardware programming

DUAL will provide explicit facilities for:
- Pointer and address manipulation.
- Specified data layout and alignment.
- Volatile and atomic access.
- Inline or external assembly only under a documented target contract.
- Calling conventions and C interoperability.
- Memory-mapped I/O and platform APIs.
- Interrupt and privileged-context integration where the target environment supports it.

Hardware access is capability- and environment-dependent. Ordinary user applications must not gain arbitrary privileged access. Kernels, drivers, boot code, firmware, and embedded applications may use operations permitted by their execution environment.

## 10. Targets and portability

The planned architecture families include x86, x86-64, ARM32, AArch64, and RISC-V. Support will be progressive and evidenced by tested target triples, ABI definitions, executable formats, and documented limitations.

Operating-system services will be separated behind platform interfaces. A source program is portable only to the extent that it uses portable language features or has implementations for its platform-specific interfaces.

## 11. Compiler and toolchain constraints

- Initial implementation language: ISO C11.
- Core compiler implementation: project-owned code.
- Lexer, parser, semantic analysis, type checker, IR, optimizer, and code generators: implemented in this repository.
- No LLVM, Clang libraries, GCC libraries, Flex, Bison, CMake, Meson, or third-party compiler framework.
- No network downloads during normal build or execution.
- The bootstrap C compiler is a development prerequisite, not a runtime dependency of compiled DUAL programs.
- Native backends and the executable/linking pipeline are project responsibilities.

The exact executable formats and linker strategy will be selected per target and documented before implementation.

## 12. Standard library

The standard library will be developed as part of DUAL and will prioritize a small, dependable core. Planned areas include text, collections, math, files, time, processes, networking, cryptography, synchronization, serialization, operating-system interfaces, and hardware abstractions.

Hosted and freestanding environments must be distinguished. Kernel and firmware programs cannot assume the availability of filesystem, process, network, or hosted runtime facilities.

## 13. Security and quality objectives

DUAL will maintain:
- A threat model for compiler, runtime, package, and generated-code boundaries.
- Fuzz tests for lexer, parser, and binary readers.
- Negative tests for type and safety rules.
- Backend validation and malformed-input tests.
- Reproducible offline builds where feasible.
- Explicit unsafe-code boundaries.
- Dependency and supply-chain minimization.
- Benchmarks against documented baselines.
- Security advisories and a vulnerability-reporting process when the project is ready.

## 14. Acceptance rule

A feature is considered implemented only when:
1. Its semantics are documented.
2. The compiler or tool implements it without placeholder behavior.
3. Positive and negative tests exist.
4. Relevant targets are identified.
5. Failure modes are documented.
6. Offline build and test procedures are verified.

The design is ambitious, but progress will be measured by working, tested capabilities rather than promises.
