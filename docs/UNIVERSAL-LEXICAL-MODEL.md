# DUAL — Universal Character and Lexical Model

**Status:** Design proposal; not yet implemented by the bootstrap compiler.

## 1. The central rule

DUAL must handle the Unicode character repertoire without confusing text with source-language syntax.

Every valid Unicode scalar value may appear in string and character data when permitted by literal escaping rules. Unicode text is valid in comments and documentation. Identifiers use a precisely defined Unicode identifier profile. Only explicitly defined operator and delimiter spellings have grammatical meaning. An unknown symbol outside a literal or comment is diagnosed; it is never silently discarded or guessed.

This lets DUAL handle international writing systems, mathematical text, currency signs, emoji and future Unicode additions without making every pictograph an accidental operator.

## 2. Encoding and Unicode

1. Source files are UTF-8. Invalid, overlong, surrogate and out-of-range encodings are errors.
2. Unicode data version is pinned per language release. Initial proposal: Unicode 17.0.0. Compiler builds ship or generate tables locally; they never download Unicode data at compile time.
3. A Unicode scalar value is any code point from U+0000 through U+10FFFF excluding surrogates U+D800–U+DFFF.
4. Source offsets are byte offsets. Diagnostics may additionally report scalar and display columns. Grapheme-cluster and terminal display widths must not alter token identity.
5. A UTF-8 BOM is permitted only at the beginning of a file.
6. All lexical behavior is independent of host locale and terminal encoding.

### 2.1 Identifiers

The intended identifier profile follows Unicode Standard Annex #31:
- First scalar: XID_Start, or underscore.
- Subsequent scalars: XID_Continue.
- Identifiers are case-sensitive.
- Identifiers are normalized to NFC for name identity. Original source bytes are retained for diagnostics and source-preserving tools.
- A normalization collision in the same scope is an error showing both spellings.
- Reserved words are recognized after NFC normalization.
- Bidi overrides/isolates, forbidden format controls and default-ignorable characters are rejected in identifiers.
- Mixed-script and confusable identifiers receive warnings; the compiler never silently renames them.
- Locale-sensitive casing is forbidden.

This supports writing systems covered by the pinned Unicode identifier properties, including Latin, Greek, Cyrillic, Arabic, Hebrew, Indic and CJK scripts. Emoji are valid in strings/comments, but are not automatically identifier characters.

XID and NFC cannot be implemented correctly with locale-dependent C isalpha() or by treating every non-ASCII byte as a letter. DUAL must use generated, versioned Unicode property and normalization tables checked into the repository and available offline.

### 2.2 Strings, characters and comments

- String contents are UTF-8 and may contain any valid Unicode scalar value, including combining marks, scripts, symbols and emoji.
- A caracter/char value represents exactly one Unicode scalar value, not one byte and not necessarily one displayed grapheme.
- String escapes include quote, backslash, newline, carriage return, tab, NUL and Unicode scalar escape form \\u{HEX}.
- Invalid scalar escapes, surrogates and values above U+10FFFF are compile-time errors.
- Line and documentation comments accept Unicode text; their contents do not create tokens.
- Nested block comments may be added only with explicit termination and nesting rules.

Example:

    sea saludo := "¡Hola! — 你好 — مرحباً — Привет — 😀"
    sea letra := 'ñ'
    sea simbolo := "\\u{1F680}"

## 3. Numeric literal families

Numeric syntax is explicit and locale-independent. A comma is never a decimal separator; decimal literals use a period.

### 3.1 Integer literals

Proposed forms:
- Decimal: 0, 42, 1_000_000
- Binary: 0b1010, 0B1010
- Octal: 0o755, 0O755
- Hexadecimal: 0xCAFE, 0XCAFE

Underscores are permitted only between digits, never at the beginning/end or doubled. Invalid digits for a base are errors. The lexer consumes the complete candidate literal so malformed forms such as 0b102 are diagnosed as one invalid literal.

### 3.2 Floating-point literals

Proposed forms:
- 3.14
- 0.5
- 6.02e23
- 1.5E-4
- 1e+9

Preferred rule: require a digit after the decimal point, so 10. is rejected in favor of 10.0. Exponent digits are mandatory. NaN and infinity are named values or library constants, not magic spellings bypassing type rules.

### 3.3 Numeric type suffixes

Proposed suffixes:
- Signed integers: i8, i16, i32, i64, i128.
- Unsigned integers: u8, u16, u32, u64, u128.
- Floating point: f16, f32, f64; f128 only where a target defines its representation.

Examples: 255u8, -12i16, 0xFFu8, 1.25f32.

Suffixes are part of the literal token. Unsupported widths, out-of-range values and incompatible suffixes are errors. A leading minus is an operator, not part of the numeric token.

### 3.4 Future numeric domains

