#include <std/io.h>
#include <std/str.h>
#include <std/flag.h>

int main(void)
{
    u8 wbuf[4096];
    Io_BufWriter bw;

    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));
    Io_Writer out = iobw_writer(&bw);

    iw_write(out, sv_from_cstr((u8 *)"io_write: buffered stdout\n"));
    iobw_flush(&bw);

    iw_write(out, sv_from_cstr((u8 *)"  line 1\n"));
    iw_write(out, sv_from_cstr((u8 *)"  line 2\n"));
    iw_write(out, sv_from_cstr((u8 *)"  line 3\n"));
    iobw_flush(&bw);

    iw_write(out, sv_from_cstr((u8 *)"done.\n"));
    iobw_flush(&bw);

    return EXIT_SUCCESS;
}
