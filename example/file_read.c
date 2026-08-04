#include <std/file.h>
#include <std/io.h>
#include <std/str.h>
#include <std/flag.h>

int main(void)
{
    usize out_n;
    File f;
    u8 wbuf[4096];
    u8 rbuf[4096];
    Io_BufWriter bw;

    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));
    Io_Writer out = iobw_writer(&bw);

    if (file_open(&f, sv_from_cstr((u8 *)"Makefile"), FILE_READ) < 0) {
        iw_write(out, sv_from_cstr((u8 *)"file_read: failed to open Makefile\n"));
        iobw_flush(&bw);
        return EXIT_FAILURE;
    }

    Io_Reader r = file_reader(&f);
    if (ir_read(r, rbuf, sizeof(rbuf), &out_n) < 0) {
        iw_write(out, sv_from_cstr((u8 *)"file_read: failed to read\n"));
        iobw_flush(&bw);
        file_close(&f);
        return EXIT_FAILURE;
    }

    String_View content = sv_from_slice((Slice){.ptr = rbuf, .len = out_n});
    iw_write(out, content);
    iobw_flush(&bw);

    file_close(&f);
    return EXIT_SUCCESS;
}
