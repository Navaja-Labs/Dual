# DUAL — Symbol and Operator Design (Draft)

**Status:** Proposal for language-design review; not frozen.

DUAL will support a rich symbolic vocabulary in addition to Spanish and English keywords. Symbols are part of the language grammar and must have consistent, documented meanings. They must not be treated as arbitrary decoration or allowed to create ambiguous parses.

## 1. Goals

- Make common expressions concise.
- Allow symbolic operators to work with numbers and, where explicitly defined, user-defined types and callable values.
- Keep Spanish and English programs semantically identical.
- Permit users to define additional operators only through a controlled, statically checked mechanism.
- Keep parsing predictable and diagnostics clear.
- Reserve punctuation needed by declarations, grouping, indexing, attributes, directives, strings, and type syntax.

## 2. Proposed symbolic vocabulary

The following table is a starting proposal. Final precedence, associativity, overload rules, and some meanings require approval before the lexer/parser grammar is frozen.

| Symbol(s) | Proposed role | Notes |
|---|---|---|
| `+` | Addition / combine | Numeric addition; potentially defined for compatible user types. |
| `-` | Subtraction | Conventional subtraction for numbers and compatible user-defined types. |
| `*` | Multiplication | Numeric multiplication; possible explicitly defined overloads. |
| `/` | Division | Numeric division with specified zero and overflow behavior. |
| `%` | Remainder | Numeric remainder with defined signed-number behavior. |
| `=` | Equality comparison | Compares two compatible values and produces a Boolean result. |
| Assignment | Unresolved syntax | Assignment must use a form distinct from `=`; its spelling will be defined in the grammar specification. |
| `==`, `!=`, `<`, `>`, `<=`, `>=` | Comparison candidates | May coexist with bilingual comparison words if semantics are identical. |
| `!` | Logical negation candidate | Must be distinct from any postfix or error-propagation syntax. |
| `&`, `|`, `&&`, `||` | Bitwise/logical candidates | Exact behavior and short-circuit rules must be specified. |
| `^` | Power or bitwise XOR candidate | Do not assign both meanings without a clear type-directed rule. |
| `()` | Grouping and calls | Also used for parameter lists and argument lists. |
| `[]` | Indexing and array/slice types | Bounds behavior must be specified. |
| `{}` | Candidate block/aggregate delimiters | Final block syntax remains open. |
| `_` | Identifier character / placeholder candidate | Must not make identifiers ambiguous. |
| `@` | Attribute/annotation candidate | Only in explicitly defined grammar positions. |
| `#` | Directive/compile-time metadata candidate | Must not become an unrestricted textual preprocessor. |
| `$` | String interpolation candidate | Only inside a defined string form. |
| `^` | Reserved for a single documented operator role | No conflicting meanings. |

## 3. User-defined operators and function behavior

DUAL should consider a controlled operator-definition mechanism so a library or user-defined type can give a symbol a well-defined operation. This must not permit arbitrary punctuation sequences that make source code unreadable.

The specification must define:
- Which operators may be overloaded.
- Whether overloads are limited to named operator declarations.
- Required operand and result types.
- Whether assignment, logical short-circuit, and control-flow operators are non-overloadable.
- Fixed precedence and associativity (user code must not silently change parser precedence).
- Restrictions preventing ambiguous or surprising overloads.
- How operators interact with Spanish/English aliases.
- How the compiler reports invalid or ambiguous operator use.

A symbolic operator can invoke a function-like implementation, but its behavior must remain statically checkable. Operators must not be able to secretly alter unrelated program state or bypass memory-safety rules.

## 4. Functions and symbolic declarations

The language may provide concise syntax for declaring functions and operator implementations, but symbols such as `+` and `*` must not be confused with function names, unary operators, or punctuation delimiting declarations.

Before syntax is finalized, examples must cover:
- Numeric addition and division.
- User-defined numeric-like types.
- Combining strings or collections, if supported.
- Operator implementation declarations.
- Unary and binary forms.
- Invalid operand combinations.
- Mixed Spanish and English source.

## 5. Required decisions before grammar freeze

1. Does `=:` mean equality comparison, assignment, or something else?
2. Should `-` retain conventional subtraction, or should DUAL assign it the division meaning suggested by the project owner? If it means division, what symbol represents subtraction?
3. Should `/` also mean division, or should division use only `-`?
4. Which symbols are overloadable, and which are reserved by the language?
5. What is the final precedence and associativity table?

The meanings of `+`, `-`, `*`, `/`, `%`, and `=` above are accepted design decisions. `=` is equality, not assignment. Assignment syntax and other operator rules remain open until specified and tested.