Potential additions include arbitrary-precision compile-time integers, fixed-point and decimal values, rational constants, width-qualified bit vectors, circuit logic values 0/1/X/Z, complex numbers and vector/matrix constructors. Each needs explicit range, rounding, overflow, precision and target-lowering rules before adoption.

## 4. Operators and punctuation

DUAL distinguishes ASCII operators, named word operators and optional Unicode aliases. All aliases map to canonical operator tokens; they never create different semantics.

### 4.1 Core ASCII operator inventory

| Family | Spellings | Intended meaning |
|---|---|---|
| Arithmetic | + - * / % | Add, subtract, multiply, divide, remainder |
| Comparison | = != < <= > >= | Equality and ordering |
| Assignment | := <- | Initialize and assign |
| Bitwise | & | ^ ~ | AND, OR, XOR, complement |
| Shifts | << >> | Left and right shift |
| Grouping | ( ) [ ] | Grouping, calls, indexing and fixed-width types |
| Separators | . .. ... : :: , ; | Member/path/range syntax and separation |
| Other | ? ?? ?. -> => @ # | Reserved for explicitly specified constructs |

The table is an inventory, not a claim that every spelling is already legal in every context. A spelling receives meaning only when its grammar and semantics are specified.

### 4.2 Word operators

Spanish and English words y/and, o/or, and no/not are canonical aliases for logical operations. Bitwise operations remain distinct from short-circuit logical operations.

### 4.3 Unicode operator aliases

A curated Unicode alias set may include:
- × for multiplication.
- ÷ for division.
- ≠ for not-equal.
- ≤ and ≥ for comparisons.
- ¬ for logical negation.
- ∧ and ∨ for logical conjunction/disjunction where unambiguous.

Canonical ASCII spellings remain the portable baseline. Unicode aliases must be explicitly listed, normalized and tested. Visually similar symbols are not equivalent by guesswork: ASCII hyphen-minus, Unicode minus, en dash and em dash are distinct unless explicitly mapped.

### 4.4 Delimiters and structure

Core structural delimiters are parentheses, square brackets, colon, comma and newline/indentation. Curly braces may become an optional explicit block form only with fully defined interaction with indentation. Semicolons are not statement terminators in the initial indentation-based syntax.

## 5. Whitespace and invisible characters

- Space U+0020 and tab U+0009 are recognized whitespace, but tabs are forbidden for indentation in the initial layout model.
- LF, CRLF and CR are line endings.
- Other Unicode whitespace must have an explicit policy. Recommended: reject it as a token separator outside literals/comments and report the code point; do not silently treat visually similar spaces as ordinary spaces.
- Zero-width characters, bidi controls and invisible formatting controls are rejected in source syntax except where a future string escape explicitly permits their value.
- Non-breaking spaces and confusable spaces must not silently alter indentation.

## 6. Lexical stability

1. Longest-match tokenization applies to operators.
2. Every token carries a source byte span and canonical token kind; original spelling remains recoverable.
3. Unknown punctuation/symbols produce precise diagnostics and are never dropped.
4. User-defined operators are deferred. If introduced, they need declared precedence, associativity, type rules and conflict detection. They cannot redefine assignment, control flow or short-circuit behavior.
5. The lexer preserves trivia (comments and whitespace spans) for formatter, refactoring and language-vocabulary conversion.
6. Behavior is deterministic across platforms and locales.

## 7. Conformance suite

Tests must cover:
- Unicode scalar boundaries and malformed UTF-8.
- Identifiers from multiple scripts, combining marks, NFC-equivalent spellings, collisions and confusables.
- Emoji and Unicode symbols in strings/comments.
- Bidi controls, zero-width characters, non-breaking spaces and mixed indentation.
- Every numeric base, separator placement, exponent, suffix, overflow and malformed near-miss.
- Every operator and delimiter, longest-match pairs, Unicode aliases and visually similar non-aliases.
- Mixed Spanish/English keywords.
- Preservation of original bytes, comments, whitespace and source spans.

## 8. Current implementation boundary

The bootstrap compiler still uses its original ASCII-oriented lexer. A separate experimental lexer module now exists in `compiler/lexer.c` and exposes UTF-8 scalar decoding, byte spans, line/column positions, ASCII identifiers, numeric token scanning (bases, separators, decimal fractions/exponents and retained suffix text), quoted string/character tokens, line comments, and longest-match ASCII operators/punctuation. It is not yet connected to the parser or CLI. Unicode scalar values are accepted in comments and quoted literals, but Unicode identifiers are deliberately rejected until real pinned XID/NFC tables are vendored. The module does not yet validate escape semantics or numeric suffix/type ranges. Unicode normalization, Unicode operator aliases, full lexical conformance and parser integration remain unimplemented.

