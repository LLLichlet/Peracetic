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

#ifndef PERATIC_STR_H
#define PERATIC_STR_H

#include "int.h"
#include "bool.h"
#include "slice.h"

typedef struct {
    const u8 *ptr;
    usize len;
} String_View;

static const String_View NULL_SV = {
    .ptr = NULL,
    .len = (usize)-1,
};

String_View sv_from_slice(Slice s);
String_View sv_from_cstr(const u8 *ptr);
bool sv_is_null(String_View sv);
bool sv_is_empty(String_View sv);
bool sv_eq(String_View sv1, String_View sv2);
bool sv_cmp(String_View sv1, String_View sv2);
bool sv_starts_with(String_View sv, String_View pre);
bool sv_ends_with(String_View sv, String_View suf);
String_View sv_slice(String_View sv, usize start, usize end);
String_View sv_strip_prefix(String_View sv, String_View pre);
String_View sv_strip_suffix(String_View sv, String_View suf);
String_View sv_trim(String_View sv);
usize sv_find(String_View sv, String_View pat);
bool sv_contains(String_View sv, String_View pat);

#endif
