#ifndef MODERNC_STR_H
#define MODERNC_STR_H

#include "int.h"

typedef struct {
    const u8 *ptr;
    usize len;
} String_View;

String_View sv_from_slice(const u8 *ptr, usize len);
String_View sv_from_cstr(const u8 *ptr);

#endif
