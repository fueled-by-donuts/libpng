/* The real png_write_find_filter of one source tree in a shared object, with deflate() replaced so that the row
 * handed to zlib is captured. Built once per tree and per code path, loaded by fdiff.c and ftime.c. */
#include <stddef.h>
#include <string.h>
#include <zlib.h>
static int cap_deflate(z_streamp z, int flush);
#define deflate cap_deflate
#ifdef COUNT
size_t fcount[5];
#endif
#include PNGWUTIL
#undef deflate
static png_byte *cap_out; static size_t cap_n;
static int cap_deflate(z_streamp z, int flush)
{
   (void)flush;
   if (cap_out != NULL) memcpy(cap_out + cap_n, z->next_in, z->avail_in);
   cap_n += z->avail_in; z->next_in += z->avail_in; z->avail_in = 0;
   return Z_OK;
}
static png_struct S;
#define API __attribute__((visibility("default")))
static void setup(int pixel_depth, int filters)
{
   (void)pixel_depth;
   memset(&S, 0, sizeof S);
   S.zowner = png_IDAT; S.zstream.avail_out = 100; S.num_rows = 0x7fffffff; S.do_filter = (png_byte)filters;
}
/* buffers are the caller's, each row_bytes+1 long; returns the number of bytes written to out */
API size_t f_run(png_byte *row_buf, png_byte *prev_row, png_byte *try_row, png_byte *tst_row, size_t row_bytes,
    int pixel_depth, int filters, png_byte *out)
{
   png_row_info ri; memset(&ri, 0, sizeof ri);
   setup(pixel_depth, filters);
   S.row_buf = row_buf; S.prev_row = prev_row; S.try_row = try_row; S.tst_row = tst_row;
   ri.pixel_depth = (png_byte)pixel_depth; ri.rowbytes = row_bytes;
   cap_out = out; cap_n = 0;
   png_write_find_filter(&S, &ri);
   if (prev_row != NULL && (S.prev_row != row_buf || S.row_buf != prev_row)) return (size_t)-1;
   return cap_n;
}
/* whole image, rows tightly packed; what a writer does per row apart from zlib: copy in, choose, swap */
API size_t f_image(const png_byte *px, size_t row_bytes, size_t h, int pixel_depth, int filters, png_byte *mem, int copy_only)
{
   png_row_info ri; size_t y, n = 0; memset(&ri, 0, sizeof ri);
   setup(pixel_depth, filters);
   memset(mem, 0, 4 * (row_bytes + 64));
   S.row_buf = mem; S.prev_row = mem + row_bytes + 64; S.try_row = S.prev_row + row_bytes + 64; S.tst_row = S.try_row + row_bytes + 64;
   ri.pixel_depth = (png_byte)pixel_depth; ri.rowbytes = row_bytes; cap_out = NULL;
   for (y = 0; y < h; y++)
   {
      memcpy(S.row_buf + 1, px + y * row_bytes, row_bytes);
      if (copy_only) { png_bytep t = S.row_buf; S.row_buf = S.prev_row; S.prev_row = t; n += S.prev_row[row_bytes / 2]; }
      else { cap_n = 0; png_write_find_filter(&S, &ri); n += cap_n; }
   }
   return n;
}
#ifdef COUNT
API void f_count(size_t *c) { memcpy(c, fcount, sizeof fcount); memset(fcount, 0, sizeof fcount); }
#endif
