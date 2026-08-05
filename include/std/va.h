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
 * va.h — portable variadic-argument macros.
 *
 * Provides va_list, va_start, va_arg, va_end and va_copy without depending
 * on <stdarg.h> or any other standard library header.  On GCC and Clang the
 * compiler builtins are used directly; on MSVC a classic pointer-arithmetic
 * expansion is used because MSVC does not expose the __builtin_va family.
 *
 * These macros are intentionally compatible with the standard <stdarg.h>
 * names so that code written for the hosted C library can be ported to
 * Peracetic with zero mechanical changes.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_VA_H
#define PERATIC_VA_H

/* ==========================================================================
 * va_list
 *
 * Opaque type that holds the state needed to traverse the variadic
 * arguments of a function declared with '...'.
 * ========================================================================== */

#if defined(__GNUC__) || defined(__clang__)
typedef __builtin_va_list va_list;
#elif defined(_MSC_VER)
typedef char *va_list;
#endif

/* ==========================================================================
 * va_start
 *
 * Initialises ap so that a subsequent call to va_arg will retrieve the
 * first variadic argument.
 *
 * Parameters
 *   ap   - [out] va_list to initialise.
 *   last - [in]  the name of the last named (non-variadic) parameter of
 *                the enclosing function.
 *
 * Remarks
 *   Must be called in the same function that contains the '...' and
 *   before any use of va_arg on the same ap.  Each va_start must be
 *   paired with exactly one va_end in the same function.
 *
 * See Also
 *   va_arg, va_end
 * ========================================================================== */

#if defined(__GNUC__) || defined(__clang__)
#define va_start(ap, last)  __builtin_va_start(ap, last)
#elif defined(_MSC_VER)
#define __va_align(t)  ((sizeof(t) + sizeof(void *) - 1) & ~(sizeof(void *) - 1))
#define va_start(ap, l)  ((void)(ap = (va_list)&l + __va_align(l)))
#endif

/* ==========================================================================
 * va_arg
 *
 * Returns the next variadic argument interpreted as the given type, and
 * advances ap past it.
 *
 * Parameters
 *   ap   - [in,out] active va_list.
 *   type - [in]     the C type to interpret the next argument as.
 *
 * Return Value
 *   The next variadic argument, cast to type.
 *
 * Remarks
 *   type must be a type name that can be written as the suffix of a
 *   pointer-to-type declarator (e.g. int, double, struct Foo — not a
 *   typedef that expands to an array or function type).  Calling va_arg
 *   more times than there are actual arguments produces undefined
 *   behaviour.
 *
 * See Also
 *   va_start, va_end
 * ========================================================================== */

#if defined(__GNUC__) || defined(__clang__)
#define va_arg(ap, type)    __builtin_va_arg(ap, type)
#elif defined(_MSC_VER)
#define va_arg(ap, t)    (*(t *)((ap += __va_align(t)) - __va_align(t)))
#endif

/* ==========================================================================
 * va_end
 *
 * Cleans up the va_list so that it may no longer be used.
 *
 * Parameters
 *   ap - [in,out] va_list to finalise.
 *
 * Remarks
 *   Every va_start must be matched by exactly one va_end in the same
 *   function.  After va_end, ap must not be passed to va_arg until
 *   reinitialised with va_start.
 *
 * See Also
 *   va_start, va_copy
 * ========================================================================== */

#if defined(__GNUC__) || defined(__clang__)
#define va_end(ap)          __builtin_va_end(ap)
#elif defined(_MSC_VER)
#define va_end(ap)       ((void)(ap = NULL))
#endif

/* ==========================================================================
 * va_copy
 *
 * Makes dst a copy of src, so that both may be traversed independently.
 *
 * Parameters
 *   dst - [out] destination va_list to initialise.
 *   src - [in]  source va_list to copy from.
 *
 * Remarks
 *   Each va_copy on dst must be matched by exactly one va_end on dst
 *   in the same function.  src's state is unaffected — it continues to
 *   refer to the same position it held before the copy.
 *
 * See Also
 *   va_start, va_end
 * ========================================================================== */

#if defined(__GNUC__) || defined(__clang__)
#define va_copy(dst, src)   __builtin_va_copy(dst, src)
#elif defined(_MSC_VER)
#define va_copy(d, s)    ((void)((d) = (s)))
#endif

#endif
