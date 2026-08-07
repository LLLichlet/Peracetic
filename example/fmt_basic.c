#include <std/fmt.h>
#include <std/flag.h>
#include <std/io.h>
#include <std/sv.h>

int main(void)
{
    u8 wbuf[4096];
    Io_BufWriter bw;
    Io_Writer out;
    String_View msg = sv_from_cstr((u8 *)"world");

    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));
    out = iobw_writer(&bw);

    iw_writef(out, sv_from_cstr((u8 *)"fmt_basic:\n"));

    iw_writef(out, sv_from_cstr((u8 *)"  i64:        %d / %+d / % d\n"),
              fmt_i64(42), fmt_i64(42), fmt_i64(42));
    iw_writef(out, sv_from_cstr((u8 *)"  zero-pad:   %08d / %+08d\n"),
              fmt_i64(42), fmt_i64(-42));
    iw_writef(out, sv_from_cstr((u8 *)"  hex:        %#x / %#X / %#010x\n"),
              fmt_u64(255), fmt_u64(255), fmt_u64(255));
    iw_writef(out, sv_from_cstr((u8 *)"  oct/bin:    %#o / %b\n"),
              fmt_u64(889), fmt_u64(55));
    iw_writef(out, sv_from_cstr((u8 *)"  precision:  %.5d / %.2d\n"),
              fmt_i64(42), fmt_i64(0));
    iw_writef(out, sv_from_cstr((u8 *)"  str:        [%-10s] [%10.3s]\n"),
              fmt_sv(msg), fmt_sv(msg));
    iw_writef(out, sv_from_cstr((u8 *)"  bool:       %s / %s\n"),
              fmt_bool(true), fmt_bool(false));
    iw_writef(out, sv_from_cstr((u8 *)"  ptr:        %p\n"),
              fmt_ptr((void *)0x12345678));
    iw_writef(out, sv_from_cstr((u8 *)"  multi:      %d %d %d\n"),
              fmt_i64(1), fmt_i64(2), fmt_i64(3));
    iw_writef(out, sv_from_cstr((u8 *)"  percent:    100%%\n"));

    iobw_flush(&bw);

    return EXIT_SUCCESS;
}
