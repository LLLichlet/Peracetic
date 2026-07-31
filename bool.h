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
 * bool.h — boolean type and literal definitions.
 *
 * Defines `bool` as an alias for C99 `_Bool` and provides the familiar
 * `true` (1) / `false` (0) literals.  This header is intended as the project's
 * single source of truth for the boolean type — all other modules include it
 * instead of <stdbool.h> directly.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_BOOL_H
#define PERATIC_BOOL_H

/* ==========================================================================
 * bool
 *
 * Alias for the built-in _Bool type.  Guaranteed to hold 0 or 1.
 * ========================================================================== */

typedef _Bool bool;

/* ==========================================================================
 * true / false
 *
 * Boolean literals.  true expands to 1, false expands to 0.
 * ========================================================================== */

#define true 1  /* true  */
#define false 0 /* false */

#endif
