#include <std/str.h>
#include <std/flag.h>
#include <std/io.h>

int main(void)
{
    String_View hello = sv_from_cstr((u8 *)"hello world");
    String_View h = sv_from_cstr((u8 *)"hello");
    String_View w = sv_from_cstr((u8 *)"world");
    String_View xyz = sv_from_cstr((u8 *)"xyz");
    u8 wbuf[4096];
    Io_BufWriter bw;
    Io_Writer out;

    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));
    out = iobw_writer(&bw);

    iw_write(out, sv_from_cstr((u8 *)"str_basic:\n"));
    iobw_flush(&bw);

    if (sv_cmp(hello, sv_from_cstr((u8 *)"hello world"))) {
        iw_write(out, sv_from_cstr((u8 *)"  sv_cmp: match\n"));
    } else {
        iw_write(out, sv_from_cstr((u8 *)"  sv_cmp: mismatch\n"));
    }
    iobw_flush(&bw);

    if (sv_starts_with(hello, h)) {
        iw_write(out, sv_from_cstr((u8 *)"  sv_starts_with('hello'): yes\n"));
    }
    iobw_flush(&bw);

    if (sv_ends_with(hello, w)) {
        iw_write(out, sv_from_cstr((u8 *)"  sv_ends_with('world'): yes\n"));
    }
    iobw_flush(&bw);

    if (!sv_contains(hello, xyz)) {
        iw_write(out, sv_from_cstr((u8 *)"  sv_contains('xyz'): no\n"));
    }
    iobw_flush(&bw);

    {
        usize pos = sv_find(hello, w);
        if (pos != (usize)-1) {
            iw_write(out, sv_from_cstr((u8 *)"  sv_find('world') at: "));
            (void)pos;  /* just demo */
            iw_write(out, sv_from_cstr((u8 *)"found\n"));
        }
    }
    iobw_flush(&bw);

    {
        String_View sub = sv_slice(hello, 0, 5);
        iw_write(out, sv_from_cstr((u8 *)"  sv_slice(0,5): "));
        iw_write(out, sub);
        iw_write(out, sv_from_cstr((u8 *)"\n"));
    }
    iobw_flush(&bw);

    {
        String_View raw = sv_from_cstr((u8 *)"  extra spaces  ");
        String_View trimmed = sv_trim(raw);
        iw_write(out, sv_from_cstr((u8 *)"  sv_trim: '"));
        iw_write(out, trimmed);
        iw_write(out, sv_from_cstr((u8 *)"'\n"));
    }
    iobw_flush(&bw);

    return EXIT_SUCCESS;
}
