CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
BUILD_DIR := build
DUALC := $(BUILD_DIR)/dualc

.PHONY: all clean test
all: $(DUALC)

$(DUALC): compiler/dualc.c
	mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) $< -o $@

test: $(DUALC)
	sh tests/run.sh ./$(DUALC)

clean:
	rm -rf $(BUILD_DIR)
