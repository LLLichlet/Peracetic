#include <std/alloc.h>
#include <std/flag.h>
#include <std/io.h>
#include <std/str.h>

int main(void)
{
    GPA_Ctx gctx = {0};
    Alloc g = alloc_gpa(&gctx);
    u8 wbuf[4096];
    Io_BufWriter bw;

    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));
    Io_Writer out = iobw_writer(&bw);

    iw_write(out, sv_from_cstr((u8 *)"alloc_basic:\n"));
    iobw_flush(&bw);

    Slice buf1 = alloc_alloc(g, 64, 8);
    if (buf1.ptr == NULL) {
        iw_write(out, sv_from_cstr((u8 *)"  alloc failed\n"));
        iobw_flush(&bw);
        alloc_deinit(g);
        return EXIT_FAILURE;
    }
    iw_write(out, sv_from_cstr((u8 *)"  allocated 64 bytes\n"));
    iobw_flush(&bw);

    Slice buf2 = alloc_realloc(g, buf1, 128, 8);
    if (buf2.ptr == NULL) {
        iw_write(out, sv_from_cstr((u8 *)"  realloc failed\n"));
        iobw_flush(&bw);
        alloc_free(g, buf1, 8);
        alloc_deinit(g);
        return EXIT_FAILURE;
    }
    iw_write(out, sv_from_cstr((u8 *)"  realloc to 128 bytes\n"));
    iobw_flush(&bw);

    alloc_free(g, buf2, 8);
    iw_write(out, sv_from_cstr((u8 *)"  freed\n"));
    iobw_flush(&bw);
    alloc_deinit(g);

    Arena_Ctx actx = {0};
    Alloc arena = alloc_arena(&actx);

    Slice abuf1 = alloc_alloc(arena, 256, 8);
    Slice abuf2 = alloc_alloc(arena, 128, 8);
    if (abuf1.ptr && abuf2.ptr) {
        iw_write(out, sv_from_cstr((u8 *)"  arena: allocated 256+128 bytes\n"));
    }
    iobw_flush(&bw);
    alloc_deinit(arena);

    iw_write(out, sv_from_cstr((u8 *)"done.\n"));
    iobw_flush(&bw);

    return EXIT_SUCCESS;
}
