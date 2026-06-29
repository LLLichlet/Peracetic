#ifndef MODERNC_STR_H
#define MODERNC_STR_H

#include "int.h"

typedef struct {
    u8 _private[2 * sizeof(void *)];
} Str;

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
_Static_assert(sizeof(Str) == 2 * sizeof(void *), "Str size mismatch");
#endif

Str str_from_slice(const u8 *ptr, usize len);
usize char_ptr_len(const u8 *ptr);
Str str_from_cstr(const u8 *ptr);
const u8 *str_raw(Str str);
usize str_len(Str str);

#endif
