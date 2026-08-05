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

#ifndef PERATIC_FMT_H
#define PERATIC_FMT_H

#include "int.h"
#include "io.h"
#include "sv.h"
#include "va.h"

typedef struct {
    u8 spec;            /* 'd', 'x', 's', 'f', ... */
    i16 width;          /* %10d -> 10              */
    i16 precision;      /* %.5d -> 5               */
    bool left_align;    /* %-                      */
    bool zero_pad;      /* %0                      */
    bool alt_form;      /* %#                      */
    bool sign_always;   /* %+                      */
    bool space_sign;    /* %                       */
} Fmt_Spec;

typedef struct {
    void *data;
    void (*write)(void *data, Io_Writer *out, Fmt_Spec spec);
} Fmt;

Fmt fmt_i64(i64 val);
Fmt fmt_u64(u64 val);
Fmt fmt_sv(String_View sv);
Fmt fmt_bool(bool val);
Fmt fmt_ptr(const void *ptr);

i32 iw_writef(Io_Writer w, String_View fmt, ...);

#endif
