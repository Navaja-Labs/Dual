# DUAL — Core Language Specification

**Specification:** DUAL Core 0.1  
**Status:** Design draft for review; not a stable language release  
**Owner:** Navaja Labs  
**Source extension:** `.dual`  
**Compiler:** `dualc`

This document is the central working specification for the language itself. It turns the existing design principles and prototype syntax into explicit, reviewable rules. A rule marked **specified** is the intended contract for the Core 0.1 design; it is not a claim that the current compiler implements it. A rule marked **proposed** still requires review and conformance tests before it can be frozen.

## 1. Language model

DUAL is one statically typed, general-purpose language with two native keyword vocabularies: Spanish and English. Both vocabularies compile to the same tokens, types, operations, and behavior. A source file may freely mix them.

There are no beginner, professional, advanced, or low-level editions. A program may use high-level abstractions and explicitly controlled low-level facilities in the same language.

The language specification is authoritative. The compiler must not define behavior accidentally: if implementation behavior conflicts with this document, the implementation is wrong or the specification must be deliberately revised.

## 2. Source files and encoding

### 2.1 Encoding

**Specified for Core 0.1:**
- Source files are UTF-8.
- A byte-order mark (BOM) is accepted only at the beginning of a file and is ignored.
- Invalid UTF-8 in source is a compile-time error with a byte offset and best available line/column.
- Line endings LF and CRLF are accepted and treated identically.
- A final newline is optional.

### 2.2 Identifiers

**Specified for the first portable lexical subset:**
- Identifiers are case-sensitive.
- Identifiers use ASCII letters `A-Z`, `a-z`, digits `0-9`, and underscore `_`.
- The first character must be an ASCII letter or underscore.
- An identifier cannot be identical to a reserved keyword in either language vocabulary.
- Unicode is supported in string and comment contents. Unicode identifiers are deferred until DUAL defines normalization and confusable-character rules.

This deliberately narrow first identifier rule keeps behavior deterministic across platforms. It does not limit the language's ability to process Unicode text.

### 2.3 Whitespace and comments

- Spaces and tabs separate tokens.
- Newlines separate statements where the grammar permits a statement boundary.
- The recommended indentation is four spaces.
- Indentation is structurally significant in block syntax. A tab used for indentation is rejected; tabs may still separate tokens on a single line.
- A line comment starts with `//` and continues to the end of the line.
- Nested block comments are not part of Core 0.1. A block-comment form must not be assumed by tools until specified.

## 3. Bilingual vocabulary

Spanish and English spellings are aliases for one reserved token. Aliases may be mixed in a single file.

| Spanish | English | Meaning |
|---|---|---|
| `tarea` | `task` | Function declaration |
| `sea` | `let` | Immutable local declaration |
| `variable` | `var` | Mutable local declaration (planned; not in prototype subset) |
| `si` | `if` | Conditional |
| `sino` | `else` | Alternative branch |
| `mientras` | `while` | Conditional loop |
| `para` | `for` | Iteration loop |
| `en` | `in` | Iteration membership |
| `retornar` | `return` | Return from function |
| `romper` | `break` | Exit nearest loop |
| `continuar` | `continue` | Continue nearest loop |
| `verdadero` | `true` | Boolean true |
| `falso` | `false` | Boolean false |
| `nulo` | `null` | Null/absent value (type rules pending) |
| `y` | `and` | Logical conjunction |
| `o` | `or` | Logical disjunction |
| `no` | `not` | Logical negation |
| `imprimir` | `print` | Standard output operation in the initial library |
| `usar` | `use` | Import/use declaration (module grammar pending) |
| `publico` | `public` | Public visibility |
| `privado` | `private` | Private visibility |
| `estructura` | `struct` | Structure declaration |
| `enumeracion` | `enum` | Enumeration declaration |
| `seguro` | `safe` | Reserved design vocabulary; exact declaration form pending |
| `inseguro` | `unsafe` | Explicit unsafe boundary (exact grammar pending) |

The table is the proposed Core vocabulary. A keyword pair is accepted only if both spellings map to the exact same token and semantic rule. No locale setting may change program behavior. User-defined identifiers are never translated.

## 4. Blocks and statements

**Proposed Core 0.1 block form:** indentation-delimited blocks, with no mandatory braces or end-keyword.

A block begins after a declaration or control-flow header and contains statements indented deeper than that header. The first statement establishes the block indentation level. All statements in the same block must use that same indentation level. A dedent closes the block. Tabs are not valid indentation.

Example:

```dual
tarea main()
    sea total := 20 + 22
    si total = 42
        imprimir(total)
    sino
        imprimir(0)
```

The compiler must diagnose inconsistent indentation instead of silently guessing the intended block. Blank lines and comment-only lines do not establish or change indentation.

