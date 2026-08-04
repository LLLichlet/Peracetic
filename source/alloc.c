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
#define _GNU_SOURCE 1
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

// gpa

static usize gpa_szclass(usize len, usize align) {
    usize sz = len > GPA_MIN_SZ ? len : GPA_MIN_SZ;
    if (align > sz) sz = align;
    sz--;
    sz |= sz >> 1;
    sz |= sz >> 2;
    sz |= sz >> 4;
    sz |= sz >> 8;
    sz |= sz >> 16;
    sz |= sz >> 32;
    sz++;
    return sz;
}

static u32 gpa_clsidx(usize sz) {
    u32 idx = 0;
    while (sz > GPA_MIN_SZ) { sz >>= 1; idx++; }
    return idx;
}

static void gpa_carve(GPA_Ctx *ctx, usize blksz) {
    Alloc pg    = alloc_page();
    usize pg_sz = page_sz();
    Slice pgmem = alloc_alloc(pg, pg_sz, pg_sz);
    if (!pgmem.ptr) return;

    GPA_Pg *pg_hdr = (GPA_Pg *)pgmem.ptr;
    pg_hdr->next   = ctx->pglist;
    pg_hdr->mem    = pgmem;
    pg_hdr->blksz  = (u32)blksz;
    ctx->pglist    = pg_hdr;

    u32   idx  = gpa_clsidx(blksz);
    usize off  = align_up(sizeof(GPA_Pg), blksz);
    usize room = pgmem.len - off;
    usize n    = room / blksz;

    for (usize i = 0; i < n; i++) {
        Free_Blk *f = (Free_Blk *)(pgmem.ptr + off + i * blksz);
        f->next = ctx->free_lists[idx];
        ctx->free_lists[idx] = f;
    }
}

static Slice gpa_alloc(void *ctx, usize len, usize align) {
    GPA_Ctx *c = (GPA_Ctx *)ctx;
    usize sz   = gpa_szclass(len, align);

    if (sz > page_sz() / 2) {
        return alloc_alloc(alloc_page(), len, align);
    }

    u32 idx = gpa_clsidx(sz);

alloc:
    if (c->free_lists[idx]) {
        Free_Blk *blk = c->free_lists[idx];
        c->free_lists[idx] = blk->next;
        return (Slice){
            .ptr = (u8 *)blk,
            .len = sz
        };
    }

    gpa_carve(c, sz);
    if (c->free_lists[idx]) goto alloc;
    return NULL_SLICE;
}

static bool gpa_resize(void *ctx, Slice mem, usize new_len, usize align) {
    (void)ctx;
    (void)mem;
    (void)new_len;
    (void)align;
    return false;
}

static void gpa_free(void *ctx, Slice mem, usize align) {
    (void)align;
    if (!mem.ptr) return;

    usize sz = mem.len;
    if (sz > page_sz() / 2) {
        alloc_free(alloc_page(), mem, align);
        return;
    }

    GPA_Ctx *c = (GPA_Ctx *)ctx;
    u32 idx    = gpa_clsidx(sz);

    Free_Blk *blk  = (Free_Blk *)mem.ptr;
    blk->next      = c->free_lists[idx];
    c->free_lists[idx] = blk;
}

static Slice gpa_remap(void *ctx, Slice mem, usize new_len, usize align) {
    Slice new_mem = gpa_alloc(ctx, new_len, align);
    if (new_mem.ptr == NULL) return NULL_SLICE;

    usize copy_len = mem.len < new_mem.len ? mem.len : new_mem.len;
    for (usize i = 0; i < copy_len; i++) {
        new_mem.ptr[i] = mem.ptr[i];
    }

    gpa_free(ctx, mem, align);
    return new_mem;
}

static void gpa_deinit(void *ctx) {
    GPA_Ctx *c = (GPA_Ctx *)ctx;
    GPA_Pg  *pg = c->pglist;

    while (pg != NULL) {
        GPA_Pg *next = pg->next;
        alloc_free(alloc_page(), pg->mem, page_sz());
        pg = next;
    }

    c->pglist = NULL;
    for (u32 i = 0; i < GPA_NUM_CLS; i++) {
        c->free_lists[i] = NULL;
    }
}

Alloc alloc_gpa(void *ctx) {
    Alloc a = {
        .ctx    = ctx,
        .alloc  = gpa_alloc,
        .resize = gpa_resize,
        .remap  = gpa_remap,
        .free   = gpa_free,
        .deinit = gpa_deinit,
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

Slice alloc_realloc(Alloc a, Slice mem, usize new_len, usize align)
{
    if (alloc_resize(a, mem, new_len, align))
    {
        return mem;
    }

    Slice new_mem = alloc_remap(a, mem, new_len, align);
    if (new_mem.ptr != NULL)
    {
        return new_mem;
    }

    new_mem = alloc_alloc(a, new_len, align);
    if (new_mem.ptr == NULL)
    {
        return NULL_SLICE;
    }

    usize copy_len = mem.len < new_mem.len ? mem.len : new_mem.len;
    for (usize i = 0; i < copy_len; i++)
    {
        new_mem.ptr[i] = mem.ptr[i];
    }

    alloc_free(a, mem, align);
    return new_mem;
}

void alloc_free(Alloc a, Slice mem, usize align)
{
    (*a.free)(a.ctx, mem, align);
}

void alloc_deinit(Alloc a)
{
    (*a.deinit)(a.ctx);
}
