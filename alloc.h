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

#ifndef PERATIC_ALLOC_H
#define PERATIC_ALLOC_H

#include "bool.h"
#include "int.h"

typedef struct {
    void* ctx;
    u8*  (*alloc)(usize len, usize align);
    bool (*resize)(u8 *mem, usize new_len, usize align);
    u8*  (*remap)(u8 *mem, usize new_len, usize align);
    void (*free)(u8 *mem, usize align);
} Alloc;

u8  *alloc_alloc(Alloc a, usize len, usize align);
bool alloc_resize(Alloc a, u8 *mem, usize new_len, usize align);
u8  *alloc_remap(Alloc a, u8 *mem, usize new_len, usize align);
void alloc_free(Alloc a, u8 *mem, usize align);

Alloc alloc_gpa(void);
Alloc alloc_arena(usize cap);

#endif
