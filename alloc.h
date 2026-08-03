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
 * alloc.h — polymorphic allocator interface.
 *
 * Alloc is a vtable-style abstraction over memory allocation.  Every
 * allocator exposes five operations — alloc, resize, remap, free, deinit —
 * implemented as function pointers stored in the struct.  This allows
 * allocation strategy to be chosen at runtime without conditional logic
 * at every call site.
 *
 * Three built-in allocators are provided:
 *   - alloc_gpa()   — general-purpose allocator.
 *   - alloc_arena() — bump-pointer arena; free is a no-op, memory is
 *                     reclaimed in bulk at deinit.
 *   - alloc_page()  — OS page-granularity allocator (VirtualAlloc / mmap).
 *
 * The dispatch functions (alloc_alloc, alloc_resize, alloc_remap, alloc_free,
 * alloc_deinit) simply forward to the vtable entries, keeping call sites
 * independent of the concrete strategy.
 *
 * NULL_SLICE is returned by alloc_alloc and alloc_remap to signal allocation
 * failure.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_ALLOC_H
#define PERATIC_ALLOC_H

#include "bool.h"
#include "int.h"
#include "slice.h"

/* ==========================================================================
 * Alloc
 *
 * Polymorphic allocator vtable.  Every field is a function pointer that
 * receives `ctx` as its first argument — the concrete allocator's private
 * state.
 * ========================================================================== */

typedef struct {
    void  *ctx;   /* opaque context pointer (e.g. Arena_Ctx *)  */
    Slice (*alloc)(void *ctx, usize len, usize align);                 /* fresh allocation      */
    bool  (*resize)(void *ctx, Slice mem, usize new_len, usize align); /* in-place resize       */
    Slice (*remap)(void *ctx, Slice mem, usize new_len, usize align);  /* relocate+copy         */
    void  (*free)(void *ctx, Slice mem, usize align);                  /* release allocation    */
    void  (*deinit)(void *ctx);                                        /* destroy allocator     */
} Alloc;

/* ==========================================================================
 * Arena_Pg
 *
 * A single page in the arena's linked list.  mem.ptr points to the raw
 * OS allocation; off tracks how many bytes have been consumed from this
 * page.
 *
 * Callers do not interact with this type directly — it is managed entirely
 * by the arena allocator.
 * ========================================================================== */

typedef struct Arena_Pg Arena_Pg;
struct Arena_Pg {
    Arena_Pg *next; /* next page in the chain                  */
    Slice mem;      /* raw OS allocation backing this page     */
    usize off;      /* byte offset of the next free slot       */
};

/* ==========================================================================
 * Arena_Ctx
 *
 * Arena allocator state.  init points to the first allocated page;
 * curr points to the page currently being filled.  All fields are managed
 * by the arena routines — the user only provides a zeroed instance to
 * alloc_arena().
 * ========================================================================== */

typedef struct {
    Arena_Pg *init; /* first page in the chain                 */
    Arena_Pg *curr; /* current (active) page                   */
} Arena_Ctx;

/* ==========================================================================
 * Free_Blk
 *
 * Intrusive free-block node for the general-purpose allocator.  When a
 * block is free, its first bytes store a pointer to the next free block
 * in the same size class.  When the block is in use, the same memory
 * holds user data — they are mutually exclusive.
 * ========================================================================== */

typedef struct Free_Blk Free_Blk;
struct Free_Blk {
    Free_Blk *next;
};

/* ==========================================================================
 * GPA_Pg
 *
 * A page carved into equal-sized blocks for a single size class.  All
 * GPA_Pg nodes are chained together so deinit can release every page
 * in one walk.
 * ========================================================================== */

typedef struct GPA_Pg GPA_Pg;
struct GPA_Pg {
    GPA_Pg *next;
    Slice   mem;
    u32     blksz;
};

#define GPA_MIN_SZ   16
#define GPA_NUM_CLS  12

/* ==========================================================================
 * GPA_Ctx
 *
 * General-purpose allocator state.  free_lists[] holds one per-size-class
 * intrusive free list; pglist chains every allocated page for bulk release
 * at deinit time.  Caller zero-initialises an instance and passes it to
 * alloc_gpa().
 * ========================================================================== */

