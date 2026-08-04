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
 * slice.h — raw byte-slice type.
 *
 * Slice is a general-purpose (pointer, length) pair for referring to a
 * contiguous block of bytes.  It can be either owning or non-owning,
 * depending on how the caller obtained it.  This module only defines the
 * type and sentinel value; manipulation functions are provided by modules
 * that consume Slices (e.g. str.h, alloc.h).
 *
 * The sentinel value NULL_SLICE (ptr == NULL, len == (usize)-1) represents
 * an invalid, zero-length-allocation, or uninitialized slice.
 *
 * +-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+-+
 */
#ifndef PERATIC_SLICE_H
#define PERATIC_SLICE_H

#include "int.h"

/* ==========================================================================
 * Slice
 *
 * General-purpose (pointer, length) pair.  The pointed-to data may be owned
 * or borrowed — ownership semantics are determined by the caller.
 * ========================================================================== */

typedef struct {
    u8   *ptr; /* pointer to the first byte                */
    usize len; /* number of bytes in the slice             */
} Slice;

/* ==========================================================================
 * NULL_SLICE
 *
 * Sentinel representing an invalid / uninitialized Slice.  Functions that
 * create Slices from a failed allocation return this value.
 * ========================================================================== */

static const Slice NULL_SLICE = {
    .ptr = NULL,
    .len = (usize)-1,
};

#endif
