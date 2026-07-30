/* Peracetic is a non-standard C stdlib.
 * Copyright (C) 2026 lllichlet
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef PERATIC_IO_H
#define PERATIC_IO_H

#include "int.h"
#include "str.h"

typedef struct {
    void *ctx;
    i32 (*write_fn)(void *ctx, const u8 *data, usize len);
} Io_Writer;

typedef struct {
    void *ctx;
    i32 (*read_fn)(void *ctx, u8 *buf, usize len, usize *out_n);
} Io_Reader;

typedef struct {
    Io_Writer inner;
    u8 *buf;
    usize cap;
    usize len;
} Io_BufWriter;

Io_Writer iow_stdout(void);
Io_Writer iow_stderr(void);
Io_Reader ior_stdin(void);

i32 iw_write(Io_Writer w, String_View s);
i32 ir_read(Io_Reader r, u8 *buf, usize len, usize *out_n);

void      iobw_init(Io_BufWriter *bw, Io_Writer inner, u8 *buf, usize cap);
Io_Writer iobw_writer(Io_BufWriter *bw);
i32       iobw_flush(Io_BufWriter *bw);

#endif
