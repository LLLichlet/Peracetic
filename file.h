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
 * file.h — file I/O.
 *
 * Provides a File type for reading and writing files through the OS, and
 * exposes file_reader() / file_writer() to obtain Io_Reader / Io_Writer
 * interfaces compatible with the rest of the I/O subsystem.
 *
 * The File wraps a raw OS handle (HANDLE on Windows, file descriptor on
 * Unix) and must be opened before use and closed when done.  The returned
 * Io_Reader and Io_Writer are value types that reference the File — the
 * File must outlive them.
 *
 * Path strings passed to file_open() must be null-terminated.  In
 * practice this means paths from sv_from_cstr() or string literals.
 *
 * Cross-platform design follows the same #if defined(_WIN32) / #else
 * pattern established in io.c.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_FILE_H
#define PERATIC_FILE_H

#include "int.h"
#include "str.h"
#include "io.h"

/* ==========================================================================
 * FILE_READ, FILE_WRITE, FILE_APPEND, FILE_CREATE, FILE_TRUNC
 *
 * Flags for file_open().  These can be combined with bitwise OR.
 *
 *   FILE_READ              — open for reading.
 *   FILE_WRITE             — open for writing.
 *   FILE_CREATE            — create the file if it does not exist.
 *   FILE_TRUNC             — truncate the file to zero length on open.
 *   FILE_APPEND            — seek to end before each write.
 *
 * Common combinations:
 *   file_open(&f, sv_from_cstr("data.txt"), FILE_READ)
 *   file_open(&f, sv_from_cstr("out.txt"),  FILE_WRITE | FILE_CREATE | FILE_TRUNC)
 *   file_open(&f, sv_from_cstr("log.txt"),  FILE_WRITE | FILE_CREATE | FILE_APPEND)
 * ========================================================================== */

#define FILE_READ   (1 << 0)
#define FILE_WRITE  (1 << 1)
#define FILE_APPEND (1 << 2)
#define FILE_CREATE (1 << 3)
#define FILE_TRUNC  (1 << 4)

/* ==========================================================================
 * File
 *
 * An open file handle.  Call file_open() to acquire, file_close() to
 * release.  Use file_reader() / file_writer() to obtain the corresponding
 * Io_Reader / Io_Writer interface.
 * ========================================================================== */

typedef struct {
    void *os_handle;  /* OS-native handle (HANDLE or fd)                    */
} File;

/* ==========================================================================
 * file_open
 *
 * Opens a file at the given path with the specified flags.
 *
 * Parameters
 *   self  - [out] file handle to initialise.
 *   path  - [in]  path to the file.  MUST be null-terminated (i.e.
 *           path.ptr[path.len] == '\0').  Typically obtained from
 *           sv_from_cstr().
 *   flags - [in]  bitwise OR of FILE_READ, FILE_WRITE, FILE_APPEND,
 *           FILE_CREATE, and/or FILE_TRUNC.
 *
 * Return Value
 *   0 on success, or -1 on failure.
 *
 * Remarks
 *   If path is not null-terminated the function returns -1.
 *   Opening an already-open File produces undefined behaviour.
 *   On Unix, created files are given mode 0644 (rw-r--r--).
 *
 * See Also
 *   file_close, file_reader, file_writer
 * ========================================================================== */

i32 file_open(File *self, String_View path, i32 flags);

/* ==========================================================================
 * file_close
 *
 * Closes a file previously opened with file_open().
 *
 * Parameters
 *   self - [in] the file to close.
 *
 * Remarks
 *   Closing an already-closed File produces undefined behaviour.
 *   Any Io_Reader / Io_Writer obtained from this File become invalid
 *   after close.
 *
 * See Also
 *   file_open
 * ========================================================================== */

void file_close(File *self);

/* ==========================================================================
 * file_reader
 *
 * Returns an Io_Reader backed by this file.
 *
 * Parameters
 *   self - [in] an open File.
 *
 * Return Value
 *   An Io_Reader that reads from the file.
 *
 * Remarks
 *   The returned reader is a value type; it holds a pointer to self.
 *   self must outlive any use of the reader.
 *
 * See Also
 *   file_writer, ir_read, ior_stdin
 * ========================================================================== */

Io_Reader file_reader(File *self);

/* ==========================================================================
 * file_writer
 *
 * Returns an Io_Writer backed by this file.
 *
 * Parameters
 *   self - [in] an open File.
 *
 * Return Value
 *   An Io_Writer that writes to the file.
 *
 * Remarks
 *   The returned writer is a value type; it holds a pointer to self.
 *   self must outlive any use of the writer.
 *   Can be used as the inner writer of an Io_BufWriter for buffered
 *   file output.
 *
 * See Also
 *   file_reader, iw_write, iow_stdout, Io_BufWriter
 * ========================================================================== */

Io_Writer file_writer(File *self);

#endif
