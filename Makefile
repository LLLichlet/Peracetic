RUST_TARGET := x86_64-pc-windows-gnu
BUILD_DIR  := target/$(RUST_TARGET)/release
DLL        := $(BUILD_DIR)/peracetic.dll

CC      := gcc
CFLAGS  := -Wall -Wextra -Wpedantic -std=c99
LDFLAGS := -L$(BUILD_DIR) -lperacetic

TMP_DIR := $(CURDIR)/.tmp
export TMP  := $(TMP_DIR)
export TEMP := $(TMP_DIR)

.PHONY: all lib run clean clean-all

all: test.exe

lib:
	@mkdir -p $(TMP_DIR)
	cargo build --release --target $(RUST_TARGET)

test.exe: test.c lib
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) $< $(LDFLAGS) -o $@

run: test.exe
	@cp $(DLL) . 2>/dev/null || true
	./test.exe

clean:
	rm -f test.exe peracetic.dll
	rm -rf $(TMP_DIR)

clean-all: clean
	cargo clean
