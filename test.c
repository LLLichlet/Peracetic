#include "io.h"
#include "int.h"
#include "str.h"
#include "flag.h"
#include "alloc.h"

int main(void)
{
    /*
    String_View sv = sv_from_cstr((const u8*)"Hello, world\n");
    bool b1 = sv_starts_with(sv, sv_from_cstr((const u8*)"Hello"));
    bool b2 = sv_ends_with(sv, sv_from_cstr((const u8*)"world\n"));
    bool b3 = sv_ends_with(sv, sv_from_cstr((const u8*)"norld\n"));
    bool b4 = sv_starts_with(sv, sv_from_cstr((const u8*)"hello"));

    u8 wbuf[256];
    u8 rbuf[256];
    Io_BufWriter bw;
    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));

    iw_write(iobw_writer(&bw), sv);
    iobw_flush(&bw);

    usize out_n;

    Io_Reader r = ior_stdin();
    ir_read(r, rbuf, sizeof(rbuf), &out_n);
    String_View input = sv_from_slice((Slice){
            .ptr = rbuf, 
            .len = out_n,
        });

    iw_write(iobw_writer(&bw), input);
    iobw_flush(&bw);
    */
    Arena_Ctx actx = {0};

    Alloc a = alloc_arena(&actx);
    alloc_alloc(a, 4096, 1024);
    alloc_alloc(a, 4096, 1024);
    alloc_alloc(a, 4096, 1024);
    Slice s = alloc_alloc(a, 4096, 1024);
    alloc_resize(a, s, 8192, 1024);
    alloc_deinit(a);

    GPA_Ctx gctx = {0};

    Alloc g = alloc_gpa(&gctx);
    Slice s1 = alloc_alloc(g, 100, 8);
    alloc_alloc(g, 2000, 16);
    alloc_free(g, s1, 8);
    alloc_alloc(g, 100, 8);
    alloc_deinit(g);

    return EXIT_SUCCESS;
}
