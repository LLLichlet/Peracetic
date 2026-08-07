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

#include "fmt.h"

// Scalar pools

static i64 st_i64[FMT_POOL_SIZE];
static u32 st_i64_off;
static u64 st_u64[FMT_POOL_SIZE];
static u32 st_u64_off;
static String_View st_sv[FMT_POOL_SIZE];
static u32 st_sv_off;
static bool st_bool[FMT_POOL_SIZE];
static u32 st_bool_off;
static const void *st_ptr[FMT_POOL_SIZE];
static u32 st_ptr_off;

static i32 out_bytes(Io_Writer *out, const u8 *p, usize len)
{
    String_View sv = { .ptr = p, .len = len };
    return iw_write(*out, sv);
}

static i32 out_repeat(Io_Writer *out, u8 c, usize n)
{
    u8 block[64];
    usize i, chunk;

    if (n == 0) {
        return 0;
    }

    for (i = 0; i < sizeof(block); i++) {
        block[i] = c;
    }

    while (n > 0) {
        chunk = n > sizeof(block) ? sizeof(block) : n;
        if (out_bytes(out, block, chunk) < 0) {
            return -1;
        }
        n -= chunk;
    }

    return 0;
}

static const u8 HEX_LOWER[] = "0123456789abcdef";
static const u8 HEX_UPPER[] = "0123456789ABCDEF";

static usize u64_to_str(u64 val, u32 base, bool upper, u8 *buf)
{
    const u8 *digits = upper ? HEX_UPPER : HEX_LOWER;
    u8 tmp[64];
    usize len = 0;
    usize i;

    if (val == 0) {
        buf[0] = '0';
        return 1;
    }

    while (val > 0) {
        tmp[len++] = digits[val % base];
        val /= base;
    }

    for (i = 0; i < len; i++) {
        buf[i] = tmp[len - 1 - i];
    }

    return len;
}

static i32 emit_pre_body(Io_Writer *out, const u8 *pre, usize prelen,
                         const u8 *body, usize bodylen, Fmt_Spec spec)
{
    usize total = prelen + bodylen;
    usize width = total;
    usize pad;

    if (spec.width > 0 && (usize)spec.width > width) {
        width = (usize)spec.width;
    }
    pad = width - total;
    u8 padc = spec.zero_pad ? '0' : ' ';

    if (spec.left_align) {
        if (out_bytes(out, pre, prelen) < 0) {
            return -1;
        }
        if (out_bytes(out, body, bodylen) < 0) {
            return -1;
        }
        return out_repeat(out, ' ', pad);
    }

    if (spec.zero_pad) {
        if (out_bytes(out, pre, prelen) < 0) {
            return -1;
        }
        if (out_repeat(out, padc, pad) < 0) {
            return -1;
        }
        return out_bytes(out, body, bodylen);
    }

    if (out_repeat(out, padc, pad) < 0) {
        return -1;
    }
    if (out_bytes(out, pre, prelen) < 0) {
        return -1;
    }
    return out_bytes(out, body, bodylen);
}

static i32 int_emit(Io_Writer *out, const u8 *pre, usize prelen,
                    u64 mag, u32 base, bool upper, Fmt_Spec spec)
{
    u8 digits[64];
    usize dlen = u64_to_str(mag, base, upper, digits);
    usize zlen = 0;
    usize total, width, pad;

    if (spec.precision >= 0) {
        if (spec.precision == 0 && mag == 0) {
            dlen = 0;
        } else if ((usize)spec.precision > dlen) {
            zlen = (usize)spec.precision - dlen;
        }
        spec.zero_pad = false;
    }

    total = prelen + zlen + dlen;
    width = total;
    if (spec.width > 0 && (usize)spec.width > width) {
        width = (usize)spec.width;
    }
    pad = width - total;

    if (spec.left_align) {
        if (out_bytes(out, pre, prelen) < 0) {
            return -1;
        }
        if (out_repeat(out, '0', zlen) < 0) {
            return -1;
        }
        if (out_bytes(out, digits, dlen) < 0) {
            return -1;
        }
        return out_repeat(out, ' ', pad);
    }

    if (spec.zero_pad) {
        if (out_bytes(out, pre, prelen) < 0) {
            return -1;
        }
        if (out_repeat(out, '0', pad) < 0) {
            return -1;
        }
        if (out_repeat(out, '0', zlen) < 0) {
            return -1;
        }
        return out_bytes(out, digits, dlen);
    }

    if (out_repeat(out, ' ', pad) < 0) {
        return -1;
    }
    if (out_bytes(out, pre, prelen) < 0) {
        return -1;
    }
    if (out_repeat(out, '0', zlen) < 0) {
        return -1;
    }
    return out_bytes(out, digits, dlen);
}

