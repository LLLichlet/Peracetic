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

#include "str.h"

static usize char_ptr_len(const u8 *ptr)
{
    if (ptr == NULL) {
        return (usize)-1;
    }

    usize len = 0;
    while (ptr[len] != 0) {
        len++;
    }

    return len;
}

String_View sv_from_slice(Slice s)
{
    String_View sv = {
        .ptr = s.ptr,
        .len = s.len,
    };
    return sv;
}

String_View sv_from_cstr(const u8 *ptr)
{
    String_View sv = {
        .ptr = ptr,
        .len = char_ptr_len(ptr),
    };
    return sv;
}

bool sv_is_null(String_View sv)
{
    return sv.ptr == NULL_SV.ptr && sv.len == NULL_SV.len;
}

bool sv_is_empty(String_View sv)
{
    return sv.len == 0;
}

bool sv_eq(String_View sv1, String_View sv2)
{
    return sv1.ptr == sv2.ptr && sv1.len == sv2.len;
}

bool sv_cmp(String_View sv1, String_View sv2)
{
    if (sv1.len != sv2.len) {
        return false;
    }

    return sv_starts_with(sv1, sv2);
}

bool sv_starts_with(String_View sv, String_View pre)
{
    if (pre.len > sv.len) {
        return false;
    }

    usize off = 0;
    while (off < pre.len && sv.ptr[off] == pre.ptr[off]) {
        off++;
    }

    return off == pre.len;
}

bool sv_ends_with(String_View sv, String_View suf)
{
    if (suf.len == 0) {
        return true;
    }

    if (suf.len > sv.len) {
        return false;
    }

    usize off = 1;
    while (off <= suf.len && sv.ptr[sv.len - off] == suf.ptr[suf.len - off]) {
        off++;
    }

    return off > suf.len;
}

String_View sv_slice(String_View sv, usize start, usize end)
{
    String_View s = {sv.ptr + start, end - start};
    return s;
}

String_View sv_strip_prefix(String_View sv, String_View pre)
{
    if (sv_starts_with(sv, pre)) {
        return sv_slice(sv, pre.len, sv.len);
    }

    return sv;
}

String_View sv_strip_suffix(String_View sv, String_View suf)
{
    if (sv_ends_with(sv, suf)) {
        return sv_slice(sv, 0, sv.len - suf.len);
    }

    return sv;
}

String_View sv_trim(String_View sv)
{
    usize start = 0;
    usize end = sv.len;

    while (start < end && sv.ptr[start] < 33u) {
        start++;
    }

    while (end > start && sv.ptr[end - 1] < 33u) {
        end--;
    }

    return sv_slice(sv, start, end);
}

usize sv_find(String_View sv, String_View pat)
{
    usize shift[256];
    usize i, pos, j;

    if (pat.len == 0) {
        return 0;
    }

    if (pat.len > sv.len) {
        return (usize)-1;
    }

    for (i = 0; i < 256; i++) {
        shift[i] = pat.len;
    }

    for (i = 0; i < pat.len - 1; i++) {
        shift[pat.ptr[i]] = pat.len - i - 1;
    }

    pos = 0;
    while (pos <= sv.len - pat.len) {
        j = pat.len - 1;
        while (j > 0 && pat.ptr[j] == sv.ptr[pos + j]) {
            j--;
        }

        if (j == 0 && pat.ptr[0] == sv.ptr[pos]) {
            return pos;
        }

        pos += shift[sv.ptr[pos + pat.len - 1]];
    }

    return (usize)-1;
}

bool sv_contains(String_View sv, String_View pat)
{
    return sv_find(sv, pat) != (usize)-1;
}
