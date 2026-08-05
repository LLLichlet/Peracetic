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
 * str.h — dynamic string buffer.
 *
 * String_Buffer is an owning, growable byte-string.  It holds a pointer to a
 * heap-allocated buffer, the current string length, the total capacity, and
 * the allocator that owns the backing memory.  Capacity grows automatically
 * via alloc_realloc when append operations would overflow.
 *
 * The sentinel NULL_SB (ptr == NULL, len == CAP == (usize)-1) represents an
 * invalid or failed-construction buffer.  Look before you leap using
 * sb_is_null(); do not pass NULL_SB to mutation functions — the results are
 * undefined.
 *
 * All mutation functions return bool: true on success, false when the
 * underlying allocator could not satisfy a growth request.  On failure the
 * buffer is left unchanged.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_STR_H
#define PERATIC_STR_H

#include "alloc.h"
#include "bool.h"
#include "int.h"
#include "io.h"
#include "sv.h"

/* ==========================================================================
 * INITIAL_CAP
 *
 * Default capacity for fresh buffers.  The first allocation issued by
 * sb_init() and sb_from_sv() requests this many bytes.
 * ========================================================================== */

#define INITIAL_CAP 16

/* ==========================================================================
 * String_Buffer
 *
 * Owning dynamic string backed by a polymorphic allocator.
 *
 * Fields
 *   ptr   — points to the first byte of the backing allocation.
 *   len   — number of meaningful bytes (the logical string length).
 *   cap   — total allocated bytes (len <= cap).
 *   alloc — the Alloc used to obtain and release memory.
 *
 * Remarks
 *   The buffer is NOT null-terminated.  Use sb_view() to obtain a
 *   String_View for read-only access, or append a '\0' manually if you
 *   need C-string interop.
 * ========================================================================== */

typedef struct {
    u8   *ptr;
    usize len;
    usize cap;
    Alloc alloc;
} String_Buffer;

/* ==========================================================================
 * NULL_SB
 *
 * Sentinel representing an invalid / failed String_Buffer.  Compare with
 * sb_is_null() — never compare fields directly.
 * ========================================================================== */

static const String_Buffer NULL_SB = {
    .ptr   = NULL,
    .len   = (usize)-1,
    .cap   = (usize)-1,
    .alloc = {NULL, NULL, NULL, NULL, NULL, NULL},
};

/* ==========================================================================
 * sb_init
 *
 * Constructs an empty String_Buffer with at least INITIAL_CAP bytes of
 * capacity.
 *
 * Parameters
 *   alloc - [in] allocator that will own the backing memory.
 *
 * Return Value
 *   An empty String_Buffer on success, or NULL_SB if allocation failed.
 *
 * Example
 *   GPA_Ctx gctx = {0};
 *   String_Buffer sb = sb_init(alloc_gpa(&gctx));
 *   if (sb_is_null(sb)) { ... handle failure ... }
 *
 * See Also
 *   sb_from_cstr, sb_from_sv, sb_is_null
 * ========================================================================== */

String_Buffer sb_init(Alloc alloc);

/* ==========================================================================
 * sb_from_cstr
 *
 * Constructs a String_Buffer containing a copy of a null-terminated C string.
 *
 * Parameters
 *   alloc - [in] allocator that will own the backing memory.
 *   ptr   - [in] pointer to a null-terminated byte string.  May be NULL.
 *
 * Return Value
 *   A String_Buffer holding a copy of the string (without the terminator),
 *   or NULL_SB if ptr is NULL or allocation failed.
 *
 * Remarks
 *   Delegates to sb_from_sv(sv_from_cstr(ptr)).  The resulting buffer does
 *   NOT include the '\0' terminator.
 *
 * See Also
 *   sb_from_sv, sb_init, sb_append_cstr
 * ========================================================================== */

String_Buffer sb_from_cstr(Alloc alloc, const u8 *ptr);

/* ==========================================================================
 * sb_from_sv
 *
 * Constructs a String_Buffer containing a copy of the bytes referenced by a
 * String_View.
 *
 * Parameters
 *   alloc - [in] allocator that will own the backing memory.
 *   sv    - [in] view of the bytes to copy.  May be NULL_SV.
 *
 * Return Value
 *   A String_Buffer holding a copy of the view's bytes, or NULL_SB if the
 *   view is NULL_SV or allocation failed.
 *
 * Remarks
 *   The allocated capacity is max(sv.len, INITIAL_CAP), giving empty
 *   buffers room for immediate appends.
 *
 * See Also
 *   sb_from_cstr, sb_init
 * ========================================================================== */

String_Buffer sb_from_sv(Alloc alloc, String_View sv);

/* ==========================================================================
 * sb_is_null
 *
 * Tests whether a String_Buffer equals the NULL_SB sentinel — i.e. it was
 * never successfully constructed or a previous operation left it in a
 * failed state.
 *
 * Parameters
 *   sb - [in] buffer to test.
 *
 * Return Value
 *   true  — sb.ptr == NULL and sb.len == (usize)-1.
 *   false — otherwise.
 *
 * Remarks
 *   NULL_SB is distinct from an empty buffer (ptr valid, len == 0).
 *   Use sb_is_empty() to test for zero-length content.
 *
 * See Also
 *   sb_is_empty, NULL_SB
 * ========================================================================== */

bool sb_is_null(String_Buffer sb);

