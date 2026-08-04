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

#include "file.h"

#if defined(_WIN32)
#include <windows.h>

static i32 file_write_impl(void *ctx, const u8 *data, usize len)
{
    File *f = (File *)ctx;
    DWORD written;

    if (!WriteFile((HANDLE)f->os_handle, data, (DWORD)len, &written, NULL)) {
        return -1;
    }

    return (i32)written;
}

static i32 file_read_impl(void *ctx, u8 *buf, usize len, usize *out_n)
{
    File *f = (File *)ctx;
    DWORD nread;

    if (!ReadFile((HANDLE)f->os_handle, buf, (DWORD)len, &nread, NULL)) {
        return -1;
    }

    *out_n = (usize)nread;
    return 0;
}

i32 file_open(File *self, String_View path, i32 flags)
{
    DWORD access = 0;
    DWORD share = 0;
    DWORD disposition = 0;
    DWORD attr = FILE_ATTRIBUTE_NORMAL;
    HANDLE h;

    if (path.ptr[path.len] != '\0') {
        return -1;
    }

    if (flags & FILE_READ) {
        access |= GENERIC_READ;
        share |= FILE_SHARE_READ;
    }
    if (flags & FILE_WRITE) {
        access |= GENERIC_WRITE;
        share |= FILE_SHARE_WRITE;
    }

    if (flags & FILE_CREATE) {
        disposition = (flags & FILE_TRUNC) ? CREATE_ALWAYS : OPEN_ALWAYS;
    } else {
        disposition = (flags & FILE_TRUNC) ? TRUNCATE_EXISTING : OPEN_EXISTING;
    }

    h = CreateFileA((const char *)path.ptr, access, share,
                    NULL, disposition, attr, NULL);
    if (h == INVALID_HANDLE_VALUE) {
        return -1;
    }

    if (flags & FILE_APPEND) {
        SetFilePointer(h, 0, NULL, FILE_END);
    }

    self->os_handle = (void *)h;
    return 0;
}

void file_close(File *self)
{
    CloseHandle((HANDLE)self->os_handle);
}

#else /* unix */
#include <unistd.h>
#include <fcntl.h>

static i32 file_write_impl(void *ctx, const u8 *data, usize len)
{
    File *f = (File *)ctx;

    return (i32)write((int)(intptr_t)f->os_handle, data, len);
}

static i32 file_read_impl(void *ctx, u8 *buf, usize len, usize *out_n)
{
    File *f = (File *)ctx;
    ssize_t n;

    n = read((int)(intptr_t)f->os_handle, buf, len);
    if (n < 0) {
        return -1;
    }

    *out_n = (usize)n;
    return 0;
}

i32 file_open(File *self, String_View path, i32 flags)
{
    int oflag = 0;
    int fd;

    if (path.ptr[path.len] != '\0') {
        return -1;
    }

    if ((flags & FILE_READ) && (flags & FILE_WRITE)) {
        oflag = O_RDWR;
    } else if (flags & FILE_WRITE) {
        oflag = O_WRONLY;
    } else {
        oflag = O_RDONLY;
    }

    if (flags & FILE_CREATE) {
        oflag |= O_CREAT;
    }
    if (flags & FILE_TRUNC) {
        oflag |= O_TRUNC;
    }
    if (flags & FILE_APPEND) {
        oflag |= O_APPEND;
    }

    fd = open((const char *)path.ptr, oflag, 0644);
    if (fd < 0) {
        return -1;
    }

    self->os_handle = (void *)(intptr_t)fd;
    return 0;
}

void file_close(File *self)
{
    close((int)(intptr_t)self->os_handle);
}
#endif

// Public below

Io_Reader file_reader(File *self)
{
    Io_Reader r = {
        .ctx = self,
        .read_fn = file_read_impl,
    };
    return r;
}

Io_Writer file_writer(File *self)
{
    Io_Writer w = {
        .ctx = self,
        .write_fn = file_write_impl,
    };
    return w;
}
