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

#include "alloc.h"

// page

static usize align_up(usize n, usize align)
{
    return (n + align - 1) & ~(align - 1);
}

#if defined(_WIN32)
#include <windows.h>

static usize page_sz(void)
{
    SYSTEM_INFO si;
    GetSystemInfo(&si);
    return (usize)si.dwPageSize;
}

static Slice page_alloc(void *ctx, usize len, usize align)
{
    usize n;
    u8 *ptr;

    (void)ctx;
    (void)align;

    n = align_up(len, page_sz());
    ptr = (u8 *)VirtualAlloc(
            NULL,
            (SIZE_T)n,
            MEM_COMMIT | MEM_RESERVE,
            PAGE_READWRITE
        );

    return (Slice){.ptr = ptr, .len = ptr ? n : 0};
}

static bool page_resize(void *ctx, Slice mem, usize new_len, usize align)
{
    (void)ctx;
    (void)mem;
    (void)new_len;
    (void)align;
    return false;
}

static void page_free(void *ctx, Slice mem, usize align)
{
    (void)ctx;
    (void)align;

    if (!mem.ptr) return;
    VirtualFree((LPVOID)mem.ptr, 0, MEM_RELEASE);
}

static Slice page_remap(void *ctx, Slice mem, usize new_len, usize align)
{
    usize n, copy_len, i;
    Slice new_mem;

    (void)align;

    n = align_up(new_len, page_sz());
    if (n == mem.len) return mem;

    new_mem = page_alloc(ctx, n, align);
    if (!new_mem.ptr) return NULL_SLICE;

    copy_len = mem.len < n ? mem.len : n;
    for (i = 0; i < copy_len; i++) {
        new_mem.ptr[i] = mem.ptr[i];
    }

    page_free(ctx, mem, align);
    return new_mem;
}

#else /* unix */
#include <sys/mman.h>
#include <unistd.h>

#ifndef MAP_ANONYMOUS
#define MAP_ANONYMOUS MAP_ANON
#endif

static usize page_sz(void)
{
    long sz = sysconf(_SC_PAGESIZE);
    return (usize)(sz > 0 ? sz : 4096);
}

static Slice page_alloc(void *ctx, usize len, usize align)
{
    usize n;
    u8 *ptr;

    (void)ctx;
    (void)align;

    n = align_up(len, page_sz());
    ptr = (u8 *)mmap(
            NULL,
            (size_t)n,
            PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS,
            -1,
            0
        );
    if (ptr == MAP_FAILED) ptr = NULL;

    return (Slice){.ptr = ptr, .len = ptr ? n : 0};
}

static bool page_resize(void *ctx, Slice mem, usize new_len, usize align)
{
    usize n;
    void *result;

    (void)ctx;
    (void)align;

    if (!mem.ptr) return false;

    n = align_up(new_len, page_sz());
    if (n == mem.len) return true;

    result = mremap(mem.ptr, (size_t)mem.len, (size_t)n, 0);
    return result != MAP_FAILED;
}

static void page_free(void *ctx, Slice mem, usize align)
{
    (void)ctx;
    (void)align;

    if (!mem.ptr) return;
    munmap(mem.ptr, (size_t)mem.len);
}

static Slice page_remap(void *ctx, Slice mem, usize new_len, usize align)
{
    usize n;
    void *result;

    (void)ctx;
    (void)align;

    n = align_up(new_len, page_sz());
    if (n == mem.len) return mem;

    result = mremap(mem.ptr, (size_t)mem.len, (size_t)n, MREMAP_MAYMOVE);
    if (result == MAP_FAILED) return NULL_SLICE;

    return (Slice){.ptr = (u8 *)result, .len = n};
}
#endif

Alloc alloc_page(void)
{
    Alloc a = {
        .ctx = NULL,
        .alloc = page_alloc,
        .resize = page_resize,
        .remap = page_remap,
        .free = page_free,
    };
    return a;
}

// dispatch

Slice alloc_alloc(Alloc a, usize len, usize align)
{
    return (*a.alloc)(a.ctx, len, align);
}

bool alloc_resize(Alloc a, Slice mem, usize new_len, usize align)
{
    return (*a.resize)(a.ctx, mem, new_len, align);
}

Slice alloc_remap(Alloc a, Slice mem, usize new_len, usize align)
{
    return (*a.remap)(a.ctx, mem, new_len, align);
}

void alloc_free(Alloc a, Slice mem, usize align)
{
    (*a.free)(a.ctx, mem, align);
}
