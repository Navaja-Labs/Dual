# DUAL Core Grammar
## Formal syntax and parser conformance boundary

**Status:** normative grammar draft for review; parser implementation is an initial, deliberately smaller vertical slice.  
**Language:** DUAL · **Source:** `.dual` · **Compiler implementation:** ISO C11, no third-party dependencies.

This document gives a machine-oriented grammar for the proposed DUAL core. It separates (A) the grammar being designed from (B) the subset currently parsed by the experimental frontend. A production appearing in section 3 is not automatically implemented.

## 1. Notation and source model

The grammar uses EBNF:
- `A = B ;` defines a production.
- `[ X ]` means optional.
- `{ X }` means zero or more repetitions.
- `( X | Y )` means alternatives.
- Quoted strings are literal spellings.
- `EOF` is end of source.
- `NEWLINE`, `INDENT`, and `DEDENT` are logical layout tokens.

The lexer preserves source spans and original lexemes. Keywords are recognized by exact spelling and mapped to canonical token kinds; Spanish and English aliases share one token. Identifiers are case-sensitive. The universal Unicode lexical policy is specified separately in [UNIVERSAL-LEXICAL-MODEL.md](UNIVERSAL-LEXICAL-MODEL.md).

### 1.1 Layout

The intended language uses significant indentation:
- A block header ends at a logical newline.
- The next nonblank, non-comment line must be indented deeper than the header.
- The first statement establishes the block's indentation width.
- Statements at that same width belong to the block.
- A dedent closes the block; indentation must match a previously established level.
- Tabs are forbidden in indentation.
- Blank and comment-only lines do not affect indentation.
- Newlines inside balanced `()` or `[]` are continuation whitespace and do not end a statement.
- A final newline is optional.

The experimental lexer currently emits physical newlines but does not emit `INDENT/DEDENT`. Therefore, indentation-sensitive productions below are specified but not yet parsed by the experimental parser.

## 2. Lexical terminals

### 2.1 Keywords

The following spellings map to canonical terminals:

| Canonical terminal | Spanish | English |
|---|---|---|
| TASK | `tarea` | `task` |
| LET | `sea` | `let` |
| VAR | `variable` | `var` |
| IF | `si` | `if` |
| ELSE | `sino` | `else` |
| WHILE | `mientras` | `while` |
| REPEAT | `repetir` | `repeat` |
| FOR | `para` | `for` |
| IN | `en` | `in` |
| PRINT | `imprimir` | `print` |
| RETURN | `devolver` | `return` |
| OR_FAIL | `o_si_falla` | `or_fail` |
| AND | `y` | `and` |
| OR | `o` | `or` |
| NOT | `no` | `not` |
| BREAK | `romper` | `break` |
| CONTINUE | `continuar` | `continue` |
| TRUE | `verdadero` | `true` |
| FALSE | `falso` | `false` |
| NULL | `nulo` | `null` |
| USE | `usar` | `use` |
| PUBLIC | `publico` | `public` |
| PRIVATE | `privado` | `private` |
| STRUCT | `estructura` | `struct` |
| ENUM | `enumeracion` | `enum` |

Hardware and circuit terminals are listed in [DUAL-UNIVERSAL-SEMANTICS.md](DUAL-UNIVERSAL-SEMANTICS.md). They are not part of the hosted Core grammar in this version.

### 2.2 Operators and punctuation

The grammar uses these terminals:

- Arithmetic: `+` `-` `*` `/` `%`
- Comparison: `=` `!=` `<` `<=` `>` `>=`
- Logical: `AND` `OR` `NOT`
- Bitwise (specified for typed integer/bit-vector profiles): `&` `|` `^` `~` `<<` `>>`
- Binding/assignment: `:=` `<-`
- Grouping: `(` `)` `[` `]`
- Separators: `:` `,` `.`
- Layout: `NEWLINE` `INDENT` `DEDENT`

Reserved punctuation such as `??`, `?.`, `->`, `=>`, `@`, and `#` has no grammar production until a feature explicitly defines it.

## 3. Core EBNF — proposed complete surface grammar

### 3.1 Compilation unit and declarations

```ebnf
CompilationUnit = { Newline }, [ Module ], { Newline }, EOF ;
Module         = { ImportDecl, { Newline } },
                 { [Visibility], Declaration, { Newline } } ;

ImportDecl     = USE, StringLiteral ;
Visibility     = PUBLIC | PRIVATE ;

Declaration    = TaskDecl | StructDecl | EnumDecl ;
TaskDecl       = TASK, Identifier, "(", [ ParameterList ], ")",
                 [ "->", Type ], Block ;

ParameterList  = Parameter, { ",", Parameter } ;
Parameter      = Identifier, ":", Type ;

StructDecl     = STRUCT, Identifier, Block ;
EnumDecl       = ENUM, Identifier, Block ;
```