A statement normally ends at a newline. A newline inside balanced parentheses or brackets does not end the expression. Semicolon statement separators are not part of the initial syntax.

## 5. Declarations and assignment

### 5.1 Immutable and mutable locals

- `sea nombre := expresion` and `let name := expression` declare an immutable local.
- `variable nombre := expresion` and `var name := expression` are the proposed forms for mutable locals.
- A declaration's initializer is evaluated once.
- A local is visible from the end of its declaration to the end of its containing block.
- Reading a local before initialization is a compile-time error.
- Redeclaring a name in the same scope is an error. Shadowing outer scopes is proposed to be allowed, with diagnostics available to warn about confusing shadowing.

The current executable prototype supports only immutable integer locals. Mutable declarations are a language design rule, not a claim about current compiler support.

### 5.2 Assignment

`=` is equality comparison and is never assignment.

`:=` initializes a declaration. Assignment to an already declared mutable variable uses `<-`:

```dual
variable contador := 0
contador <- contador + 1
```

The distinction is intentional:
- `=` asks whether two values are equal.
- `:=` introduces and initializes a binding.
- `<-` changes the value of an existing mutable binding.

Assignment is an expression only if a later specification explicitly permits it; for Core 0.1 it is a statement and does not produce a value.

## 6. Functions

A function is declared with `tarea` or `task`. The entry function is named `main`.

```dual
tarea sumar(a: entero, b: entero) -> entero
    retornar a + b

task main()
    sea resultado := sumar(20, 22)
    print(resultado)
```

**Proposed rules:**
- Parameters are immutable bindings unless a future parameter mode explicitly says otherwise.
- Parameter and return types are explicit in the first fully typed function subset.
- A function with no return value has type `vacio` / `unit`; whether omission of the return type is allowed is a compiler inference rule to be finalized.
- Returning a value incompatible with the declared return type is a compile-time error.
- Function calls evaluate arguments from left to right.
- Function overloading is deferred; the first stable subset uses one function per name in a scope.

The prototype currently supports only the entry function with no parameters and no user-defined function calls.

## 7. Types

DUAL is intended to be statically typed. Type inference may reduce repetition, but it must not make type behavior ambiguous or target-dependent.

### 7.1 Initial primitive type vocabulary

The following Spanish/English type names are proposed aliases:

| Spanish | English | Intended meaning |
|---|---|---|
| `entero` | `int` | Signed integer; exact width is explicit in fixed-width variants |
| `entero8` | `i8` | Signed 8-bit integer |
| `entero16` | `i16` | Signed 16-bit integer |
| `entero32` | `i32` | Signed 32-bit integer |
| `entero64` | `i64` | Signed 64-bit integer |
| `natural8` | `u8` | Unsigned 8-bit integer |
| `natural16` | `u16` | Unsigned 16-bit integer |
| `natural32` | `u32` | Unsigned 32-bit integer |
| `natural64` | `u64` | Unsigned 64-bit integer |
| `real32` | `f32` | IEEE-754 binary32 where supported |
| `real64` | `f64` | IEEE-754 binary64 where supported |
| `logico` | `bool` | Boolean |
| `texto` | `text` | UTF-8 text value |
| `caracter` | `char` | Unicode scalar value |
| `vacio` | `unit` | No meaningful value |

The exact behavior of unsized integer literals, the default inferred integer type, floating-point edge cases, and target layouts must be specified before type-system conformance is frozen.

### 7.2 Conversion rules

- No implicit narrowing conversion.
- No implicit signed/unsigned conversion when it can change value.
- No implicit integer-to-pointer or pointer-to-integer conversion.
- Explicit conversions must define overflow behavior.
- A conversion that can fail must either be checked or return an explicit result; it must not silently truncate.

## 8. Expressions and operators

### 8.1 Accepted meanings

| Operator | Meaning |
|---|---|
| `+` | Addition |
| `-` | Subtraction; unary negation when used as a prefix |
| `*` | Multiplication |
| `/` | Division |
| `%` | Remainder |
| `=` | Equality |
| `!=` | Inequality |
| `<`, `<=` | Less-than comparisons |
| `>`, `>=` | Greater-than comparisons |
| `<-` | Assignment to an existing mutable variable |
| `and` / `y` | Logical conjunction |
| `or` / `o` | Logical disjunction |
| `not` / `no` | Logical negation |

`-` is subtraction, never division. `/` is division. `=` is equality, never assignment.

### 8.2 Precedence and associativity

From highest to lowest:

| Level | Operators | Associativity |
|---:|---|---|
| 1 | Function call `()`, indexing `[]` | Left-to-right postfix |
| 2 | Unary `-`, `not` / `no` | Right-to-left |
| 3 | `*`, `/`, `%` | Left-to-right |
| 4 | `+`, `-` | Left-to-right |
| 5 | `<`, `<=`, `>`, `>=` | Non-associative |
| 6 | `=`, `!=` | Non-associative |
| 7 | `and` / `y` | Left-to-right, short-circuit |
| 8 | `or` / `o` | Left-to-right, short-circuit |

