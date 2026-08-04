#include "io.h"
#include "int.h"
#include "str.h"
#include "flag.h"
#include "alloc.h"
#include "file.h"

int main(void)
{
    usize out_n;
    File f;
    u8 wbuf[4096];
    u8 rbuf[4096];
    Io_BufWriter bw;

    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));

    file_open(&f, sv_from_cstr("test.c"), FILE_READ);
    Io_Reader r = file_reader(&f);
    ir_read(r, rbuf, sizeof(rbuf), &out_n);
    String_View input = sv_from_slice((Slice){
            .ptr = rbuf, 
            .len = out_n,
        });

    iw_write(iobw_writer(&bw), input);
    iobw_flush(&bw);

    return EXIT_SUCCESS;
}
