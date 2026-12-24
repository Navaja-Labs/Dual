# DUAL — Development Roadmap

This roadmap is ordered by dependency. Milestones are complete only when their acceptance criteria are met and recorded in tests. Dates are intentionally omitted: correctness matters more than artificial deadlines.

## Phase 0 — Project foundation
- [x] Establish project identity and non-negotiable design principles.
- [x] Record the bilingual, single-language requirement.
- [x] Record the C11 and offline-first toolchain constraints.
- [x] Define initial compiler architecture and quality rules.
- [ ] Review and ratify the first formal syntax proposal.

## Phase 1 — Language specification
- [ ] Define lexical rules, UTF-8 and identifier policy.
- [ ] Finalize Spanish/English keyword equivalence table.
- [ ] Finalize block syntax, declarations, expressions, and precedence.
- [ ] Define modules, visibility, and imports.
- [ ] Define type system and conversion rules.
- [ ] Define error handling and cleanup semantics.
- [ ] Define memory ownership, borrowing, and unsafe boundaries.
- [ ] Define concurrency and memory model.
- [ ] Publish conformance examples and negative examples.

## Phase 2 — Compiler foundation
- [ ] C11 project build and test harness.
- [ ] Source manager and structured diagnostics.
- [ ] Lexer and bilingual token normalization.
- [ ] Parser and AST.
- [ ] Name resolution and semantic analysis.
- [ ] Static type checker and inference.
- [ ] Initial typed IR and IR verifier.

## Phase 3 — First native executable
- [ ] Select and document first host target, ABI, and executable format.
- [ ] Implement a minimal but real native code-generation backend.
- [ ] Implement object/executable emission and required linking.
- [ ] Compile and run a minimal DUAL program without GCC/Clang as a backend.
- [ ] Add positive, negative, and integration tests.

## Phase 4 — Core language and runtime
- [ ] Complete core expressions and control flow.
- [ ] Implement memory and resource model.
- [ ] Implement error propagation and cleanup.
- [ ] Implement core runtime facilities.
- [ ] Build the initial standard library.
- [ ] Add generics and aggregate data types.

## Phase 5 — Developer toolchain
- [ ] `dualc check`, `run`, and `build`.
- [ ] Project build files and offline dependency rules.
- [ ] Formatter and source diagnostics.
- [ ] Spanish/English source vocabulary conversion.
- [ ] Test runner and documentation generator.

## Phase 6 — Systems and concurrency
- [ ] Threads, tasks, synchronization, and atomics.
- [ ] C ABI and foreign-function interface.
- [ ] Freestanding compilation mode.
- [ ] Explicit unsafe and low-level operations.
- [ ] Platform interfaces and system APIs.

## Phase 7 — More targets and hardware
- [ ] x86-64 backend and ABI conformance.
- [ ] x86 and AArch64 targets.
- [ ] ARM32 and RISC-V targets.
- [ ] Operating-system-specific executable and ABI support.
- [ ] Embedded, firmware, boot, driver, and kernel integration.
- [ ] Hardware interfaces with target and privilege constraints.

## Phase 8 — Reliability and maturity
- [ ] IR and optimizer correctness tests.
- [ ] Fuzzing and security review.
- [ ] Reproducible offline build verification.
- [ ] Performance benchmarks and published baselines.
- [ ] Complete reference documentation.
- [ ] Compatibility policy and stable language release process.

## Release rule

A milestone is not complete because a directory or command exists. It is complete when the feature has defined semantics, a real implementation, automated tests, documented limitations, and verified offline behavior.
