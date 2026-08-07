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
 * fmt.h — printf-style formatting without the type hazards of printf.
 *
 * The printf family ties the runtime format string to the caller's argument
 * list: a mismatch between the two is silently undefined behaviour.  This
 * module instead pairs each value with its own rendering callback up front.
 *
 *   Fmt is a tagged value: an opaque data pointer plus a write() callback.
 *   fmt_i64(), fmt_u64(), fmt_sv(), fmt_bool() and fmt_ptr() wrap a scalar
 *   into a Fmt.  iw_writef() walks a format string, parses each % directive
 *   into a Fmt_Spec, pulls one Fmt from the variadic arguments and hands
 *   the spec to that Fmt's write() callback.  The callback alone decides
 *   how the value is rendered.
 *
 * Because iw_writef() never interprets the value, the conversion character
 * in a directive is not validated — it is passed through verbatim in
 * Fmt_Spec.spec and the callback decides what (if anything) to do with it.
 * This makes the mechanism open: any caller may build a custom Fmt (a data
 * pointer plus its own callback) and route entirely new conversions through
 * the same parser.  The built-in callbacks ignore specs they do not
 * recognise and fall back to a sensible default (integers default to
 * decimal, strings ignore the spec entirely).
 *
 * Limitations:
 *   - There is no floating-point constructor; the project has no FP types.
 *   - '*' width / precision (taking the value from the arguments) is not
 *     supported.
 *   - Scalar storage uses a small per-type pool (see Fmt below); more than
 *     FMT_POOL_SIZE same-type constructors in a single expression will
 *     recycle slots.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_FMT_H
#define PERATIC_FMT_H

#include "bool.h"
#include "int.h"
#include "io.h"
#include "sv.h"
#include "va.h"

/* ==========================================================================
 * Fmt_Spec
 *
 * The parsed content of a single % directive, as found in the format
 * string.  iw_writef() fills this in and passes it to a Fmt's write()
 * callback; the callback interprets the fields as it sees fit.
 *
 * Fields
 *   spec        — the conversion character ('d', 'x', 's', ...).  Passed
 *                 through verbatim, never validated by the parser.
 *   width       — minimum field width (%10d -> 10).  -1 means "not given".
 *   precision   — maximum/minimum count (%.5d -> 5).  -1 means "not given".
 *   left_align  — '%-'    : pad the right side instead of the left.
 *   zero_pad    — '%0'    : pad numeric fields with '0' (ignored when a
 *                 precision is given, per printf rules).
 *   alt_form    — '%#'    : alternate form (e.g. "0x" prefix for hex).
 *   sign_always — '%+'    : force a '+' sign on non-negative numbers.
 *   space_sign  — '% '    : leave a space for the sign on non-negative
 *                 numbers.  '%+' takes precedence.
 * ========================================================================== */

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

/* ==========================================================================
 * Fmt_Pool_Size
 *
 * Number of slots in each per-type scalar pool used to back the returned
 * Fmt values.  A single expression may construct at most this many Fmts of
 * the same type before slots are recycled.
 * ========================================================================== */

#define FMT_POOL_SIZE 8

/* ==========================================================================
 * Fmt
 *
 * A self-contained formatted value: opaque data plus the callback that
 * knows how to render it.  The constructors (fmt_i64, ...) package a scalar
 * into one of these; users may also assemble their own for custom
 * conversions.
 *
 * Fields
 *   data  — pointer to the value being rendered (owned by a per-type pool,
 *           valid until the end of the enclosing full expression).
 *   write — renders *data through out, honouring spec.
 *
 * See Also
 *   fmt_i64, fmt_u64, fmt_sv, fmt_bool, fmt_ptr, iw_writef
 * ========================================================================== */

typedef struct {
    void *data;
    void (*write)(void *data, Io_Writer *out, Fmt_Spec spec);
} Fmt;

/* ==========================================================================
 * fmt_i64
 *
 * Wraps a signed 64-bit integer into a Fmt.  Its callback understands the
 * conversion characters 'd'/'i' (decimal), 'x'/'X' (hexadecimal), 'o'
 * (octal) and 'b' (binary); any other spec falls back to decimal.
 *
 * Parameters
 *   val - [in] the value to format.
 *
 * Return Value
 *   A Fmt that renders val.
 *
 * Remarks
 *   Honour flags: '-', '0', '#', '+', ' ' and a numeric width/precision.
 *   A negative value produces a '-' prefix; INT64_MIN is handled without
 *   overflow.
 *
 * Example
 *   iw_writef(out, sv_from_cstr((u8 *)"%+08d\n"), fmt_i64(255));
 *   // "+0000255\n"
 *
 * See Also
 *   fmt_u64, iw_writef
 * ========================================================================== */