typedef struct {
    Free_Blk *free_lists[GPA_NUM_CLS];
    GPA_Pg   *pglist;
} GPA_Ctx;

/* ==========================================================================
 * alloc_alloc
 *
 * Dispatches to the concrete allocator's alloc() vtable entry.
 *
 * Parameters
 *   a     - [in] allocator to use.
 *   len   - [in] requested size in bytes.
 *   align - [in] alignment requirement (must be a power of two).
 *
 * Return Value
 *   A Slice covering the allocated memory on success, or NULL_SLICE on
 *   failure.
 *
 * See Also
 *   alloc_remap, alloc_free
 * ========================================================================== */

Slice alloc_alloc(Alloc a, usize len, usize align);

/* ==========================================================================
 * alloc_resize
 *
 * Dispatches to the concrete allocator's resize() vtable entry.  Attempts
 * to grow or shrink an existing allocation in place.
 *
 * Parameters
 *   a       - [in] allocator that owns mem.
 *   mem     - [in] the allocation to resize.
 *   new_len - [in] desired new size in bytes.
 *   align   - [in] alignment requirement (must be a power of two).
 *
 * Return Value
 *   true  — the allocation was resized in place.
 *   false — in-place resize is not possible; the caller should fall back
 *           to alloc_remap().
 *
 * Remarks
 *   Not every allocator supports this operation (page can resize via
 *   mremap on Linux; arena can only resize the most recent allocation;
 *   GPA always returns false).
 *
 * See Also
 *   alloc_remap
 * ========================================================================== */

bool alloc_resize(Alloc a, Slice mem, usize new_len, usize align);

/* ==========================================================================
 * alloc_remap
 *
 * Dispatches to the concrete allocator's remap() vtable entry.  Allocates
 * a new block of new_len bytes, copies the contents of mem into it, and
 * frees the old block.
 *
 * Parameters
 *   a       - [in] allocator that owns mem.
 *   mem     - [in] the allocation to relocate.
 *   new_len - [in] desired new size in bytes.
 *   align   - [in] alignment requirement (must be a power of two).
 *
 * Return Value
 *   A Slice covering the new allocation on success, or NULL_SLICE on
 *   failure (in which case mem is left untouched).
 *
 * Remarks
 *   This is a safe fallback when alloc_resize() returns false.
 *   Only min(mem.len, new_len) bytes are copied.
 *
 * See Also
 *   alloc_resize, alloc_alloc
 * ========================================================================== */

Slice alloc_remap(Alloc a, Slice mem, usize new_len, usize align);

/* ==========================================================================
 * alloc_realloc
 *
 * Tries to resize an allocation through three strategies in order:
 *   1. alloc_resize — in-place grow/shrink.
 *   2. alloc_remap — relocate the block, possibly with OS assistance
 *      (e.g. mremap on Linux).
 *   3. alloc + copy + free — brute-force fallback: allocate a fresh
 *      block, copy the old contents, then free the old block.
 *
 * Each stage only runs if the previous one fails.  If all three fail,
 * NULL_SLICE is returned and the original memory is left untouched.
 *
 * Parameters
 *   a       - [in] allocator that owns mem.
 *   mem     - [in] the allocation to resize.
 *   new_len - [in] desired new size in bytes.
 *   align   - [in] alignment requirement (must be a power of two).
 *
 * Return Value
 *   A Slice covering the (possibly relocated) memory on success, or
 *   NULL_SLICE on failure (in which case mem is still valid).
 *
 * Remarks
 *   Only min(mem.len, new_len) bytes are preserved across relocation.
 *   If mem.ptr is NULL this behaves like alloc_alloc (stage 1 and 2 are
 *   skipped automatically because they require a valid allocation).
 *
 * See Also
 *   alloc_alloc, alloc_resize, alloc_remap, alloc_free
 * ========================================================================== */

Slice alloc_realloc(Alloc a, Slice mem, usize new_len, usize align);

