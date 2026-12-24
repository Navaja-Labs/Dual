#ifndef DUAL_SOURCE_H
#define DUAL_SOURCE_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    size_t offset;
    size_t length;
} DualSpan;

typedef struct {
    size_t offset;
    uint32_t line;
    uint32_t column;
} DualSourceLoc;

typedef struct {
    const char *name;
    const unsigned char *bytes;
    size_t length;
} DualSource;

/* The source borrows its byte buffer; the caller owns that buffer. */
void dual_source_init(DualSource *source, const char *name,
                      const unsigned char *bytes, size_t length);

/* Validate UTF-8 strictly (reject overlong forms, surrogates and > U+10FFFF). */
int dual_source_validate_utf8(const DualSource *source, size_t *bad_offset);

/* Convert a byte offset to a 1-based line and Unicode-scalar column.
   CRLF is one newline; lone CR and LF are also newlines. Tabs count as one
   column. Invalid UTF-8 before offset is reported as failure. */
int dual_source_locate(const DualSource *source, size_t offset,
                       DualSourceLoc *location);

#endif
