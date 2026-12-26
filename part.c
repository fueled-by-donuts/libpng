/* part <file.png> <reps>
 * Reads a PNG and writes it with all filters allowed at compression level 6. Times the choice and the application of
 * the filters alone (png_write_find_filter without the calls to deflate and to this program's output function in it): prints its CPU time in ns per row, the
 * whole write in ms and a hash of the files.
 * Link with -Wl,--wrap=png_write_find_filter,--wrap=deflate against either version's static library. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zlib.h>
#include <png.h>
static double part, inner; static long rows; static unsigned long long H = 14695981039346656037ULL;
static double now(void) { struct timespec t; clock_gettime(CLOCK_THREAD_CPUTIME_ID, &t); return t.tv_sec * 1e9 + t.tv_nsec; }
int __real_deflate(z_streamp, int);
int __wrap_deflate(z_streamp z, int f) { double t = now(); int r = __real_deflate(z, f); inner += now() - t; return r; }
void __real_png_write_find_filter(png_structrp, void *);
void __wrap_png_write_find_filter(png_structrp p, void *i) { double t = now(), n = inner; __real_png_write_find_filter(p, i); part += now() - t - (inner - n); rows++; }
static void put(png_structp p, png_bytep b, size_t n) { double t = now(); while (n--) H = (H ^ *b++) * 1099511628211ULL; inner += now() - t; }
static void flush(png_structp p) {}
int main(int argc, char **v) {
  FILE *f = fopen(v[1], "rb"); int reps = atoi(v[2]); if (!f) return 1;
  png_structp r = png_create_read_struct(PNG_LIBPNG_VER_STRING, 0, 0, 0); png_infop ri = png_create_info_struct(r);
  if (setjmp(png_jmpbuf(r))) return 1;
  png_init_io(r, f); png_read_png(r, ri, PNG_TRANSFORM_EXPAND, 0); png_bytepp row = png_get_rows(r, ri); double t = 0;
  for (int k = 0; k <= reps; k++) {
    if (k == 1) { t = now(); part = inner = 0; rows = 0; }
    png_structp w = png_create_write_struct(PNG_LIBPNG_VER_STRING, 0, 0, 0); png_infop wi = png_create_info_struct(w);
    png_set_write_fn(w, 0, put, flush); png_set_filter(w, 0, PNG_ALL_FILTERS); png_set_compression_level(w, 6);
    png_set_IHDR(w, wi, png_get_image_width(r, ri), png_get_image_height(r, ri), png_get_bit_depth(r, ri), png_get_color_type(r, ri), 0, 0, 0);
    png_write_info(w, wi); png_write_image(w, row); png_write_end(w, wi); png_destroy_write_struct(&w, &wi);
  }
  printf("%.1f %.3f %016llx\n", part / rows, (now() - t) / 1e6 / reps, H); return 0;
}
