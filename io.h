#ifndef MODERNC_IO_H
#define MODERNC_IO_H

#include "int.h"
#include "str.h"

typedef struct {
    void *ctx;
    i32 (*write_fn)(void *ctx, const u8 *data, usize len);
} Io_Writer;

typedef struct {
    Io_Writer inner;
    u8 *buf;
    usize cap;
    usize len;
} Io_BufWriter;

Io_Writer iow_stdout(void);
Io_Writer iow_stderr(void);

i32 iw_write(Io_Writer w, String_View s);

void      iobw_init(Io_BufWriter *bw, Io_Writer inner, u8 *buf, usize cap);
Io_Writer iobw_writer(Io_BufWriter *bw);
i32       iobw_flush(Io_BufWriter *bw);

#endif
