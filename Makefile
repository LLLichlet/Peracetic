CC       := gcc
CFLAGS   := -Wall -Wextra -Wpedantic -std=c99
AR       := ar

TMP_DIR  := $(CURDIR)/.tmp
export TMP  := $(TMP_DIR)
export TEMP := $(TMP_DIR)

LIB      := libperacetic.a
OBJS     := str.o io.o alloc.o file.o

.PHONY: all lib run clean clean-all

all: test.exe

lib: $(LIB)

int.h: gen_int.py
	@mkdir -p $(TMP_DIR)
	python gen_int.py --cc $(CC) --out $@

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

str.o: str.c str.h slice.h int.h bool.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

io.o: io.c io.h str.h int.h bool.h slice.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

alloc.o: alloc.c alloc.h slice.h int.h bool.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

file.o: file.c file.h io.h str.h int.h bool.h slice.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

test.exe: test.c $(LIB)
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) $< -L. -lperacetic -o $@

run: test.exe
	./test.exe

clean:
	rm -f $(OBJS) $(LIB) test.exe
	rm -rf $(TMP_DIR)