Fmt fmt_i64(i64 val);

/* ==========================================================================
 * fmt_u64
 *
 * Wraps an unsigned 64-bit integer into a Fmt.  Its callback understands
 * the same conversion characters as fmt_i64 ('d'/'i', 'x'/'X', 'o', 'b'),
 * falling back to decimal; there is no sign handling.
 *
 * Parameters
 *   val - [in] the value to format.
 *
 * Return Value
 *   A Fmt that renders val.
 *
 * Example
 *   iw_writef(out, sv_from_cstr((u8 *)"0x%X\n"), fmt_u64(0xCAFE));
 *   // "0xCAFE\n"
 *
 * See Also
 *   fmt_i64, iw_writef
 * ========================================================================== */

Fmt fmt_u64(u64 val);

/* ==========================================================================
 * fmt_sv
 *
 * Wraps a String_View into a Fmt.  Its callback renders the bytes; a
 * precision caps the length (%.3s -> first three bytes), a width pads with
 * spaces.  The conversion character is ignored.
 *
 * Parameters
 *   sv - [in] the view to format.  NULL_SV is rendered as an empty string.
 *
 * Return Value
 *   A Fmt that renders sv.
 *
 * Example
 *   iw_writef(out, sv_from_cstr((u8 *)"[%-10s]\n"), fmt_sv(view));
 *
 * See Also
 *   fmt_ptr, iw_writef
 * ========================================================================== */

Fmt fmt_sv(String_View sv);

/* ==========================================================================
 * fmt_bool
 *
 * Wraps a boolean into a Fmt.  Its callback renders "true" or "false";
 * width/alignment flags apply, the conversion character is ignored.
 *
 * Parameters
 *   val - [in] the value to format.
 *
 * Return Value
 *   A Fmt that renders val.
 *
 * See Also
 *   fmt_sv, iw_writef
 * ========================================================================== */

Fmt fmt_bool(bool val);

/* ==========================================================================
 * fmt_ptr
 *
 * Wraps a pointer into a Fmt.  Its callback renders the address as a
 * hexadecimal literal: "0x" followed by lowercase hex (uppercase for the
 * 'X' spec).  The default spec is 'p'.
 *
 * Parameters
 *   ptr - [in] the pointer to format.  NULL renders as "0x0".
 *
 * Return Value
 *   A Fmt that renders ptr.
 *
 * Example
 *   iw_writef(out, sv_from_cstr((u8 *)"at %p\n"), fmt_ptr(&var));
 *   // "at 0x7fff..."
 *
 * See Also
 *   fmt_u64, iw_writef
 * ========================================================================== */

Fmt fmt_ptr(const void *ptr);

/* ==========================================================================
 * iw_writef
 *
 * Writes a printf-style format string through w.  Text outside of %
 * directives is written verbatim; "%%" produces a literal '%'.  Each other
 * % directive is parsed into a Fmt_Spec, one Fmt is consumed from the
 * variadic arguments, and that Fmt's write() callback renders it through w
 * with the parsed spec.
 *
 * Parameters
 *   w   - [in] writer to receive the output.
 *   fmt - [in] the format string; directives may appear anywhere in it.
 *   ... - [in] one Fmt value per directive (in order).  Too few arguments
 *         is undefined behaviour; extra arguments are ignored.
 *
 * Return Value
 *   Total number of bytes written on success (literals and rendered
 *   values), or a negative value if any write to w failed.
 *
 * Remarks
 *   The conversion character is not validated — whatever follows the flags,
 *   width and precision is stored in Fmt_Spec.spec and handed to the
 *   callback.  '%' at the very end of the string, or followed by an
 *   unrecognised directive, is emitted literally.  '*' width / precision
 *   is not supported.
 *
 * Example
 *   iw_writef(w, sv_from_cstr((u8 *)"%d%% of %s is %#x\n"),
 *             fmt_i64(42), fmt_sv(sv_from_cstr((u8 *)"it")), fmt_u64(255));
 *   // "42% of it is 0xff\n"
 *
 * See Also
 *   Fmt, Fmt_Spec
 * ========================================================================== */

i32 iw_writef(Io_Writer w, String_View fmt, ...);

#endif