// Built-in write callbacks

static void write_sv(void *data, Io_Writer *out, Fmt_Spec spec)
{
    String_View sv = *(String_View *)data;

    if (sv_is_null(sv)) {
        sv.ptr = (const u8 *)"";
        sv.len = 0;
    }

    if (spec.precision >= 0 && (usize)spec.precision < sv.len) {
        sv.len = (usize)spec.precision;
    }

    spec.zero_pad = false;
    emit_pre_body(out, NULL, 0, sv.ptr, sv.len, spec);
}

static void write_bool(void *data, Io_Writer *out, Fmt_Spec spec)
{
    bool val = *(bool *)data;
    const u8 *s = val ? (const u8 *)"true" : (const u8 *)"false";

    spec.zero_pad = false;
    emit_pre_body(out, NULL, 0, s, val ? 4 : 5, spec);
}

static void write_ptr(void *data, Io_Writer *out, Fmt_Spec spec)
{
    const void *ptr = *(const void *const *)data;
    u64 addr = (u64)(usize)ptr;
    bool upper = spec.spec == 'X';
    u8 digits[17];
    usize dlen = u64_to_str(addr, 16, upper, digits);
    u8 pre[2];

    pre[0] = '0';
    pre[1] = upper ? 'X' : 'x';
    emit_pre_body(out, pre, 2, digits, dlen, spec);
}

static void int_render(u8 *pre, usize *out_prelen, u32 *out_base, bool *out_upper,
                       u64 mag, bool neg, Fmt_Spec spec)
{
    usize prelen = 0;
    u32 base = 10;
    bool upper = false;

    switch (spec.spec) {
    case 'x':
        base = 16;
        break;
    case 'X':
        base = 16;
        upper = true;
        break;
    case 'o':
        base = 8;
        break;
    case 'b':
        base = 2;
        break;
    default:
        base = 10;
        break;
    }

    if (neg) {
        pre[prelen++] = '-';
    } else if (spec.sign_always) {
        pre[prelen++] = '+';
    } else if (spec.space_sign) {
        pre[prelen++] = ' ';
    }

    if (spec.alt_form && mag != 0) {
        if (base == 16) {
            pre[prelen++] = '0';
            pre[prelen++] = upper ? 'X' : 'x';
        } else if (base == 8) {
            pre[prelen++] = '0';
        } else if (base == 2) {
            pre[prelen++] = '0';
            pre[prelen++] = upper ? 'B' : 'b';
        }
    }

    *out_prelen = prelen;
    *out_base = base;
    *out_upper = upper;
}

static void write_i64(void *data, Io_Writer *out, Fmt_Spec spec)
{
    i64 val = *(i64 *)data;
    bool neg = val < 0;
    u64 mag = neg ? (u64)0 - (u64)val : (u64)val;
    u8 pre[4];
    usize prelen;
    u32 base;
    bool upper;

    int_render(pre, &prelen, &base, &upper, mag, neg, spec);
    int_emit(out, pre, prelen, mag, base, upper, spec);
}

static void write_u64(void *data, Io_Writer *out, Fmt_Spec spec)
{
    u64 val = *(u64 *)data;
    u8 pre[4];
    usize prelen;
    u32 base;
    bool upper;

    int_render(pre, &prelen, &base, &upper, val, false, spec);
    int_emit(out, pre, prelen, val, base, upper, spec);
}

// Constructors

Fmt fmt_i64(i64 val)
{
    i64 *slot = &st_i64[st_i64_off++ % FMT_POOL_SIZE];
    *slot = val;
    Fmt f = { .data = slot, .write = write_i64 };
    return f;
}

Fmt fmt_u64(u64 val)
{
    u64 *slot = &st_u64[st_u64_off++ % FMT_POOL_SIZE];
    *slot = val;
    Fmt f = { .data = slot, .write = write_u64 };
    return f;
}

Fmt fmt_sv(String_View sv)
{
    String_View *slot = &st_sv[st_sv_off++ % FMT_POOL_SIZE];
    *slot = sv;
    Fmt f = { .data = slot, .write = write_sv };
    return f;
}

