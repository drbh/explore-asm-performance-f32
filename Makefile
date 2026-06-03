CC ?= cc
CFLAGS ?= -O3 -Wall -Wextra -Wpedantic -std=c11 -DNDEBUG
LDFLAGS ?=

BUILD_DIR := build
TARGET := $(BUILD_DIR)/asm-vs-c
OBJS := $(BUILD_DIR)/main.o $(BUILD_DIR)/kernels.o $(BUILD_DIR)/kernels_arm64.o

.PHONY: all run clean disasm

all: $(TARGET)

run: $(TARGET)
	$(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(LDFLAGS) $^ -o $@

$(BUILD_DIR)/%.o: src/%.c src/kernels.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/kernels_arm64.o: src/kernels_arm64.S | $(BUILD_DIR)
	$(CC) -c $< -o $@

$(BUILD_DIR):
	mkdir -p $@

disasm: $(TARGET)
	otool -tvV $(TARGET)

clean:
	rm -rf $(BUILD_DIR)
