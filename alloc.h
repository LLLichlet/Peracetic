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
#include "slice.h"

typedef struct {
    void  *ctx;
    Slice (*alloc)(void *ctx, usize len, usize align);
    bool  (*resize)(void *ctx, Slice mem, usize new_len, usize align);
    Slice (*remap)(void *ctx, Slice mem, usize new_len, usize align);
    void  (*free)(void *ctx, Slice mem, usize align);
    void  (*deinit)(void *ctx);
} Alloc;

typedef struct Arena_Pg Arena_Pg;
struct Arena_Pg {
    Arena_Pg *next;
    Slice mem;
    usize off;
};

typedef struct {
    Arena_Pg *init;
    Arena_Pg *curr;
} Arena_Ctx;

Slice alloc_alloc(Alloc a, usize len, usize align);
bool  alloc_resize(Alloc a, Slice mem, usize new_len, usize align);
Slice alloc_remap(Alloc a, Slice mem, usize new_len, usize align);
void  alloc_free(Alloc a, Slice mem, usize align);
void  alloc_deinit(Alloc a);

Alloc alloc_gpa(void);
Alloc alloc_arena(void *ctx);
Alloc alloc_page(void);

#endif
