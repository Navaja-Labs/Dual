# DUAL Frontend — Source Buffer Contract

**Status:** Initial C11 source module; integration into the compiler frontend is pending.

## Ownership and representation

`DualSource` is a non-owning view over a byte buffer. The caller remains responsible for the lifetime and immutability of the buffer while the source view is in use. A source span stores a byte offset and byte length, not a character count. This keeps edits, diagnostics and future source-preserving keyword translation anchored to the original bytes.

## UTF-8 policy

The source validator accepts well-formed UTF-8 only. It rejects:
- Invalid continuation bytes.
- Truncated multibyte sequences.
- Overlong encodings.
- UTF-16 surrogate code points.
- Code points above U+10FFFF.

The current validator does not decide whether Unicode identifiers are legal. Identifier character classes, normalization (including NFC), confusable handling and case rules remain separate language-specification decisions. The existing bootstrap lexer remains ASCII-identifier-only.

## Source locations

`dual_source_locate` converts a byte offset to a 1-based line and Unicode-scalar column. LF, CRLF and lone CR are line breaks. A tab currently advances one scalar column; a future diagnostic renderer may additionally calculate visual columns using a configurable tab width.

Offsets must be within the source buffer and on UTF-8 code-point boundaries. A location request that splits a multibyte sequence fails. The API does not silently round offsets.

## Tests

`tests/source_test.c` covers a multibyte UTF-8 character, CRLF line tracking, end-of-line positions and malformed overlong UTF-8. The module is compiled with the repository's strict C11 warning flags through `make test`.

## Current boundary

This module is not yet connected to `compiler/dualc.c`. The bootstrap compiler still uses its original line/column counters and fixed-size token storage. Do not claim the compiler frontend is UTF-8-aware until source loading, lexer spans, parser diagnostics and integration tests all use this module.