Module imports and aggregate declarations are design productions; module resolution, field layout, and enum representation remain separately specified work.

### 3.2 Types

```ebnf
Type           = NamedType | BitVectorType | ArrayType ;
NamedType      = Identifier ;
BitVectorType  = "bits", "[", IntegerLiteral, "]" ;
ArrayType      = "[", Type, ";", IntegerLiteral, "]" ;
```

The parser treats type names as identifiers. The semantic analyzer resolves names, validates widths, and checks target availability.

### 3.3 Blocks and statements

```ebnf
Block          = NEWLINE, INDENT, Statement, { Newline, Statement },
                 { Newline }, DEDENT ;

Statement      = BindingDecl
               | Assignment
               | PrintStmt
               | ReturnStmt
               | IfStmt
               | WhileStmt
               | RepeatStmt
               | ForStmt
               | BreakStmt
               | ContinueStmt
               | ExpressionStmt ;

BindingDecl    = ( LET | VAR ), Identifier, [ ":", Type ],
                 ":=", Expression ;
Assignment     = Identifier, "<-", Expression ;
PrintStmt      = PRINT, "(", [ ArgumentList ], ")" ;
ReturnStmt     = RETURN, [ Expression ] ;
IfStmt         = IF, Expression, Block, [ ELSE, ( Block | IfStmt ) ] ;
WhileStmt      = WHILE, Expression, Block ;
RepeatStmt     = REPEAT, ( Expression | Block ), [ WHILE, Expression ] ;
ForStmt        = FOR, Identifier, IN, Expression, Block ;
BreakStmt      = BREAK ;
ContinueStmt   = CONTINUE ;
ExpressionStmt = Expression ;
ArgumentList   = Expression, { ",", Expression } ;
```

The exact `repeat` form is provisional. The grammar above records two candidate shapes, not a frozen semantic contract. `or_fail` is deliberately omitted until its operand/result/error semantics are ratified.

### 3.4 Expressions

Precedence is encoded by grammar layers, highest to lowest:

```ebnf
Expression     = AssignmentExpr ;
AssignmentExpr = LogicOr, [ "<-", AssignmentExpr ] ;
LogicOr        = LogicAnd, { OR, LogicAnd } ;
LogicAnd       = Equality, { AND, Equality } ;
Equality       = Relation, { ( "=" | "!=" ), Relation } ;
Relation       = BitOr, [ ( "<" | "<=" | ">" | ">=" ), BitOr ] ;
BitOr          = BitXor, { "|", BitXor } ;
BitXor         = BitAnd, { "^", BitAnd } ;
BitAnd         = Shift, { "&", Shift } ;
Shift          = Additive, { ( "<<" | ">>" ), Additive } ;
Additive       = Multiplicative, { ( "+" | "-" ), Multiplicative } ;
Multiplicative = Unary, { ( "*" | "/" | "%" ), Unary } ;
Unary          = ( "-" | "+" | "~" | NOT ), Unary | Postfix ;
Postfix        = Primary, { CallSuffix | IndexSuffix | MemberSuffix } ;
CallSuffix     = "(", [ ArgumentList ], ")" ;
IndexSuffix    = "[", Expression, "]" ;
MemberSuffix   = ".", Identifier ;
Primary        = IntegerLiteral | FloatLiteral | StringLiteral
               | CharacterLiteral | TRUE | FALSE | NULL
               | Identifier | "(", Expression, ")" ;
```

Relational and equality operators are non-associative in the semantic contract; the EBNF repetition above is constrained by a semantic/syntax check that rejects chained comparisons. Assignment is a statement-level construct in Core 0.1; the `AssignmentExpr` production is retained only as a future extension point and must not be accepted by the initial parser.

### 3.5 Literals

