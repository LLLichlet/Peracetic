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
 * str.h — string view operations.
 *
 * String_View is a non-owning reference to a contiguous sequence of u8 bytes.
 * It consists of a pointer and a length, making it safe to pass around without
 * null-terminator concerns.  No allocation is performed by any function in
 * this module — all operations return new views or boolean results.
 *
 * The sentinel value NULL_SV (ptr == NULL, len == (usize)-1) represents an
 * invalid or uninitialized view.  It is distinct from an empty string
 * (ptr != NULL, len == 0).
 *
 * Conventions:
 *   - sv_from_slice, sv_from_cstr, sv_is_null, sv_is_empty and sv_eq accept
 *     NULL_SV as input.  The other functions require the input views to point
 *     at valid memory; passing NULL_SV (or NULL data) to them is undefined
 *     behaviour, just like passing NULL to strlen.
 *   - Ranges are half-open [start, end).
 *   - Returned String_View values share ownership with the input — no copy occurs.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_STR_H
#define PERATIC_STR_H

#include "int.h"
#include "bool.h"
#include "slice.h"

/* ==========================================================================
 * String_View
 *
 * Non-owning reference to a byte sequence.  The pointed-to data must outlive
 * the view.
 * ========================================================================== */

typedef struct {
    const u8 *ptr; /* pointer to the first byte                */
    usize     len; /* number of bytes in the view              */
} String_View;

/* ==========================================================================
 * NULL_SV
 *
 * Sentinel representing an invalid / uninitialized String_View.
 * sv_is_null() is the canonical way to test for this value.
 * ========================================================================== */

static const String_View NULL_SV = {
    .ptr = NULL,
    .len = (usize)-1,
};

/* ==========================================================================
 * sv_from_slice
 *
 * Constructs a String_View from a Slice.  No data is copied — the view wraps
 * the same pointer and length.
 *
 * Parameters
 *   s - [in] source Slice.  May be NULL_SLICE.
 *
 * Return Value
 *   A String_View with .ptr == s.ptr and .len == s.len.
 *
 * See Also
 *   sv_from_cstr
 * ========================================================================== */

String_View sv_from_slice(Slice s);

/* ==========================================================================
 * sv_from_cstr
 *
 * Constructs a String_View from a null-terminated C string.
 *
 * Parameters
 *   ptr - [in] pointer to a null-terminated byte string.  May be NULL.
 *
 * Return Value
 *   A String_View covering the string excluding the null terminator.
 *   If ptr is NULL, the result is identical to NULL_SV (len == (usize)-1).
 *
 * Remarks
 *   This function computes the length by scanning for '\0', so it is O(n).
 *   The resulting view does NOT include the null terminator.
 *
 * See Also
 *   sv_from_slice
 * ========================================================================== */

String_View sv_from_cstr(const u8 *ptr);

/* ==========================================================================
 * sv_is_null
 *
 * Tests whether a String_View equals the NULL_SV sentinel.
 *
 * Parameters
 *   sv - [in] view to test.
 *
 * Return Value
 *   true  — sv.ptr == NULL and sv.len == (usize)-1.
 *   false — otherwise.
 *
 * Remarks
 *   NULL_SV is distinct from the empty string.  Use sv_is_empty() to test
 *   for a zero-length view.
 *
 * See Also
 *   sv_is_empty, NULL_SV
 * ========================================================================== */

bool sv_is_null(String_View sv);

/* ==========================================================================
 * sv_is_empty
 *
 * Tests whether a String_View has zero length.
 *
 * Parameters
 *   sv - [in] view to test.
 *
 * Return Value
 *   true  — sv.len == 0.
 *   false — sv.len > 0, or sv is NULL_SV (NULL_SV has len == (usize)-1).
 *
 * Remarks
 *   An empty string "" (ptr valid, len == 0) returns true.
 *   NULL_SV returns false — it represents "no string", not "empty string".
 *
 * See Also
 *   sv_is_null
 * ========================================================================== */

bool sv_is_empty(String_View sv);

