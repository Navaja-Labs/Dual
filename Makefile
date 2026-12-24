CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
BUILD_DIR := build
DUAL := $(BUILD_DIR)/dual
DUALC_COMPAT := $(BUILD_DIR)/dualc

.PHONY: all clean test
all: $(DUAL) $(DUALC_COMPAT)

$(DUAL): compiler/dualc.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

# Temporary compatibility executable. Both names run the same bootstrap compiler.
$(DUALC_COMPAT): $(DUAL)
	cp $(DUAL) $(DUALC_COMPAT)

test: all
	sh tests/run.sh ./$(DUAL)
	sh tests/run.sh ./$(DUALC_COMPAT)

clean:
	rm -rf $(BUILD_DIR)
