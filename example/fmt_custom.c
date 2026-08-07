#include <std/fmt.h>
#include <std/flag.h>
#include <std/io.h>
#include <std/sv.h>

typedef struct {
    i64 x, y, z;
} Vec3;

static void write_vec3(void *data, Io_Writer *out, Fmt_Spec spec)
{
    Vec3 *v = data;

    if (spec.spec == 'r') {
        i64 sum = v->x * v->x + v->y * v->y + v->z * v->z;
        iw_writef(*out, sv_from_cstr((u8 *)"%d"), fmt_i64(sum));
    } else {
        iw_writef(*out, sv_from_cstr((u8 *)"(%d, %d, %d)"),
                  fmt_i64(v->x), fmt_i64(v->y), fmt_i64(v->z));
    }
}

int main(void)
{
    u8 wbuf[4096];
    Io_BufWriter bw;
    Io_Writer out;
    Vec3 a = { 1, 2, 3 };
    Vec3 b = { 3, 4, 0 };
    Fmt fa = { .data = &a, .write = write_vec3 };
    Fmt fb = { .data = &b, .write = write_vec3 };

    iobw_init(&bw, iow_stdout(), wbuf, sizeof(wbuf));
    out = iobw_writer(&bw);

    /* Fmts are values: the same callback can be reused any number of times. */
    iw_writef(out, sv_from_cstr((u8 *)"fmt_custom:\n"));
    iw_writef(out, sv_from_cstr((u8 *)"  a = %v\n"), fa);
    iw_writef(out, sv_from_cstr((u8 *)"  a sumsq = %r\n"), fa);
    iw_writef(out, sv_from_cstr((u8 *)"  b = %v\n"), fb);
    iw_writef(out, sv_from_cstr((u8 *)"  b sumsq = %r\n"), fb);

    iobw_flush(&bw);

    return EXIT_SUCCESS;
}