/* ==========================================================================
 * sv_eq
 *
 * Pointer-identity equality.  Two views are equal only when they point to
 * the exact same memory range.
 *
 * Parameters
 *   sv1 - [in] first view.
 *   sv2 - [in] second view.
 *
 * Return Value
 *   true  — sv1.ptr == sv2.ptr AND sv1.len == sv2.len.
 *   false — otherwise, including when two different buffers contain the
 *           same byte sequence.
 *
 * Remarks
 *   This is a SHALLOW comparison — it compares pointers, not content.
 *   For content equality, use sv_cmp().
 *
 * Example
 *   u8 buf1[] = "hi";
 *   u8 buf2[] = "hi";
 *   String_View a = sv_from_cstr(buf1);
 *   String_View b = sv_from_cstr(buf2);
 *   sv_eq(a, b);   // false — distinct buffers, distinct pointers
 *   sv_cmp(a, b);  // true  — same content
 *
 * See Also
 *   sv_cmp
 * ========================================================================== */

bool sv_eq(String_View sv1, String_View sv2);

/* ==========================================================================
 * sv_cmp
 *
 * Content equality.  Compares the byte sequences of two views.
 *
 * Parameters
 *   sv1 - [in] first view.
 *   sv2 - [in] second view.
 *
 * Return Value
 *   true  — sv1 and sv2 have the same length and identical byte content.
 *   false — lengths differ, or a byte mismatch was found.
 *
 * Remarks
 *   Unlike sv_eq(), this function compares what the views point AT, not
 *   the pointers themselves.  Two views of separate buffers that happen to
 *   contain the same bytes will compare equal.
 *   Both views must point at valid memory — NULL_SV input is undefined
 *   behaviour (the sentinel's len == (usize)-1 passes the length check and
 *   the NULL pointer is then dereferenced).
 *
 * See Also
 *   sv_eq, sv_starts_with
 * ========================================================================== */

bool sv_cmp(String_View sv1, String_View sv2);

/* ==========================================================================
 * sv_starts_with
 *
 * Tests whether sv begins with the prefix pre.
 *
 * Parameters
 *   sv  - [in] the string to inspect.
 *   pre - [in] the prefix to test.  May be empty (returns true).
 *
 * Return Value
 *   true  — the first pre.len bytes of sv match pre.
 *   false — pre is longer than sv, or a byte mismatch was found.
 *
 * Remarks
 *   An empty prefix (pre.len == 0) always returns true, including when sv
 *   is NULL_SV or the empty string.
 *   For a non-empty pre, sv must point at valid memory — passing NULL_SV
 *   is undefined behaviour.
 *
 * See Also
 *   sv_ends_with, sv_strip_prefix
 * ========================================================================== */

bool sv_starts_with(String_View sv, String_View pre);

/* ==========================================================================
 * sv_ends_with
 *
 * Tests whether sv ends with the suffix suf.
 *
 * Parameters
 *   sv  - [in] the string to inspect.
 *   suf - [in] the suffix to test.  May be empty (returns true).
 *
 * Return Value
 *   true  — the last suf.len bytes of sv match suf, or suf is empty.
 *   false — suf is longer than sv, or a byte mismatch was found.
 *
 * Remarks
 *   An empty suffix (suf.len == 0) always returns true, including when sv
 *   is NULL_SV or the empty string.
 *   For a non-empty suf, sv must point at valid memory — passing NULL_SV
 *   is undefined behaviour.
 *
 * Example
 *   String_View sv  = sv_from_cstr((u8 *)"hello.txt");
 *   String_View ext = sv_from_cstr((u8 *)".txt");
 *   sv_ends_with(sv, ext);  // true
 *
 * See Also
 *   sv_starts_with, sv_strip_suffix
 * ========================================================================== */

bool sv_ends_with(String_View sv, String_View suf);

/* ==========================================================================
 * sv_slice
 *
 * Returns a sub-view covering the half-open range [start, end).
 *
 * Parameters
 *   sv    - [in] the string to slice.
 *   start - [in] byte offset of the first byte (inclusive).
 *   end   - [in] byte offset of the byte after the last (exclusive).
 *
 * Return Value
 *   A new String_View with .ptr == sv.ptr + start and .len == end - start.
 *
 * Remarks
 *   This function performs NO bounds checking.  The caller must ensure
 *   0 <= start <= end <= sv.len.  Out-of-range indices produce undefined
 *   behaviour.
 *
 * Example
 *   String_View sv  = sv_from_cstr((u8 *)"abcdef");
 *   String_View sub = sv_slice(sv, 1, 4);  // "bcd"
 *
 * See Also
 *   sv_strip_prefix, sv_strip_suffix
 * ========================================================================== */

String_View sv_slice(String_View sv, usize start, usize end);

