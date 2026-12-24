#include "source.h"

void dual_source_init(DualSource *source, const char *name,
                      const unsigned char *bytes, size_t length) {
    if (!source) return;
    source->name = name;
    source->bytes = bytes;
    source->length = length;
}

static size_t utf8_width(const unsigned char *s, size_t remaining) {
    unsigned char a;
    if (remaining == 0) return 0;
    a = s[0];
    if (a <= 0x7f) return 1;
    if (a >= 0xc2 && a <= 0xdf) {
        if (remaining >= 2 && s[1] >= 0x80 && s[1] <= 0xbf) return 2;
        return 0;
    }
    if (a >= 0xe0 && a <= 0xef) {
        if (remaining < 3 || s[2] < 0x80 || s[2] > 0xbf) return 0;
        if (a == 0xe0) return s[1] >= 0xa0 && s[1] <= 0xbf ? 3 : 0;
        if (a == 0xed) return s[1] >= 0x80 && s[1] <= 0x9f ? 3 : 0;
        return s[1] >= 0x80 && s[1] <= 0xbf ? 3 : 0;
    }
    if (a >= 0xf0 && a <= 0xf4) {
        if (remaining < 4 || s[2] < 0x80 || s[2] > 0xbf ||
            s[3] < 0x80 || s[3] > 0xbf) return 0;
        if (a == 0xf0) return s[1] >= 0x90 && s[1] <= 0xbf ? 4 : 0;
        if (a == 0xf4) return s[1] >= 0x80 && s[1] <= 0x8f ? 4 : 0;
        return s[1] >= 0x80 && s[1] <= 0xbf ? 4 : 0;
    }
    return 0;
}

int dual_source_validate_utf8(const DualSource *source, size_t *bad_offset) {
    size_t i = 0;
    if (!source || (!source->bytes && source->length != 0)) return 0;
    while (i < source->length) {
        size_t width = utf8_width(source->bytes + i, source->length - i);
        if (width == 0) {
            if (bad_offset) *bad_offset = i;
            return 0;
        }
        i += width;
    }
    if (bad_offset) *bad_offset = source->length;
    return 1;
}

int dual_source_locate(const DualSource *source, size_t offset,
                       DualSourceLoc *location) {
    size_t i = 0;
    uint32_t line = 1, column = 1;
    if (!source || !location || offset > source->length ||
        (!source->bytes && source->length != 0)) return 0;

    while (i < offset) {
        unsigned char c = source->bytes[i];
        size_t width;
        if (c == '\r') {
            ++i;
            if (i < offset && source->bytes[i] == '\n') ++i;
            ++line;
            column = 1;
            continue;
        }
        if (c == '\n') {
            ++i;
            ++line;
            column = 1;
            continue;
        }
        width = utf8_width(source->bytes + i, source->length - i);
        if (width == 0 || i + width > offset) return 0;
        i += width;
        ++column;
    }
    location->offset = offset;
    location->line = line;
    location->column = column;
    return 1;
}
