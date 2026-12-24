# DUAL — General-Purpose Domain Coverage

**Status:** Long-term product scope and engineering map  
**Important:** This document describes intended coverage, not implemented platform support.

## Product goal

DUAL is intended to be a general-purpose programming language for the broad spectrum of computing. It must not be architecturally restricted to desktop software, microcontrollers, or digital circuits. It should be possible to grow the language into each domain through one coherent core, shared frontend, semantic model, typed intermediate representation, standard library, and verified target integrations.

The language remains one language:
- Spanish and English are equivalent keyword spellings in the same source file.
- Every domain uses the same source model, lexer, parser, resolver, type checker, diagnostics, and IR.
- Domain-specific features are explicit constructs or APIs with defined semantics.
- Target profiles define available facilities, ABI, memory model, capabilities, and restrictions.
- Backends reject unsupported operations; they never silently fake support.

## Intended domain coverage

| Area | Intended scope |
|---|---|
| Desktop | Native applications, GUI programs, command-line tools, utilities |
| Mobile | Mobile applications and platform integrations |
| Web | Browser applications, WebAssembly, web APIs and services |
| Backend/cloud | Servers, APIs, workers, distributed services and cloud-native software |
| Databases/data | Data processing, storage integrations, query clients and pipelines |
| Games | Game logic, engines, rendering, audio, physics and tooling |
| AI | Model inference integrations, numerical computing, data pipelines and accelerator interfaces |
| Systems | Operating systems, kernels, drivers, filesystems, runtimes and system utilities |
| Networking | Protocol implementations, clients, servers, network services and diagnostics |
| Security | Defensive security tools, cryptographic APIs, sandboxing and capability controls |
| Embedded/IoT | Firmware, sensors, controllers, connected devices and real-time systems |
| Robotics | Device control, motion, sensor fusion and automation |
| Electronics | Digital logic, FPGA-oriented designs, circuit simulation and hardware interfaces |
| Scientific/HPC | Numerical software, parallel computing and high-performance workloads |
| Interoperability | FFI, stable ABIs, C libraries, platform APIs and other language runtimes |

This list is intentionally extensible. New computing domains should be evaluated against the same principles rather than excluded because they were not in the first implementation.

## Architectural requirements

1. **One language, not a collection of dialects.** Domain syntax must feed the same frontend and semantic pipeline.
2. **Shared typed IR.** The IR must represent data layout, control flow, effects, memory access, concurrency, errors, and target-relevant operations without erasing essential domain semantics.
3. **Explicit execution profiles.** Hosted, freestanding, real-time, browser, accelerator, and hardware profiles may impose different restrictions.
4. **Capability-aware APIs.** Access to files, network, devices, processes, privileged instructions, GPU resources, and memory-mapped I/O must be explicit and checkable.
5. **Interoperability by contract.** ABI, calling convention, ownership, lifetime, error propagation, threading and data layout must be specified at boundaries.
6. **No fake portability.** Source that depends on unavailable OS, runtime, device, or accelerator facilities must fail clearly for that target.
7. **Offline-first toolchain.** The compiler core, standard library and project build must work offline. Optional platform SDKs/toolchains must be installed locally and detected without automatic downloads.
8. **Evidence-based support.** A domain is supported only when its grammar/API, runtime or backend, positive and negative tests, target validation, and documentation are complete.

## Suggested delivery sequence

- **Foundation:** source manager, bilingual lexer, indentation-aware parser, AST, diagnostics and semantic analysis.
- **Common core:** type system, modules, errors, memory model, effects/capabilities, typed IR and verifier.
- **Hosted baseline:** reliable executable programs, standard library, native build/run workflow and debugging/source maps.
- **Interoperability:** stable FFI/ABI boundaries and bindings to platform libraries.
- **Application profiles:** desktop, CLI, web/Wasm, server and mobile integrations.
- **Performance profiles:** games/graphics, numerical computing, parallel workloads and AI/accelerator integration.
- **Systems profiles:** OS interfaces, processes, drivers, networking and security boundaries.
- **Device profiles:** embedded firmware, robotics, real-time execution and hardware abstraction.
- **Digital hardware:** circuit IR, Verilog generation, simulation, testbenches and synthesis validation.

The order can change when a concrete use case justifies it, but the common frontend and semantic guarantees must not fragment.

## What this goal does not claim

DUAL does not currently support every domain in this table. A language cannot make all operating systems, devices, GPUs, browsers, ABIs, or vendor SDKs identical. The goal is broad expressiveness and carefully engineered portability—not a false promise that every program runs unchanged on every machine.
