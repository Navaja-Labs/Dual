# DUAL

**DUAL** is the general-purpose programming language project by **Navaja Labs**.

Its name expresses one of its defining ideas: one language with native Spanish and English vocabulary, one coherent syntax, and one programming model spanning high-level application development and low-level systems programming.

DUAL is being designed to make software development safer, more understandable, portable, efficient, and capable of reaching the hardware when the execution environment grants the required permissions.

> DUAL is an ambitious engineering project. Goals described here are design targets, not claims that unimplemented capabilities already exist.

## Design principles

- **One language:** no separate Simple, Advanced, or Low-Level editions.
- **Native bilingual vocabulary:** Spanish and English keywords can be mixed in the same source file and have identical semantics.
- **One integrated programming model:** high-level abstractions and explicit low-level control coexist.
- **Native compilation:** the compiler will generate native machine code through DUAL-owned backends.
- **Safety by design:** static checking, explicit resource rules, and controlled unsafe operations.
- **Performance:** optimization and predictable low-level facilities without making unsafe behavior the default.
- **Portability:** architecture- and operating-system-specific targets behind defined platform interfaces.
- **Offline-first:** compiler, standard library, build tools, and required development resources must work offline.
- **No third-party runtime/compiler dependencies:** core compiler, runtime, build system, and standard library are implemented in-house using standard C11 for the initial compiler implementation.

## Language identity

- Language: **DUAL**
- Source extension: `.dual`
- Compiler executable: `dualc`
- Initial compiler implementation language: **ISO C11**
- Initial development host: Linux
- Initial bootstrap requirement: a conforming C11 compiler to build `dualc`
- Intended execution model: native executables, with optional runtime support where a feature requires it

Spanish and English are language vocabularies, not separate dialects. For example, `tarea` and `task` denote the same construct; `imprimir` and `print` denote the same operation. The complete reserved-word table will be specified and tested before the parser is considered stable.

## Project status

An initial **DUAL 0.1 compiler implementation** has been added in ISO C11, along with a Makefile, example program, and integration-test script. The intended first subset includes bilingual entry-point and output keywords, integer expressions, local declarations, bytecode generation, and a bundled bytecode VM. The implementation has not yet been built and validated in this repository workflow, so it must not yet be treated as a verified release. It is an early vertical slice—not the complete language and not a native machine-code compiler. See [the initial syntax specification](docs/SYNTAX.md).

Nothing should be described as implemented until it exists, is tested, and has documented behavior.

## Planned development sequence

1. Language goals, terminology, and non-goals.
2. Bilingual lexical and syntax specification.
3. Compiler architecture and intermediate representation.
4. Lexer, parser, syntax tree, and diagnostics.
5. Semantic analysis and static type system.
6. Memory and resource model.
7. Intermediate representation and validation.
8. Native code-generation backend and executable writer/linker.
9. Runtime and core standard library.
10. Concurrency, platform interfaces, and C interoperability.
11. Additional architecture and operating-system targets.
12. Hardware, embedded, firmware, and kernel-facing capabilities.
13. Optimization, security review, conformance tests, and documentation.

Read the [DUAL Core Language Specification](docs/LANGUAGE-SPEC.md) for the central working rules and the [Unified Language and Multi-Backend Architecture](docs/UNIFIED-ARCHITECTURE.md) for the shared ES/EN front end, hosted and embedded C11 targets, Verilog generation, circuit simulation, source-preserving language swap, and `dual` CLI. Also see [design principles](docs/DUAL-DESIGN.md), [initial syntax subset](docs/SYNTAX.md), [compiler architecture history](docs/ARCHITECTURE.md), and [roadmap](docs/ROADMAP.md).

## Build philosophy

The core toolchain must not silently download packages or require a network connection. The initial C11 compiler is a bootstrap tool used to build DUAL's compiler; it is not the backend for DUAL programs. DUAL's own backends and executable-generation pipeline will be developed as project components.

Platform-specific functionality will be exposed through explicit target interfaces. Privileged operations will only be available in execution environments that authorize them; ordinary applications will not receive unrestricted hardware or kernel access.

## Quality rules

- No placeholder implementations presented as finished features.
- No empty functions, fake success paths, or unverified capability claims.
- Every language feature needs a written semantic definition and tests.
- Every backend must validate its target and report unsupported operations clearly.
- Safety-critical behavior must fail explicitly rather than silently falling back to unsafe behavior.
- Changes to syntax or semantics must update the specification and conformance tests.

## Repository

[https://github.com/Navaja-Labs/Dual](https://github.com/Navaja-Labs/Dual)


## Implementation status

See [Feature and Implementation Status](docs/FEATURE-MATRIX.md) · [General-purpose domain scope](docs/DOMAIN-MATRIX.md) for an honest feature-by-feature distinction between implemented prototype behavior, designed capabilities, and future proposals. The current bootstrap compiler can be built as `build/dual`; `build/dualc` remains a temporary compatibility alias. The `dual` executable currently supports only the initial bytecode/VM subset and does **not** yet provide the documented C11, firmware, Verilog, simulation, or source-swap pipelines.


### Language design
- [Formal grammar](docs/GRAMMAR.md) — EBNF grammar, layout rules, expression precedence and parser conformance boundary.
- [Universal character and lexical model](docs/UNIVERSAL-LEXICAL-MODEL.md) — Unicode, identifiers, numbers, symbols and lexical conformance.
- [DUAL Universal Semantics](docs/DUAL-UNIVERSAL-SEMANTICS.md) — semantic dictionary for characters, tokens, numbers, keywords, types, operators, errors and hardware profiles.
