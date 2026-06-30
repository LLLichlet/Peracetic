#ifndef MODERNC_STR_H
#define MODERNC_STR_H

#include "int.h"
#include "bool.h"

typedef struct {
    const u8 *ptr;
    usize len;
} String_View;

static const String_View NULL_SV = {
    .ptr = NULL,
    .len = (usize)-1,
};

String_View sv_from_slice(const u8 *ptr, usize len);
String_View sv_from_cstr(const u8 *ptr);
bool sv_is_null(String_View sv);
bool sv_is_empty(String_View sv);
bool sv_eq(String_View sv1, String_View sv2);
bool sv_starts_with(String_View sv, String_View pre);
bool sv_ends_with(String_View sv, String_View suf);
String_View sv_slice(String_View sv, usize start, usize end);
String_View sv_strip_prefix(String_View sv, String_View pre);
String_View sv_strip_suffix(String_View sv, String_View suf);
String_View sv_trim(String_View sv);
usize sv_find(String_View sv, String_View pat);
bool sv_contains(String_View sv, String_View pat);

#endif