/* ==========================================================================
 * sb_is_empty
 *
 * Tests whether a String_Buffer has zero content length.
 *
 * Parameters
 *   sb - [in] buffer to test.
 *
 * Return Value
 *   true  — sb.len == 0.
 *   false — sb.len > 0, or sb is NULL_SB (which has len == (usize)-1).
 *
 * Remarks
 *   Does NOT check for NULL_SB.  A freshly initialized buffer returns true;
 *   NULL_SB returns false because its len is (usize)-1, not 0.
 *
 * See Also
 *   sb_is_null
 * ========================================================================== */

bool sb_is_empty(String_Buffer sb);

/* ==========================================================================
 * sb_append_sv
 *
 * Appends the contents of a String_View to the end of the buffer.
 *
 * Parameters
 *   out - [in,out] buffer to append to.  Must be a valid (non-NULL_SB)
 *         String_Buffer.
 *   in  - [in] view of the bytes to append.  May be NULL_SV or empty —
 *         both are no-ops that return true.
 *
 * Return Value
 *   true  — append succeeded (or was a no-op).
 *   false — allocation failed during growth; buffer is unchanged.
 *
 * Remarks
 *   Grows capacity automatically via sb_reserve() when needed.  The growth
 *   strategy doubles the current capacity until the required size is met.
 *
 * See Also
 *   sb_append_cstr, sb_append_char, sb_reserve
 * ========================================================================== */

bool sb_append_sv(String_Buffer *out, String_View in);

/* ==========================================================================
 * sb_append_cstr
 *
 * Appends a null-terminated C string to the end of the buffer.
 *
 * Parameters
 *   out - [in,out] buffer to append to.
 *   ptr - [in] pointer to a null-terminated byte string.  May be NULL
 *         (no-op that returns true).
 *
 * Return Value
 *   true  — append succeeded (or was a no-op).
 *   false — allocation failed during growth; buffer is unchanged.
 *
 * Remarks
 *   Delegates to sb_append_sv(sv_from_cstr(ptr)).  The null terminator is
 *   NOT appended.
 *
 * See Also
 *   sb_append_sv, sb_from_cstr
 * ========================================================================== */

bool sb_append_cstr(String_Buffer *out, const u8 *ptr);

/* ==========================================================================
 * sb_append_char
 *
 * Appends a single byte to the end of the buffer.
 *
 * Parameters
 *   out - [in,out] buffer to append to.
 *   c   - [in] the byte to append.
 *
 * Return Value
 *   true  — append succeeded.
 *   false — allocation failed during growth; buffer is unchanged.
 *
 * Remarks
 *   This is a convenience wrapper around sb_reserve + write.  It does NOT
 *   append a null terminator — if you need C-string interop, append '\0'
 *   manually after building the string.
 *
 * See Also
 *   sb_append_sv, sb_append_cstr
 * ========================================================================== */

bool sb_append_char(String_Buffer *out, u8 c);

/* ==========================================================================
 * sb_reserve
 *
 * Ensures the buffer has at least len bytes of capacity.  If the current
 * capacity is already sufficient, this is a no-op.
 *
 * Parameters
 *   out - [in,out] buffer to reserve space in.
 *   len - [in] minimum capacity required, in bytes.
 *
 * Return Value
 *   true  — capacity >= len is guaranteed.
 *   false — allocation failed during growth; buffer is unchanged.
 *
 * Remarks
 *   The growth strategy doubles the current capacity until >= len.
 *   Existing content is preserved across reallocation (via alloc_realloc).
 *   Call this when you know the final size ahead of time to avoid repeated
 *   reallocations during a series of append calls.
 *
 * Example
 *   sb_reserve(&sb, 1024);  // ensure room for 1 KiB
 *   for (usize i = 0; i < 1024; i++) sb_append_char(&sb, 'x');
 *
 * See Also
 *   sb_append_sv, INITIAL_CAP
 * ========================================================================== */

bool sb_reserve(String_Buffer *out, usize len);

/* ==========================================================================
 * sb_view
 *
 * Returns a non-owning String_View over the buffer's content.
 *
 * Parameters
 *   sb - [in] buffer to view.
 *
 * Return Value
 *   A String_View with .ptr == sb.ptr and .len == sb.len.
 *
 * Remarks
 *   The returned view is invalidated by any subsequent mutation of the
 *   buffer (append, reserve) or deallocation of the backing memory.  Do
 *   not store a view and then mutate the buffer.
 *
 * Example
 *   String_View sv = sb_view(sb);
 *   iw_write(writer, sv);
 *
 * See Also
 *   String_View
 * ========================================================================== */

String_View sb_view(String_Buffer sb);

/* ==========================================================================
 * sb_writer
 *
 * Returns an Io_Writer that appends to a String_Buffer.
 *
 * Parameters
 *   sb - [in] pointer to a valid (non-NULL_SB) String_Buffer.
 *
 * Return Value
 *   An Io_Writer whose write_fn calls sb_append_sv().
 *
 * Remarks
 *   The String_Buffer must outlive any use of the returned Io_Writer.
 *   On allocation failure the writer returns -1; otherwise it returns
 *   the number of bytes written.
 *
 * Example
 *   String_Buffer sb = sb_init(alloc_gpa(&gctx));
 *   Io_Writer w = sb_writer(&sb);
 *   iw_write(w, sv_from_cstr("hello"));
 *
 * See Also
 *   sb_append_sv, iw_write
 * ========================================================================== */

Io_Writer sb_writer(String_Buffer *sb);

#endif
