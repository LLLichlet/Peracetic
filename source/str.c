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

static usize grow_cap(usize cur_cap, usize needed)
{
    usize cap = cur_cap > 0 ? cur_cap : INITIAL_CAP;
    while (cap < needed) {
        cap *= 2;
    }
    return cap;
}

String_Buffer sb_init(Alloc alloc)
{
    Slice mem = alloc_alloc(alloc, INITIAL_CAP, 1);
    if (mem.ptr == NULL) {
        return NULL_SB;
    }
    return (String_Buffer){
        .ptr  = mem.ptr,
        .len  = 0,
        .cap  = mem.len,
        .alloc = alloc,
    };
}

String_Buffer sb_from_cstr(Alloc alloc, const u8 *ptr)
{
    return sb_from_sv(alloc, sv_from_cstr(ptr));
}

String_Buffer sb_from_sv(Alloc alloc, String_View sv)
{
    usize i, cap;
    Slice mem;

    if (sv.ptr == NULL) {
        return NULL_SB;
    }

    cap = sv.len > INITIAL_CAP ? sv.len : INITIAL_CAP;
    mem = alloc_alloc(alloc, cap, 1);
    if (mem.ptr == NULL) {
        return NULL_SB;
    }

    for (i = 0; i < sv.len; i++) {
        mem.ptr[i] = sv.ptr[i];
    }

    return (String_Buffer){
        .ptr  = mem.ptr,
        .len  = sv.len,
        .cap  = mem.len,
        .alloc = alloc,
    };
}

bool sb_is_null(String_Buffer sb)
{
    return sb.ptr == NULL_SB.ptr && sb.len == NULL_SB.len;
}

bool sb_is_empty(String_Buffer sb)
{
    return sb.len == 0;
}

bool sb_append_sv(String_Buffer *out, String_View in)
{
    usize i;

    if (in.ptr == NULL || in.len == 0) {
        return true;
    }

    if (!sb_reserve(out, out->len + in.len)) {
        return false;
    }

    for (i = 0; i < in.len; i++) {
        out->ptr[out->len + i] = in.ptr[i];
    }
    out->len += in.len;

    return true;
}

bool sb_append_cstr(String_Buffer *out, const u8 *ptr)
{
    return sb_append_sv(out, sv_from_cstr(ptr));
}

bool sb_append_char(String_Buffer *out, u8 c)
{
    if (!sb_reserve(out, out->len + 1)) {
        return false;
    }

    out->ptr[out->len] = c;
    out->len++;

    return true;
}

bool sb_reserve(String_Buffer *out, usize len)
{
    usize new_cap;
    Slice old, new_mem;

    if (len <= out->cap) {
        return true;
    }

    new_cap = grow_cap(out->cap, len);
    old     = (Slice){ .ptr = out->ptr, .len = out->cap };
    new_mem = alloc_realloc(out->alloc, old, new_cap, 1);
    if (new_mem.ptr == NULL) {
        return false;
    }
    out->ptr = new_mem.ptr;
    out->cap = new_mem.len;

    return true;
}

String_View sb_view(String_Buffer sb)
{
    String_View sv = { .ptr = sb.ptr, .len = sb.len };
    return sv;
}

static i32 sb_write(void *ctx, const u8 *data, usize len)
{
    String_Buffer *sb = (String_Buffer *)ctx;
    String_View sv = {
        .ptr = (u8 *)data,
        .len = len
    };
    return sb_append_sv(sb, sv) ? (i32)len : -1;
}

Io_Writer sb_writer(String_Buffer *sb)
{
    Io_Writer w = {
        .ctx = sb,
        .write_fn = sb_write 
    };
    return w;
}
