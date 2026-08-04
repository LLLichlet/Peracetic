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

/*
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * |  P e r a c e t i c                                                         |
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 * io.h — polymorphic I/O abstraction.
 *
 * Provides type-safe writer and reader interfaces with a vtable-style
 * dispatch pattern similar to alloc.h.  Io_Writer wraps a write_fn + context
 * pair; Io_Reader wraps a read_fn + context pair.  Concrete backends exist
 * for the standard streams (stdout, stderr, stdin) and for buffered output
 * via Io_BufWriter.
 *
 * The design avoids direct dependence on <stdio.h> — on Windows the backend
 * uses WriteFile/ReadFile, and on Unix it uses write/read directly.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_IO_H
#define PERATIC_IO_H

#include "int.h"
#include "str.h"

/* ==========================================================================
 * Io_Writer
 *
 * Polymorphic output writer.  write_fn receives the opaque ctx pointer
 * and a byte buffer; it returns the number of bytes written on success,
 * or a negative value on error.
 * ========================================================================== */

typedef struct {
    void *ctx;                                            /* opaque backend state     */
    i32 (*write_fn)(void *ctx, const u8 *data, usize len); /* write callback           */
} Io_Writer;

/* ==========================================================================
 * Io_Reader
 *
 * Polymorphic input reader.  read_fn receives the opaque ctx pointer, a
 * destination buffer, a maximum byte count, and a pointer to store the
 * number of bytes actually read.
 * ========================================================================== */

typedef struct {
    void *ctx;                                                   /* opaque backend state     */
    i32 (*read_fn)(void *ctx, u8 *buf, usize len, usize *out_n);  /* read callback            */
} Io_Reader;

/* ==========================================================================
 * Io_BufWriter
 *
 * Buffered writer that accumulates writes into a user-provided buffer and
 * flushes to the underlying Io_Writer when the buffer is full or when
 * iobw_flush() is called explicitly.
 *
 * Fields
 *   inner — the downstream writer that receives flushed data.
 *   buf   — user-provided byte buffer for accumulation.
 *   cap   — capacity of buf in bytes.
 *   len   — number of bytes currently buffered.
 * ========================================================================== */

typedef struct {
    Io_Writer inner; /* downstream writer                       */
    u8 *buf;         /* user-provided buffer                    */
    usize cap;       /* buf capacity in bytes                   */
    usize len;       /* buffered byte count                     */
} Io_BufWriter;

/* ==========================================================================
 * iow_stdout
 *
 * Returns an Io_Writer bound to the process's standard output stream.
 *
 * Return Value
 *   An Io_Writer that writes to stdout.
 *
 * See Also
 *   iow_stderr, ior_stdin
 * ========================================================================== */

Io_Writer iow_stdout(void);

/* ==========================================================================
 * iow_stderr
 *
 * Returns an Io_Writer bound to the process's standard error stream.
 *
 * Return Value
 *   An Io_Writer that writes to stderr.
 *
 * See Also
 *   iow_stdout
 * ========================================================================== */

Io_Writer iow_stderr(void);

/* ==========================================================================
 * ior_stdin
 *
 * Returns an Io_Reader bound to the process's standard input stream.
 *
 * Return Value
 *   An Io_Reader that reads from stdin.
 *
 * See Also
 *   iow_stdout, ir_read
 * ========================================================================== */

Io_Reader ior_stdin(void);

/* ==========================================================================
 * iw_write
 *
 * Writes a String_View to the given writer.
 *
 * Parameters
 *   w - [in] writer to write to.
 *   s - [in] the data to write.
 *
 * Return Value
 *   Number of bytes written on success, or a negative value on error.
 *
 * Remarks
 *   This is a convenience wrapper that forwards directly to w.write_fn.
 *   On a buffered writer (Io_BufWriter), the data may not be flushed
 *   immediately — call iobw_flush() to force a flush when needed.
 *
 * See Also
 *   iobw_writer, iobw_flush
 * ========================================================================== */

i32 iw_write(Io_Writer w, String_View s);

/* ==========================================================================
 * ir_read
 *
 * Reads up to len bytes from the given reader into buf.
 *
 * Parameters
 *   r     - [in] reader to read from.
 *   buf   - [out] destination buffer.
 *   len   - [in] maximum number of bytes to read.
 *   out_n - [out] receives the number of bytes actually read.
 *
 * Return Value
 *   0 on success (with *out_n set), or a negative value on error.
 *
 * See Also
 *   ior_stdin
 * ========================================================================== */

i32 ir_read(Io_Reader r, u8 *buf, usize len, usize *out_n);

/* ==========================================================================
 * iobw_init
 *
 * Initialises a buffered writer with the given inner writer and buffer.
 *
 * Parameters
 *   bw    - [out] pointer to the Io_BufWriter to initialise.
 *   inner - [in]  the downstream writer that will receive flushed data.
 *   buf   - [in]  user-provided byte buffer for accumulation.
 *   cap   - [in]  capacity of buf in bytes.
 *
 * Remarks
 *   The buffer must remain valid for the lifetime of the Io_BufWriter.
 *   After init, use iobw_writer() to obtain an Io_Writer that can be
 *   passed to any function accepting an Io_Writer.
 *
 * See Also
 *   iobw_writer, iobw_flush
 * ========================================================================== */

void iobw_init(Io_BufWriter *bw, Io_Writer inner, u8 *buf, usize cap);

/* ==========================================================================
 * iobw_writer
 *
 * Returns an Io_Writer whose write_fn targets the given buffered writer.
 *
 * Parameters
 *   bw - [in] pointer to an initialised Io_BufWriter.
 *
 * Return Value
 *   An Io_Writer that buffers writes through bw.
 *
 * See Also
 *   iobw_init, iobw_flush
 * ========================================================================== */

Io_Writer iobw_writer(Io_BufWriter *bw);

/* ==========================================================================
 * iobw_flush
 *
 * Flushes any buffered data to the underlying inner writer.
 *
 * Parameters
 *   bw - [in,out] pointer to the buffered writer to flush.
 *
 * Return Value
 *   0 if the buffer was empty (nothing to flush).
 *   Number of bytes written on success (buffer is cleared).
 *   Negative value on error (buffer contents are preserved).
 *
 * Remarks
 *   Call this before destroying the buffer or when timely delivery to
 *   the inner writer is required (e.g. before reading user input after
 *   a prompt).
 *
 * See Also
 *   iobw_init, iobw_writer
 * ========================================================================== */

i32 iobw_flush(Io_BufWriter *bw);

#endif
