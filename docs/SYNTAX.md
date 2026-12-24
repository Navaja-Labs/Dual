# DUAL — Initial Syntax Specification

**Version:** 0.1-draft  
**Status:** Initial executable subset; not the complete language.

This document freezes only the syntax implemented by the first compiler milestone. Features not listed here are not yet implemented.

## Source model

- UTF-8 source, case-sensitive identifiers.
- Newlines separate statements.
- Four spaces are the recommended indentation; indentation is currently stylistic and is not yet used for scope validation.
- A source file contains one entry function: `tarea main()` or `task main()`.
- Spanish and English keywords may be mixed freely.
- Comments begin with `//` and continue to the end of the line.

## First supported program

```dual
tarea main()
    sea base := 20
    let extra := 22
    imprimir(base + extra)
```

Equivalent English spelling:

```dual
task main()
    let base := 20
    print(base + 22)
```

## Declarations and expressions

- `sea name := expression` / `let name := expression`: declare an immutable integer local.
- `imprimir(expression)` / `print(expression)`: write an integer followed by a newline.
- Integer literals are decimal, non-negative at the lexical level; unary minus is supported.
- Parentheses group expressions.
- Binary operators: `+`, `-`, `*`, `/`, `%`, `=`, `!=`, `<`, `<=`, `>`, `>=`.
- `=` means equality comparison. It is never assignment.
- `:=` means declaration initialization in this first subset.
- Operator precedence follows conventional arithmetic: unary; multiplication/division/remainder; addition/subtraction; comparisons. Comparisons are non-associative.
- Integer division truncates toward zero. Division or remainder by zero is a runtime error.
- Arithmetic uses signed 64-bit integers. Overflow is a runtime error, never wrapping silently.

## Current restrictions

The initial compiler supports integer expressions and immutable local variables only. It does not yet implement strings, user-defined functions, parameters, mutable variables, conditionals, loops, user-defined types, memory ownership, concurrency, FFI, or native machine-code generation.

The compiler translates valid source into DUAL bytecode and executes it with the bundled VM. This is a real compiler pipeline milestone, but bytecode is an intermediate execution target—not native machine code. Native backends remain a separate roadmap milestone.