Parentheses override precedence. Chained comparisons such as `a < b < c` are rejected; write `a < b and b < c`.

### 8.3 Integer arithmetic

For the initial signed 64-bit integer subset:
- Addition, subtraction, multiplication, and unary negation detect overflow.
- Division by zero and remainder by zero are runtime errors.
- The minimum signed integer divided by negative one is overflow.
- Integer division truncates toward zero.
- Remainder follows the dividend's sign, consistent with truncation-toward-zero division.
- Overflow is never silently wrapped in safe code.

## 9. Control flow

The intended Core constructs are:

```dual
si condicion
    hacer_algo()
sino
    hacer_otra_cosa()

mientras condicion
    continuar_trabajo()

para elemento en elementos
    imprimir(elemento)
```

- Conditions must have type `logico` / `bool`; integers are not implicitly truthy or falsy.
- `sino` / `else` is optional and attaches to the nearest unmatched conditional.
- `romper` / `break` and `continuar` / `continue` are valid only inside loops.
- Loop evaluation and iterator behavior must be deterministic according to the iterator contract.
- Pattern matching and labeled control flow are deferred.

## 10. Errors, memory, and safety

The language will distinguish:
1. Compile-time errors: invalid syntax, names, types, visibility, or statically detectable safety violations.
2. Recoverable runtime errors: failures a program may handle, such as I/O errors, allocation failure, or invalid user input.
3. Unrecoverable runtime faults: violations that require process termination or target-specific fault handling.

The final error propagation syntax is not yet frozen. The design must provide deterministic cleanup when a function exits normally or due to an error.

Safe code must prevent use-after-free, double-free, invalid references, and data races to the extent the compiler can prove them. The ownership/borrowing model is still under design and must be selected as one coherent system before implementation. Raw pointers, manual layout, volatile access, privileged operations, and other unverifiable capabilities must be confined to explicit unsafe contexts with target checks.

## 11. Modules and visibility

The intended module system uses explicit imports and explicit public/private visibility. Exact file-to-module mapping, import paths, cyclic dependency policy, package metadata, and visibility defaults remain **proposed** and are not frozen in Core 0.1.

The offline requirement applies to dependency resolution and builds: the compiler must not fetch remote packages implicitly. A future package manager must support local sources and reproducible lock data.

## 12. Concurrency and low-level programming

Concurrency is part of the language design, not an unrelated extension. Before implementation, the specification must define task execution, thread interaction, synchronization, atomics, memory ordering, cancellation, and safe sharing.

Low-level facilities must define pointer provenance, alignment, data layout, calling conventions, volatile semantics, FFI, assembly boundaries, and target privileges. Hardware operations are available only when the selected target and execution environment support them.

These sections are design requirements, not implemented Core 0.1 features.

## 13. Symbolic operators and overloads

The built-in operator meanings and precedence are language-defined and cannot be changed by user code. Operator overloading is deferred until DUAL can specify type constraints, coherence, ambiguity handling, and restrictions on side effects. Assignment, short-circuit logical operators, and control-flow constructs will not be overloadable.

## 14. Compiler conformance requirements

A compiler claiming conformance to a DUAL Core subset must:
- Accept every valid program in that subset.
- Reject invalid programs with a nonzero exit status.
- Preserve Spanish/English alias equivalence.
- Produce stable diagnostics with source locations.
- Detect arithmetic errors defined by the subset.
- Never silently reinterpret an unsupported feature as a different operation.
- Work offline using the documented local toolchain.
- Pass positive, negative, regression, and integration tests for every claimed feature.

The current bytecode VM is an implementation milestone only. It is not the final execution model and does not satisfy the native-backend goal.

## 15. Current implementation boundary

The repository's initial C11 prototype currently targets a much smaller subset: an entry function, immutable integer locals, integer expressions, output, bytecode generation, and an embedded bytecode VM. It does not yet implement this entire specification.

The next implementation work must be driven by this document and its conformance tests. Features should be added in dependency order; unsupported syntax must be rejected clearly rather than partially accepted.

## 16. Open decisions before Core 0.1 can be frozen

1. Confirm indentation-delimited blocks or choose explicit delimiters.
2. Confirm the proposed bilingual keyword table.
3. Finalize the primitive type names and literal inference rules.
4. Select and formally define the memory ownership/borrowing model.
5. Define recoverable error propagation and deterministic cleanup.
6. Define module boundaries, imports, and visibility defaults.
7. Define concurrency and memory ordering.
8. Define the first native target, ABI, object format, and executable strategy.

