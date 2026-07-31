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

static usize align_up(usize n, usize align)
{
    return (n + align - 1) & ~(align - 1);
}

// page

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
    u8 *ptr;

    (void)ctx;
    (void)align;

    usize n = align_up(len, page_sz());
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
    (void)align;

    usize n = align_up(new_len, page_sz());
    if (n == mem.len) return mem;

    Slice new_mem = page_alloc(ctx, n, align);
    if (!new_mem.ptr) return NULL_SLICE;

    usize copy_len = mem.len < n ? mem.len : n;
    for (usize i = 0; i < copy_len; i++) {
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
    u8 *ptr;

    (void)ctx;
    (void)align;

    usize n = align_up(len, page_sz());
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
    void *result;

    (void)ctx;
    (void)align;

    if (!mem.ptr) return false;

    usize n = align_up(new_len, page_sz());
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
    void *result;

    (void)ctx;
    (void)align;

    usize n = align_up(new_len, page_sz());
    if (n == mem.len) return mem;

    result = mremap(mem.ptr, (size_t)mem.len, (size_t)n, MREMAP_MAYMOVE);
    if (result == MAP_FAILED) return NULL_SLICE;

    return (Slice){.ptr = (u8 *)result, .len = n};
}
#endif

static void page_deinit(void *ctx)
{
    (void)ctx;
}

Alloc alloc_page(void)
{
    Alloc a = {
        .ctx = NULL,
        .alloc = page_alloc,
        .resize = page_resize,
        .remap = page_remap,
        .free = page_free,
        .deinit = page_deinit,
    };
    return a;
}

// arena

static Slice arena_alloc(void *ctx, usize len, usize align)
{
    Arena_Ctx* actx = (Arena_Ctx*)ctx;
    usize n = align_up(len, align);

    if (actx->init == NULL) {
        Slice pmem = alloc_alloc(alloc_page(), n + sizeof(Arena_Pg), align);
        if (pmem.ptr == NULL) {
            return NULL_SLICE;
        }

        Arena_Pg *pg = (Arena_Pg*)pmem.ptr;
        pg->next = NULL;
        pg->mem = pmem;
        pg->off = 0;

        actx->init = pg;
        actx->curr = pg;
    }

alloc:
    {
        usize needed = sizeof(Arena_Pg) + actx->curr->off;
        usize aligned = align_up(needed, align);
        actx->curr->off = aligned - sizeof(Arena_Pg);
    }

    if (actx->curr->mem.len >= sizeof(Arena_Pg) + actx->curr->off + n) {
        Slice mem = {
            .ptr = actx->curr->mem.ptr + sizeof(Arena_Pg) + actx->curr->off,
            .len = n
        };

        actx->curr->off += n;

        return mem;
    }

    {
        Slice pmem = alloc_alloc(alloc_page(), n + sizeof(Arena_Pg), align);
        if (pmem.ptr == NULL) {
            return NULL_SLICE;
        }

        Arena_Pg *pg = (Arena_Pg*)pmem.ptr;
        actx->curr->next = pg;
        pg->next = NULL;
        pg->mem = pmem;
        pg->off = 0;

        actx->curr = pg;
    }

    goto alloc;
}

static bool arena_resize(void *ctx, Slice mem, usize new_len, usize align)
{
    Arena_Ctx* actx = (Arena_Ctx*)ctx;
    usize n = align_up(new_len, align);

    if (actx->init == NULL) {
        return false;
    }

    if (mem.ptr != actx->curr->mem.ptr + sizeof(Arena_Pg) + actx->curr->off - mem.len) {
        return false;
    }

    actx->curr->off = actx->curr->off - mem.len + n;
    return true;
}

static Slice arena_remap(void *ctx, Slice mem, usize new_len, usize align)
{
    Arena_Ctx* actx = (Arena_Ctx*)ctx;

    if (actx->init == NULL) {
        return NULL_SLICE;
    }

    Slice new_mem = arena_alloc(ctx, new_len, align);

    if (new_mem.ptr == NULL) {
        return NULL_SLICE;
    }

    usize copy_len = mem.len < new_mem.len ? mem.len : new_mem.len;
    for (usize i = 0; i < copy_len; i++) {
        new_mem.ptr[i] = mem.ptr[i];
    }

    return new_mem;
}

static void arena_free(void *ctx, Slice mem, usize align)
{
    (void)ctx;
    (void)mem;
    (void)align;
}

static void arena_deinit(void *ctx)
{
    Arena_Ctx *actx = (Arena_Ctx *)ctx;
    Arena_Pg *pg = actx->init;

    while (pg != NULL) {
        Arena_Pg *next = pg->next;
        alloc_free(alloc_page(), pg->mem, 4096);
        pg = next;
    }

    actx->init = NULL;
    actx->curr = NULL;
}


Alloc alloc_arena(void *ctx)
{
    Alloc a = {
        .ctx = ctx,
        .alloc = arena_alloc,
        .resize = arena_resize,
        .remap = arena_remap,
        .free = arena_free,
        .deinit = arena_deinit,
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

void alloc_deinit(Alloc a)
{
    (*a.deinit)(a.ctx);
}
