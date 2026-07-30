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

#include "io.h"

#if defined(_WIN32)
#include <windows.h>

static i32 fd_write(void *ctx, const u8 *data, usize len)
{
    DWORD written;

    if (ctx == NULL) {
        return -1;
    }

    if (!WriteFile((HANDLE)ctx, data, (DWORD)len, &written, NULL)) {
        return -1;
    }

    return (i32)written;
}

static i32 fd_read(void *ctx, u8 *buf, usize len, usize *out_n)
{
    DWORD nread;

    if (ctx == NULL) {
        return -1;
    }

    if (!ReadFile((HANDLE)ctx, buf, (DWORD)len, &nread, NULL)) {
        return -1;
    }

    *out_n = (usize)nread;
    return 0;
}

static void *stdout_raw(void)
{
    return (void *)GetStdHandle(STD_OUTPUT_HANDLE);
}

static void *stderr_raw(void)
{
    return (void *)GetStdHandle(STD_ERROR_HANDLE);
}

static void *stdin_raw(void)
{
    return (void *)GetStdHandle(STD_INPUT_HANDLE);
}

#else /* unix */
#include <unistd.h>

static i32 fd_write(void *ctx, const u8 *data, usize len)
{
    return (i32)write((int)(intptr_t)ctx, data, len);
}

static i32 fd_read(void *ctx, u8 *buf, usize len, usize *out_n)
{
    ssize_t n = read((int)(intptr_t)ctx, buf, len);
    if (n < 0) {
        return -1;
    }
    *out_n = (usize)n;
    return 0;
}

static void *stdout_raw(void)
{
    return (void *)(intptr_t)1;
}

static void *stderr_raw(void)
{
    return (void *)(intptr_t)2;
}

static void *stdin_raw(void)
{
    return (void *)(intptr_t)0;
}
#endif

static i32 buf_write(void *ctx, const u8 *data, usize len)
{
    Io_BufWriter *bw = (Io_BufWriter *)ctx;
    usize avail = bw->cap - bw->len;

    if (len <= avail) {
        usize i;
        for (i = 0; i < len; i++) {
            bw->buf[bw->len + i] = data[i];
        }
        bw->len += len;
        return (i32)len;
    }

    if (bw->len > 0) {
        i32 ret = bw->inner.write_fn(bw->inner.ctx, bw->buf, bw->len);
        if (ret < 0) {
            return ret;
        }
        bw->len = 0;
    }

    if (len >= bw->cap) {
        return bw->inner.write_fn(bw->inner.ctx, data, len);
    }

    {
        usize i;
        for (i = 0; i < len; i++) {
            bw->buf[i] = data[i];
        }
    }
    bw->len = len;
    return (i32)len;
}

// Public below

Io_Writer iow_stdout(void)
{
    Io_Writer w = {
        .ctx = stdout_raw(),
        .write_fn = fd_write,
    };
    return w;
}

Io_Writer iow_stderr(void)
{
    Io_Writer w = {
        .ctx = stderr_raw(),
        .write_fn = fd_write,
    };
    return w;
}

i32 iw_write(Io_Writer w, String_View s)
{
    return w.write_fn(w.ctx, s.ptr, s.len);
}

void iobw_init(Io_BufWriter *bw, Io_Writer inner, u8 *buf, usize cap)
{
    bw->inner = inner;
    bw->buf = buf;
    bw->cap = cap;
    bw->len = 0;
}

Io_Writer iobw_writer(Io_BufWriter *bw)
{
    Io_Writer w = {
        .ctx = bw,
        .write_fn = buf_write,
    };
    return w;
}

i32 iobw_flush(Io_BufWriter *bw)
{
    i32 ret;

    if (bw->len == 0) {
        return 0;
    }

    ret = bw->inner.write_fn(bw->inner.ctx, bw->buf, bw->len);
    if (ret >= 0) {
        bw->len = 0;
    }

    return ret;
}

Io_Reader ior_stdin(void)
{
    Io_Reader r = {
        .ctx = stdin_raw(),
        .read_fn = fd_read,
    };
    return r;
}

i32 ir_read(Io_Reader r, u8 *buf, usize len, usize *out_n)
{
    return r.read_fn(r.ctx, buf, len, out_n);
}