Until these decisions are reviewed and conformance-tested, this document remains a design draft.


## 15. Unified embedded and circuit language profile (proposed)

This section extends the core vocabulary with embedded-programming and digital-circuit constructs. It is a design proposal; none of these constructs is considered implemented until the compiler and target tests support it. The shared lexer maps every Spanish/English pair to one canonical token before the single parser runs.

| Spanish spelling | English spelling | Canonical construct |
|---|---|---|
| `tarea` | `task` | Function/task |
| `si` | `if` | Conditional |
| `sino` | `else` | Alternative |
| `repetir` | `repeat` | Repetition construct; exact form must be frozen before implementation |
| `mientras` | `while` | Conditional loop |
| `imprimir` | `print` | Hosted output |
| `devolver` | `return` | Return |
| `o_si_falla` | `or_fail` | Failure propagation; exact result/error semantics pending |
| `pin` | `pin` | Pin declaration/reference |
| `entrada` | `input` | Input direction |
| `salida` | `output` | Output direction |
| `encender` | `on` | Logical high/asserted state |
| `apagar` | `off` | Logical low/deasserted state |
| `esperar` | `wait` | Embedded delay |
| `al_cambiar` | `on_change` | Pin-change event |
| `leer_analogico` | `read_analog` | ADC read |
| `filtro` | `debounce` | Debounce/filter configuration |
| `circuito` | `circuit` | Synthesizable circuit declaration |
| `reloj` | `clock` | Clock signal |
| `reiniciar` | `reset` | Reset signal |
| `al_subir` | `on_rise` | Rising-edge process |
| `al_bajar` | `on_fall` | Falling-edge process |

The words `on` and `off` are reserved keywords in the English vocabulary. They are not ordinary identifiers. Pin state and direction are typed values/constructs, not arbitrary strings.

### 15.1 Hardware-safe types

The proposed hardware profile adds:
- `bit`: one logical bit.
- `bits[N]`: an exact-width bit vector; `N` is a positive compile-time constant.
- `u8`, `u16`, `u32`: unsigned integers with exactly the named width.
- `texto/text` and `numero/number`: hosted-software types, not implicit hardware storage types.

The exact maximum supported `N`, signed fixed-width types, bit-vector arithmetic, overflow behavior, slicing, concatenation, and conversion rules remain to be specified. A backend must never silently truncate or widen a hardware value.

### 15.2 Execution domains and restrictions

DUAL has one source language and three explicit execution domains: hosted software, embedded firmware, and synthesizable circuits. The type/effect checker identifies allocation, IO, volatile access, blocking, clocked state, unsafe operations, and failure propagation.

Dynamic allocation and dynamically sized strings are forbidden in circuit declarations and in the initial freestanding embedded profile. Circuit code must have statically bounded storage and execution. Hosted-only operations such as general console output, filesystem access, and process creation are rejected in firmware/circuit code unless a target-specific interface is explicitly defined.

Pin and memory-mapped register reads/writes are volatile effects. The embedded C backend must emit C11 `volatile` accesses for the exact hardware access expressions. This requirement does not replace atomic operations, memory barriers, or interrupt synchronization.

### 15.3 Layout, parsing, and target selection

All three domains use the same indentation-sensitive lexer and parser. The lexer emits layout tokens and preserves original source spans and trivia. The AST distinguishes ordinary functions, embedded pin/event constructs, and circuit/clocked-process constructs. Semantic analysis and target lowering—not separate parsers—enforce domain restrictions.

A target build selects `pc`, `esp32`, `avr`, `rp2040`, or `verilog`. Unsupported constructs are compile-time errors. A mixed source file is permitted, but only code reachable from the selected entry/domain is lowered; cross-domain calls require an explicitly defined interface and cannot be inferred.

See [UNIFIED-ARCHITECTURE.md](UNIFIED-ARCHITECTURE.md) for the complete pipeline, target profiles, CLI contract, simulator model, source-preserving `swap`, and outstanding design decisions.


For the comprehensive proposed character, identifier, numeric literal and operator model, see [Universal Character and Lexical Model](UNIVERSAL-LEXICAL-MODEL.md). This proposal does not override the current implementation boundary.


## Companion semantic dictionary

The [DUAL Universal Semantics](DUAL-UNIVERSAL-SEMANTICS.md) document expands the lexical and language model into a semantic inventory of character categories, literals, bilingual keywords, types, operators, punctuation, hardware constructs, error rules, and conformance levels. It is a design draft: proposed rules are not claims of compiler support, and unresolved decisions remain explicitly listed.


## Formal grammar

The formal EBNF and the exact boundary between the proposed complete surface grammar and the experimental parser subset are maintained in [GRAMMAR.md](GRAMMAR.md). The current recursive-descent parser is an independent AST-building milestone and is not yet connected to the bootstrap CLI.