/* ==========================================================================
 * alloc_free
 *
 * Dispatches to the concrete allocator's free() vtable entry.
 *
 * Parameters
 *   a     - [in] allocator that owns mem.
 *   mem   - [in] the allocation to release.
 *   align - [in] alignment that was used when mem was allocated.
 *
 * Remarks
 *   The arena allocator's free() is a no-op — memory is only reclaimed
 *   when alloc_deinit() is called.
 *
 * See Also
 *   alloc_alloc, alloc_deinit
 * ========================================================================== */

void alloc_free(Alloc a, Slice mem, usize align);

/* ==========================================================================
 * alloc_deinit
 *
 * Dispatches to the concrete allocator's deinit() vtable entry.  Destroys
 * the allocator and releases all resources it holds.
 *
 * Parameters
 *   a - [in] allocator to destroy.
 *
 * Remarks
 *   After this call, all memory obtained from the allocator becomes
 *   invalid.  The allocator object itself remains valid (it is a value
 *   type) but further calls through it produce undefined behaviour.
 *
 * See Also
 *   alloc_arena, alloc_page
 * ========================================================================== */

void alloc_deinit(Alloc a);

/* ==========================================================================
 * alloc_gpa
 *
 * Returns a general-purpose allocator backed by size-class free lists.
 * Small allocations are carved from OS pages and recycled via intrusive
 * Free_Blk chains; allocations larger than half the system page size are
 * forwarded directly to alloc_page().
 *
 * Parameters
 *   ctx - [in,out] pointer to a zero-initialized GPA_Ctx.  The GPA stores
 *         its internal state here; the caller must keep this object alive
 *         for the lifetime of the allocator.
 *
 * Return Value
 *   An Alloc suitable for arbitrary allocation patterns.
 *
 * Example
 *   GPA_Ctx gctx = {0};
 *   Alloc g = alloc_gpa(&gctx);
 *   Slice buf = alloc_alloc(g, 1024, 8);
 *   alloc_free(g, buf, 8);
 *   alloc_deinit(g);
 *
 * See Also
 *   alloc_arena, alloc_page
 * ========================================================================== */

Alloc alloc_gpa(void *ctx);

/* ==========================================================================
 * alloc_arena
 *
 * Returns a bump-pointer arena allocator.  Memory is allocated sequentially
 * from OS pages and released in bulk at deinit time.
 *
 * Parameters
 *   ctx - [in,out] pointer to a zero-initialized Arena_Ctx.  The arena
 *         stores its internal state here; the caller must keep this object
 *         alive for the lifetime of the allocator.
 *
 * Return Value
 *   An Alloc backed by the given Arena_Ctx.
 *
 * Remarks
 *   free() is a no-op — individual allocations cannot be freed.
 *   resize() only succeeds when called on the most recent allocation from
 *   the current page.
 *   remap() does NOT attempt an in-place resize first; it always allocates
 *   a fresh block and copies the old contents.
 *
 * Example
 *   Arena_Ctx actx = {0};
 *   Alloc a = alloc_arena(&actx);
 *   Slice buf = alloc_alloc(a, 1024, 8);
 *   // ... use buf ...
 *   alloc_deinit(a);  // all pages released here
 *
 * See Also
 *   alloc_gpa, alloc_page, alloc_deinit
 * ========================================================================== */

Alloc alloc_arena(void *ctx);

/* ==========================================================================
 * alloc_page
 *
 * Returns an OS page-granularity allocator.  On Windows this uses
 * VirtualAlloc / VirtualFree; on Unix it uses mmap / munmap / mremap.
 *
 * Return Value
 *   An Alloc backed by whole-page allocations.
 *
 * Remarks
 *   Requested sizes are rounded up to the system page size (typically 4 KiB
 *   on Windows, getconf PAGESIZE on Unix).  This allocator is suitable for
 *   very large allocations or as a backing store for arenas.
 *   On Linux, resize() delegates to mremap and may succeed; on Windows it
 *   always returns false.
 *
 * See Also
 *   alloc_gpa, alloc_arena
 * ========================================================================== */

Alloc alloc_page(void);

#endif