/* ==========================================================================
 * sv_strip_prefix
 *
 * If sv starts with pre, returns a view with pre removed from the front.
 * Otherwise returns the original view unchanged.
 *
 * Parameters
 *   sv  - [in] the string to strip from.
 *   pre - [in] the prefix to remove.
 *
 * Return Value
 *   A new String_View without the prefix (on match), or sv (on mismatch).
 *
 * Remarks
 *   No data is copied — the returned view points into the original buffer.
 *
 * Example
 *   String_View sv  = sv_from_cstr((u8 *)"--verbose");
 *   String_View pre = sv_from_cstr((u8 *)"--");
 *   String_View arg = sv_strip_prefix(sv, pre);  // "verbose"
 *
 * See Also
 *   sv_starts_with, sv_strip_suffix
 * ========================================================================== */

String_View sv_strip_prefix(String_View sv, String_View pre);

/* ==========================================================================
 * sv_strip_suffix
 *
 * If sv ends with suf, returns a view with suf removed from the end.
 * Otherwise returns the original view unchanged.
 *
 * Parameters
 *   sv  - [in] the string to strip from.
 *   suf - [in] the suffix to remove.
 *
 * Return Value
 *   A new String_View without the suffix (on match), or sv (on mismatch).
 *
 * Remarks
 *   No data is copied — the returned view points into the original buffer.
 *
 * Example
 *   String_View sv  = sv_from_cstr((u8 *)"image.png");
 *   String_View suf = sv_from_cstr((u8 *)".png");
 *   String_View base = sv_strip_suffix(sv, suf);  // "image"
 *
 * See Also
 *   sv_ends_with, sv_strip_prefix
 * ========================================================================== */

String_View sv_strip_suffix(String_View sv, String_View suf);

/* ==========================================================================
 * sv_trim
 *
 * Trims leading and trailing whitespace / control characters from both ends
 * of the view.
 *
 * Parameters
 *   sv - [in] the string to trim.
 *
 * Return Value
 *   A new String_View with leading and trailing characters removed.
 *
 * Remarks
 *   Characters with ASCII value < 33 (space and all control characters:
 *   NUL, TAB, CR, LF, VT, FF, etc.) are considered whitespace.
 *   No data is copied — the returned view points into the original buffer.
 *   An all-whitespace string returns a zero-length view whose pointer is
 *   sv.ptr + sv.len (one past the end of the original data).
 *   sv must point at valid memory — NULL_SV input is undefined behaviour.
 *
 * Example
 *   String_View sv = sv_from_cstr((u8 *)"  hello\n");
 *   String_View t  = sv_trim(sv);  // "hello"
 *
 * See Also
 *   sv_strip_prefix, sv_strip_suffix
 * ========================================================================== */

String_View sv_trim(String_View sv);

/* ==========================================================================
 * sv_find
 *
 * Searches for the first occurrence of pat within sv using the
 * Boyer-Moore-Horspool algorithm.
 *
 * Parameters
 *   sv  - [in] the string (haystack) to search in.
 *   pat - [in] the pattern (needle) to search for.
 *
 * Return Value
 *   The byte offset of the first match, or (usize)-1 if not found.
 *   If pat is empty (pat.len == 0), returns 0.
 *
 * Remarks
 *   This is O(n·m) worst-case, but sublinear on typical inputs.
 *   sv must point at valid memory — NULL_SV input is undefined behaviour
 *   (except when pat is empty, which returns 0 without touching sv).
 *
 * Example
 *   String_View sv  = sv_from_cstr((u8 *)"hello world");
 *   String_View pat = sv_from_cstr((u8 *)"world");
 *   usize pos = sv_find(sv, pat);  // 6
 *
 * See Also
 *   sv_contains
 * ========================================================================== */

usize sv_find(String_View sv, String_View pat);

/* ==========================================================================
 * sv_contains
 *
 * Convenience wrapper: tests whether sv contains pat as a substring.
 *
 * Parameters
 *   sv  - [in] the string to search in.
 *   pat - [in] the pattern to search for.
 *
 * Return Value
 *   true  — pat was found within sv (or pat is empty).
 *   false — pat was not found.
 *
 * Remarks
 *   Equivalent to sv_find(sv, pat) != (usize)-1.
 *   An empty pattern always returns true.  sv must point at valid memory —
 *   NULL_SV input with a non-empty pattern is undefined behaviour.
 *
 * See Also
 *   sv_find
 * ========================================================================== */

bool sv_contains(String_View sv, String_View pat);

#endif
