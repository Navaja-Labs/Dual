CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
BUILD_DIR := build
DUAL := $(BUILD_DIR)/dual
DUALC_COMPAT := $(BUILD_DIR)/dualc
SOURCE_TEST := $(BUILD_DIR)/source_test
LEXER_TEST := $(BUILD_DIR)/lexer_test
PARSER_TEST := $(BUILD_DIR)/parser_test

.PHONY: all clean test
all: $(DUAL) $(DUALC_COMPAT)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

$(DUAL): compiler/dualc.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

# Temporary compatibility executable. Both names run the same bootstrap compiler.
$(DUALC_COMPAT): $(DUAL)
	cp $(DUAL) $(DUALC_COMPAT)

$(SOURCE_TEST): compiler/source.c compiler/source.h tests/source_test.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -Icompiler compiler/source.c tests/source_test.c -o $@

$(LEXER_TEST): compiler/lexer.c compiler/lexer.h compiler/source.c compiler/source.h tests/lexer_test.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -Icompiler compiler/source.c compiler/lexer.c tests/lexer_test.c -o $@

$(PARSER_TEST): compiler/parser.c compiler/parser.h compiler/lexer.c compiler/lexer.h compiler/source.c compiler/source.h tests/parser_test.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -Icompiler compiler/source.c compiler/lexer.c compiler/parser.c tests/parser_test.c -o $@

test: all $(SOURCE_TEST) $(LEXER_TEST) $(PARSER_TEST)
	./$(SOURCE_TEST)
	./$(LEXER_TEST)
	./$(PARSER_TEST)
	sh tests/run.sh ./$(DUAL)
	sh tests/run.sh ./$(DUALC_COMPAT)

clean:
	rm -rf $(BUILD_DIR)
