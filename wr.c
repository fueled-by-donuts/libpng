/* wr out.txt masks(all|few) files... : re-encode images through this build of libpng with many settings; one line per file written:
 * settings, size, hash of the bytes, warnings. Linked once with the original library and once with the new one. */
#include <png.h>
#include <zlib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned long long h; static size_t n, warned; static char err[200];
static void put(png_structp p, png_bytep d, size_t l) { size_t i; (void)p; n += l; for (i = 0; i < l; i++) h = (h ^ d[i]) * 0x100000001b3ull; }
static void flush(png_structp p) { (void)p; }
static void warn(png_structp p, png_const_charp m) { (void)p; (void)m; warned++; }
static void fail(png_structp p, png_const_charp m) { snprintf(err, sizeof err, "%s", m); longjmp(png_jmpbuf(p), 1); }
static FILE *O;
/* extra: 0 plain, 1 rows of each pass made by libpng (interlace handling), 2 filters changed while writing, 3 flush every 3 rows,
 * 4 small output buffer, 5 small window, 6 write transforms, 7 filters given as PNG_FILTER_VALUE_*, 8 start with one filter and add more */
static void enc(png_structp r, png_infop ri, const char *name, int mask, int lace, int level, int strat, int extra)
{
   png_uint_32 W = png_get_image_width(r, ri), H = png_get_image_height(r, ri), y; png_bytepp rows = png_get_rows(r, ri);
   int depth = png_get_bit_depth(r, ri), ct = png_get_color_type(r, ri), pass, np = 1;
   png_structp p = png_create_write_struct(PNG_LIBPNG_VER_STRING, 0, fail, warn); png_infop i = png_create_info_struct(p);
   png_colorp pal; int npal;
   h = 0xcbf29ce484222325ull; n = warned = 0; err[0] = 0;
   if (!setjmp(png_jmpbuf(p)))
   {
      png_set_write_fn(p, 0, put, flush); png_set_IHDR(p, i, W, H, depth, ct, lace, 0, 0);
      if (png_get_PLTE(r, ri, &pal, &npal)) png_set_PLTE(p, i, pal, npal);
      png_set_compression_level(p, level); if (strat >= 0) png_set_compression_strategy(p, strat);
      if (mask >= 0) png_set_filter(p, 0, extra == 7 ? (mask >> 3) & 7 : extra == 8 ? (mask & -mask) : mask);
      if (extra == 3) png_set_flush(p, 3);
      if (extra == 4) png_set_compression_buffer_size(p, 100);
      if (extra == 5) png_set_compression_window_bits(p, 9);
      png_write_info(p, i);
      if (extra == 6) { png_set_bgr(p); png_set_swap(p); png_set_packswap(p); png_set_invert_mono(p); png_set_swap_alpha(p); }
      if (lace) np = png_set_interlace_handling(p);
      for (pass = 0; pass < np; pass++) for (y = 0; y < H; y++)
      {
         if (extra == 2 && y % 5 == 4) png_set_filter(p, 0, (mask * (int)(y + 3) + pass * 40) & 0xf8);
         if (extra == 8 && y == H / 2) png_set_filter(p, 0, mask);
         png_write_row(p, rows[y]);
      }
      png_write_end(p, i);
   }
   fprintf(O, "%s m%02x i%d l%d s%d x%d\t%zu\t%016llx\t%zu\t%s\n", name, mask, lace, level, strat, extra, n, h, warned, err);
   png_destroy_write_struct(&p, &i);
}
/* rows of an interlaced image given to libpng pass by pass, already picked out by the caller */
static void lace(png_structp r, png_infop ri, const char *name, int mask)
{
   png_uint_32 W = png_get_image_width(r, ri), H = png_get_image_height(r, ri), x, y; png_bytepp rows = png_get_rows(r, ri);
   int depth = png_get_bit_depth(r, ri), ct = png_get_color_type(r, ri), ps, bits = depth * png_get_channels(r, ri);
   png_structp p = png_create_write_struct(PNG_LIBPNG_VER_STRING, 0, fail, warn); png_infop i = png_create_info_struct(p);
   png_colorp pal; int npal; png_bytep t = calloc(1, png_get_rowbytes(r, ri) + 8);
   h = 0xcbf29ce484222325ull; n = warned = 0; err[0] = 0;
   if (!setjmp(png_jmpbuf(p)))
   {
      png_set_write_fn(p, 0, put, flush); png_set_IHDR(p, i, W, H, depth, ct, 1, 0, 0);
      if (png_get_PLTE(r, ri, &pal, &npal)) png_set_PLTE(p, i, pal, npal);
      png_set_filter(p, 0, mask); png_write_info(p, i);
      for (ps = 0; ps < 7; ps++)
      {
         if (PNG_PASS_COLS(W, ps) == 0) continue;
         for (y = PNG_PASS_START_ROW(ps); y < H; y += 1u << PNG_PASS_ROW_SHIFT(ps))
         {
            if (bits >= 8) for (x = 0; x < PNG_PASS_COLS(W, ps); x++) memcpy(t + x * (bits / 8), rows[y] + PNG_COL_FROM_PASS_COL(x, ps) * (bits / 8), bits / 8);
            else memcpy(t, rows[y], (PNG_PASS_COLS(W, ps) * bits + 7) / 8);
            png_write_row(p, t);
         }
      }
      png_write_end(p, i);
   }
   fprintf(O, "%s m%02x passes\t%zu\t%016llx\t%zu\t%s\n", name, mask, n, h, warned, err);
   png_destroy_write_struct(&p, &i); free(t);
}
int main(int c, char **v)
{
   int k, few = !strcmp(v[2], "few"); O = fopen(v[1], "w");
   for (k = 3; k < c; k++)
   {
      FILE *f = fopen(v[k], "rb"); int m, la, lv, st, x; static const int L[3] = {1, 6, 9}, S[5] = {-1, Z_FILTERED, Z_HUFFMAN_ONLY, Z_RLE, Z_FIXED};
      png_structp r = png_create_read_struct(PNG_LIBPNG_VER_STRING, 0, fail, warn); png_infop i = png_create_info_struct(r);
      if (setjmp(png_jmpbuf(r))) { fprintf(O, "%s\tunreadable\t%s\n", v[k], err); fclose(f); png_destroy_read_struct(&r, &i, 0); continue; }
      png_init_io(r, f); png_read_png(r, i, PNG_TRANSFORM_IDENTITY, 0); fclose(f);
      /* libpng leaves the unused bits at the end of a row as malloc gave them, which would not be the same in two processes */
      { int spare, y, b = png_get_bit_depth(r, i) * png_get_channels(r, i);
        spare = (int)(8 - png_get_image_width(r, i) * (size_t)b % 8) % 8;
        if (spare) for (y = 0; y < (int)png_get_image_height(r, i); y++) { png_bytep q = png_get_rows(r, i)[y] + png_get_rowbytes(r, i) - 1; *q = (png_byte)((*q >> spare << spare) | ((y * 37) & ((1 << spare) - 1))); } }
      for (m = 0; m < 32; m += few ? 5 : 1)
      {
         for (la = 0; la < 2; la++) for (lv = 0; lv < 3; lv++) for (st = 0; st < 5; st++) if (!few || (lv + st) % 3 == 1) enc(r, i, v[k], m << 3, la, L[lv], S[st], 0);
         for (la = 0; la < 2; la++) for (x = 2; x <= 8; x++) enc(r, i, v[k], m << 3, la, 6, -1, x);
         lace(r, i, v[k], m << 3);
      }
      enc(r, i, v[k], -1, 0, 6, -1, 0); enc(r, i, v[k], -1, 1, 6, -1, 0);    /* libpng's own choice of filters */
      png_destroy_read_struct(&r, &i, 0);
   }
   return fclose(O);
}