```ebnf
IntegerLiteral = DecimalInteger | BinaryInteger | OctalInteger | HexInteger ;
DecimalInteger = Digit, { Digit | "_" }, [ IntegerSuffix ] ;
BinaryInteger  = ("0b" | "0B"), BinDigit, { BinDigit | "_" }, [ IntegerSuffix ] ;
OctalInteger   = ("0o" | "0O"), OctDigit, { OctDigit | "_" }, [ IntegerSuffix ] ;
HexInteger     = ("0x" | "0X"), HexDigit, { HexDigit | "_" }, [ IntegerSuffix ] ;
FloatLiteral   = (Digit, { Digit }, ".", Digit, { Digit }, [ Exponent ]
                 | Digit, { Digit }, Exponent), [ FloatSuffix ] ;
Exponent       = ("e" | "E"), [ "+" | "-" ], Digit, { Digit | "_" } ;
IntegerSuffix  = "i8" | "i16" | "i32" | "i64" | "i128"
               | "u8" | "u16" | "u32" | "u64" | "u128" ;
FloatSuffix    = "f16" | "f32" | "f64" ;
StringLiteral  = '"', { StringUnit | Escape }, '"' ;
CharacterLiteral = "'", (UnicodeScalar | Escape), "'" ;
Escape         = "\\n" | "\\r" | "\\t" | "\\0"
               | "\\\\" | '\\"' | "\\'" | "\\u{", HexDigit, { HexDigit }, "}" ;
```

The lexer validates token shape; semantic analysis validates suffixes, ranges, Unicode escape scalar values, and target support.

### 3.6 Lexical atoms

```ebnf
Identifier = IdentifierStart, { IdentifierContinue } ;
Newline    = NEWLINE, { NEWLINE } ;
```

IdentifierStart/Continue are defined by the pinned Unicode XID tables in the universal lexical model. The current experimental lexer is ASCII-only.

## 4. Initial parser subset (implemented independently of the VM)

The first parser milestone intentionally accepts only:

```ebnf
Program       = { Newline }, TaskMain, { Newline }, EOF ;
TaskMain      = TASK, "main", "(", ")", Newline,
                { Newline }, Statement, { Newline, Statement } ;
Statement     = LetDecl | PrintStmt ;
LetDecl       = LET, Identifier, ":=", Expression ;
PrintStmt     = PRINT, "(", Expression, ")" ;
Expression    = Comparison ;
Comparison    = Additive, [ CompareOp, Additive ] ;
Additive      = Multiplicative, { ("+" | "-"), Multiplicative } ;
Multiplicative= Unary, { ("*" | "/" | "%"), Unary } ;
Unary         = "-", Unary | Primary ;
Primary       = DecimalInteger | Identifier | "(", Expression, ")" ;
CompareOp     = "=" | "!=" | "<" | "<=" | ">" | ">=" ;
```

Accepted aliases: `tarea/task`, `sea/let`, `imprimir/print`.

Restrictions:
- exactly one entry task named `main`, no parameters and no return annotation;
- decimal integer literals in signed 64-bit range only;
- immutable local bindings;
- print accepts exactly one expression;
- no strings, calls, assignments, conditionals, loops, functions, types, modules, hardware, or circuit constructs yet;
- physical newlines terminate statements; indentation is currently ignored by this parser milestone;
- no semicolon separators.

The parser builds an AST with source spans. It does not generate bytecode or execute programs. The existing `dualc` VM remains a separate bootstrap path until a deliberate integration step replaces its parse-to-bytecode frontend.

## 5. Parser error behavior

- First syntax error stops parsing the current compilation unit in this milestone.
- Diagnostics include source name, line, column, and a stable category.
- Missing delimiters, unexpected EOF, invalid statement starts, duplicate local names, undeclared identifiers, malformed expressions, and trailing tokens are errors.
- Lexer errors are parser-fatal.
- Fixed-capacity exhaustion is a controlled diagnostic, never memory corruption.
- The parser does not attempt speculative recovery in the first milestone.

## 6. Conformance test plan

Every production needs positive and negative tests. The first parser tests cover:
- Spanish and English keyword aliases, including mixed-language source;
- precedence and left associativity for arithmetic;
- parentheses and unary minus;
- all six comparison operators;
- declarations and print statements;
- missing task name/parentheses;
- missing initializer operator;
- malformed expressions and trailing tokens;
- undeclared identifiers and duplicate declarations;
- decimal integer overflow;
- unexpected string/float/unsupported statement rejection.

Later tests must cover layout tokens, nested blocks, type grammar, functions, calls, control flow, modules, Unicode identifiers, hardware, and circuit profiles.

## 7. Implementation boundary

The experimental lexer/parser modules are not yet the compiler's production frontend. The bootstrap compiler remains the only path used by the current `dual run`/VM commands. No native backend, complete type checker, indentation parser, MCU backend, Verilog backend, or simulator is implied by this grammar document.
