CC       := gcc
CFLAGS   := -Wall -Wextra -std=c99 -Iinclude -Iinclude/std
AR       := ar

TMP_DIR  := $(CURDIR)/.tmp
export TMP  := $(TMP_DIR)
export TEMP := $(TMP_DIR)

LIB      := libperacetic.a
SRC_DIR  := source
HDR_DIR  := include/std
EX_DIR   := example
OBJS     := $(SRC_DIR)/sv.o $(SRC_DIR)/io.o $(SRC_DIR)/alloc.o $(SRC_DIR)/file.o $(SRC_DIR)/str.o $(SRC_DIR)/fmt.o
EXAMPLES := $(EX_DIR)/str_basic.exe $(EX_DIR)/io_write.exe \
            $(EX_DIR)/file_read.exe $(EX_DIR)/alloc_basic.exe \
            $(EX_DIR)/fmt_basic.exe $(EX_DIR)/fmt_custom.exe

.PHONY: all lib examples clean clean-all

all: lib examples

lib: $(LIB)

examples: $(EXAMPLES)

$(HDR_DIR)/int.h: $(SRC_DIR)/gen_int.py
	@mkdir -p $(TMP_DIR)
	python $(SRC_DIR)/gen_int.py --cc $(CC) --out $@

$(LIB): $(OBJS)
	$(AR) rcs $@ $^

$(SRC_DIR)/sv.o: $(SRC_DIR)/sv.c $(HDR_DIR)/sv.h $(HDR_DIR)/slice.h $(HDR_DIR)/int.h $(HDR_DIR)/bool.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/io.o: $(SRC_DIR)/io.c $(HDR_DIR)/io.h $(HDR_DIR)/sv.h $(HDR_DIR)/int.h $(HDR_DIR)/bool.h $(HDR_DIR)/slice.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/alloc.o: $(SRC_DIR)/alloc.c $(HDR_DIR)/alloc.h $(HDR_DIR)/slice.h $(HDR_DIR)/int.h $(HDR_DIR)/bool.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/file.o: $(SRC_DIR)/file.c $(HDR_DIR)/file.h $(HDR_DIR)/io.h $(HDR_DIR)/sv.h $(HDR_DIR)/int.h $(HDR_DIR)/bool.h $(HDR_DIR)/slice.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/str.o: $(SRC_DIR)/str.c $(HDR_DIR)/str.h $(HDR_DIR)/alloc.h $(HDR_DIR)/io.h $(HDR_DIR)/sv.h $(HDR_DIR)/slice.h $(HDR_DIR)/int.h $(HDR_DIR)/bool.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(SRC_DIR)/fmt.o: $(SRC_DIR)/fmt.c $(HDR_DIR)/fmt.h $(HDR_DIR)/io.h $(HDR_DIR)/sv.h $(HDR_DIR)/va.h $(HDR_DIR)/int.h $(HDR_DIR)/bool.h
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(EX_DIR)/%.exe: $(EX_DIR)/%.c $(LIB)
	@mkdir -p $(TMP_DIR)
	$(CC) $(CFLAGS) $< -L. -lperacetic -o $@

clean:
	rm -f $(OBJS) $(LIB) $(EXAMPLES)
	rm -rf $(TMP_DIR)
