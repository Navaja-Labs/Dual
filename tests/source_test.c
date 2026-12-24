#include "../compiler/source.h"
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { \
    fprintf(stderr, "source test failed at line %d: %s\\n", __LINE__, #x); \
    return 1; \
} } while (0)

int main(void) {
    static const unsigned char text[] = "a\xc3\xa9\r\nZ";
    static const unsigned char invalid[] = { 0x61, 0xc0, 0x80 };
    DualSource source;
    DualSourceLoc loc;
    size_t bad = 0;

    dual_source_init(&source, "utf8.dual", text, sizeof text - 1);
    CHECK(dual_source_validate_utf8(&source, &bad));
    CHECK(bad == sizeof text - 1);
    CHECK(dual_source_locate(&source, 3, &loc));
    CHECK(loc.line == 1 && loc.column == 3);
    CHECK(dual_source_locate(&source, 5, &loc));
    CHECK(loc.line == 2 && loc.column == 1);
    CHECK(dual_source_locate(&source, 6, &loc));
    CHECK(loc.line == 2 && loc.column == 2);

    dual_source_init(&source, "bad.dual", invalid, sizeof invalid);
    CHECK(!dual_source_validate_utf8(&source, &bad));
    CHECK(bad == 1);
    CHECK(!dual_source_locate(&source, sizeof invalid, &loc));

    puts("DUAL source tests: OK");
    return 0;
}