Fmt fmt_bool(bool val)
{
    bool *slot = &st_bool[st_bool_off++ % FMT_POOL_SIZE];
    *slot = val;
    Fmt f = { .data = slot, .write = write_bool };
    return f;
}

Fmt fmt_ptr(const void *ptr)
{
    const void **slot = &st_ptr[st_ptr_off++ % FMT_POOL_SIZE];
    *slot = ptr;
    Fmt f = { .data = (void *)slot, .write = write_ptr };
    return f;
}

// iw_writef

typedef struct {
    Io_Writer inner;
    usize count;
    bool failed;
} Stat_Ctx;

static i32 stat_write(void *ctx, const u8 *data, usize len)
{
    Stat_Ctx *sc = (Stat_Ctx *)ctx;
    i32 ret;

    if (sc->failed) {
        return -1;
    }

    ret = sc->inner.write_fn(sc->inner.ctx, data, len);
    if (ret < 0) {
        sc->failed = true;
        return ret;
    }

    sc->count += (usize)ret;
    return ret;
}

/* Parses flags, width and precision after a '%'.  Leaves *i pointing at
 * the character after the conversion character on success. */

static bool parse_spec(String_View fmt, usize *i, Fmt_Spec *out)
{
    Fmt_Spec spec = { 0 };
    int w = 0, p;
    usize ws;

    spec.width = -1;
    spec.precision = -1;

    while (*i < fmt.len) {
        u8 c = fmt.ptr[*i];
        if (c == '-') {
            spec.left_align = true;
        } else if (c == '0') {
            spec.zero_pad = true;
        } else if (c == '#') {
            spec.alt_form = true;
        } else if (c == '+') {
            spec.sign_always = true;
        } else if (c == ' ') {
            spec.space_sign = true;
        } else {
            break;
        }
        (*i)++;
    }

    ws = *i;
    while (*i < fmt.len && fmt.ptr[*i] >= '0' && fmt.ptr[*i] <= '9') {
        w = w * 10 + (fmt.ptr[*i] - '0');
        if (w > 32767) {
            w = 32767;
        }
        (*i)++;
    }
    if (*i > ws) {
        spec.width = (i16)w;
    }

    if (*i < fmt.len && fmt.ptr[*i] == '.') {
        (*i)++;
        p = 0;
        while (*i < fmt.len && fmt.ptr[*i] >= '0' && fmt.ptr[*i] <= '9') {
            p = p * 10 + (fmt.ptr[*i] - '0');
            if (p > 32767) {
                p = 32767;
            }
            (*i)++;
        }
        spec.precision = (i16)p;
    }

    if (*i < fmt.len) {
        spec.spec = fmt.ptr[*i];
        (*i)++;
        *out = spec;
        return true;
    }

    *out = spec;
    return false;
}

i32 iw_writef(Io_Writer w, String_View fmt, ...)
{
    Stat_Ctx sc = {
        .inner = w,
        .count = 0,
        .failed = false,
    };
    Io_Writer out = {
        .ctx = &sc,
        .write_fn = stat_write,
    };
    va_list args;
    usize i = 0;

    va_start(args, fmt);

    while (i < fmt.len) {
        if (fmt.ptr[i] != '%') {
            usize start = i;
            while (i < fmt.len && fmt.ptr[i] != '%') {
                i++;
            }
            if (out_bytes(&out, fmt.ptr + start, i - start) < 0) {
                goto fail;
            }
            continue;
        }

        i++; /* skip '%' */
        if (i >= fmt.len) {
            if (out_bytes(&out, (const u8 *)"%", 1) < 0) {
                goto fail;
            }
            break;
        }

        if (fmt.ptr[i] == '%') {
            if (out_bytes(&out, (const u8 *)"%", 1) < 0) {
                goto fail;
            }
            i++;
            continue;
        }

        {
            Fmt_Spec spec;
            if (!parse_spec(fmt, &i, &spec)) {
                /* '%' at the end of an incomplete directive: emit it
                 * literally and let the rescan treat the rest as text */
                if (out_bytes(&out, fmt.ptr + i - 1, 1) < 0) {
                    goto fail;
                }
                continue;
            }

            Fmt f = va_arg(args, Fmt);
            f.write(f.data, &out, spec);
        }
    }

    va_end(args);
    return sc.failed ? -1 : (i32)sc.count;

fail:
    va_end(args);
    return -1;
}
