#ifndef DUAL_LEXER_H
#define DUAL_LEXER_H

#include "source.h"
#include <stddef.h>
#include <stdint.h>

typedef enum {
    DUAL_TOK_EOF, DUAL_TOK_IDENTIFIER, DUAL_TOK_NUMBER,
    DUAL_TOK_STRING, DUAL_TOK_CHARACTER, DUAL_TOK_NEWLINE,
    DUAL_TOK_OPERATOR, DUAL_TOK_PUNCTUATION, DUAL_TOK_ERROR
} DualTokenKind;

typedef struct {
    DualTokenKind kind;
    DualSpan span;
    uint32_t line, column;
} DualToken;

typedef struct {
    const DualSource *source;
    size_t offset;
    uint32_t line, column;
    size_t errors;
} DualLexer;

/* Decode exactly one valid UTF-8 Unicode scalar; returns 1 on success. */
int dual_utf8_decode(const unsigned char *bytes, size_t length,
                     uint32_t *scalar, size_t *width);

void dual_lexer_init(DualLexer *lexer, const DualSource *source);
/* Returns 1 for a token, 0 after EOF or on invalid arguments. */
int dual_lexer_next(DualLexer *lexer, DualToken *token);
const char *dual_token_kind_name(DualTokenKind kind);

#endif
