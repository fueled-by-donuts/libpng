/* fdiff base.so new.so what seed count [raw files]: the row given to deflate by two builds of png_write_find_filter.
 * Every buffer ends at, or starts just after, an unreadable page. */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
typedef unsigned char u8;
typedef size_t (*run)(u8 *, u8 *, u8 *, u8 *, size_t, int, int, u8 *);
static run F[2];
static unsigned long long s = 88172645463325252ull;
static unsigned rnd(void) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (unsigned)(s >> 24); }
#define PG 4096
static size_t cap;                       /* usable bytes per buffer */
static u8 *G[4], *out[2];
static u8 *guarded(void) { u8 *p = mmap(0, cap + 2 * PG, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
   mprotect(p, PG, PROT_NONE); mprotect(p + PG + cap, PG, PROT_NONE); return p + PG; }
static long cases, bad, wins[6];
static u8 *R, *P;                        /* contents: row and previous row, filter bytes included */
static void one(size_t rb, int depth, int mask, int notst, int atend)
{
   int k; size_t n[2]; u8 *b[4]; int f = mask & 0xf0, many = (f & (f - 1)) != 0;
   int noprev = (mask & 0xe0) == 0 && (rnd() & 1);
   for (k = 0; k < 4; k++) b[k] = atend ? G[k] + cap - (rb + 1) : G[k];
   for (k = 0; k < 2; k++)
   {
      memcpy(b[0], R, rb + 1); memcpy(b[1], P, rb + 1); memset(b[2], 0xa5, rb + 1); memset(b[3], 0x5a, rb + 1);
      n[k] = F[k](b[0], noprev ? 0 : b[1], (mask & 0xf0) == 0 ? 0 : b[2], notst || !many ? 0 : b[3], rb, depth, mask, out[k]);
      if (memcmp(b[0], R, rb + 1) || memcmp(b[1], P, rb + 1)) { printf("source row changed\n"); bad++; }
   }
   cases++;
   if (n[0] != rb + 1 || n[1] != n[0] || memcmp(out[0], out[1], rb + 1))
      { if (bad++ < 5) printf("DIFFER rb=%zu depth=%d mask=%x notst=%d: filter %d / %d\n", rb, depth, mask, notst, out[0][0], out[1][0]); }
   else wins[out[0][0]]++;
}
static void fill(u8 *r, size_t rb, int kind, int bpp)
{
   static const u8 edge[8] = {0, 1, 127, 128, 129, 254, 255, 64}; size_t i;
   for (i = 1; i <= rb; i++)
      switch (kind)
      {
         case 0: r[i] = (u8)rnd(); break;
         case 1: r[i] = (u8)((i > (size_t)bpp ? r[i - bpp] : 100) + rnd() % 7 - 3); break;   /* smooth */
         case 2: r[i] = 0; break;
         case 3: r[i] = edge[rnd() & 7]; break;
         case 4: r[i] = 128; break;
         case 5: r[i] = (u8)(rnd() % 32 ? (i > 1 ? r[i - 1] : 0) : rnd()); break;             /* flat areas */
         case 6: r[i] = (u8)(rnd() & 1); break;
         default: r[i] = (u8)(i * 3); break;
      }
   r[0] = 0;
}
int main(int c, char **v)
{
   static const int depth[9] = {1, 2, 4, 8, 16, 24, 32, 48, 64}; int k; long n = atol(v[5]); size_t i;
   for (k = 0; k < 2; k++) { void *l = dlopen(v[1 + k], RTLD_NOW | RTLD_LOCAL); if (!l) { puts(dlerror()); return 2; } 
      F[k] = (run)dlsym(l, "f_run"); }
   s ^= strtoull(v[4], 0, 0) * 0x9E3779B97F4A7C15ull;
   cap = 65 * PG; for (k = 0; k < 4; k++) G[k] = guarded();
   for (k = 0; k < 2; k++) out[k] = malloc(cap + 1);
   R = malloc(cap); P = malloc(cap);
   if (!strcmp(v[3], "widths"))        /* every width 1..300 x depth x all 32 masks, n contents each */
   {
      int w, d, m; long q;
      for (w = 1; w <= 300; w++) for (d = 0; d < 9; d++) for (q = 0; q < n; q++)
      {
         size_t rb = ((size_t)w * depth[d] + 7) / 8; int bpp = (depth[d] + 7) / 8, kind = rnd() % 8;
         fill(R, rb, kind, bpp);
         switch (rnd() % 5) { case 0: memcpy(P, R, rb + 1); break; case 1: memset(P, 0, rb + 1); break;
            case 2: for (i = 1; i <= rb; i++) P[i] = (u8)(R[i] + rnd() % 5 - 2); P[0] = 0; break; default: fill(P, rb, rnd() % 8, bpp); }
         for (m = 0; m < 32; m++) one(rb, depth[d], m << 3 | (rnd() % 16 ? 0 : (int)(rnd() & 7)), rnd() % 16 == 0, rnd() & 1);
      }
   }
   else if (!strcmp(v[3], "ties"))     /* rows whose sums tie or miss a tie by one: a few bytes differ from flat */
   {
      for (; n > 0; n--)
      {
         int d = rnd() % 9, bpp = (depth[d] + 7) / 8; size_t rb = bpp * (1 + rnd() % 60); int e = rnd() % 4, base = rnd() % 3 ? 0 : (int)(rnd() & 255);
         memset(R, base, rb + 1); memset(P, base, rb + 1); R[0] = P[0] = 0;
         while (e--) (rnd() & 1 ? R : P)[1 + rnd() % rb] = (u8)(base + (rnd() & 1 ? 1 : -1) * (int)(1 + rnd() % 2));
         one(rb, depth[d], (rnd() & 31) << 3, 0, rnd() & 1);
      }
   }
   else if (!strcmp(v[3], "paeth"))    /* every a, b, c, as the only filter and against others */
   {
      unsigned long t = 0; size_t rb = 4096, g;
      while (t < 1ul << 24)
      {
         for (g = 0; g < rb; g += 16) for (i = 0; i < 8; i++, t++)
            { R[1 + g + i] = (u8)t; P[1 + g + i] = (u8)(t >> 8); P[1 + g + 8 + i] = (u8)(t >> 16); R[1 + g + 8 + i] = (u8)rnd(); }
         R[0] = P[0] = 0; one(rb, 64, 0x80, 0, 1); one(rb, 64, 0x88, 0, 1); one(rb, 64, 0xf8, 0, 1);
      }
   }
   else if (!strcmp(v[3], "large"))
      for (; n > 0; n--)
      {
         int d = rnd() % 9; size_t rb = 1000 + rnd() % (cap - 1001); int bpp = (depth[d] + 7) / 8; rb -= rb % bpp;
         fill(R, rb, rnd() % 8, bpp); fill(P, rb, rnd() % 8, bpp); one(rb, depth[d], (rnd() & 31) << 3, rnd() % 16 == 0, rnd() & 1);
      }
   else                                 /* rows of real images: consecutive pairs, random crops, all masks */
      for (k = 6; k < c; k++)
      {
         FILE *f = fopen(v[k], "rb"); unsigned h[4]; u8 *px; long q; int m; if (fread(h, 4, 4, f) != 4) return 2;
         px = malloc((size_t)h[1] * h[2]); if (fread(px, h[2], h[1], f) != h[1]) return 2; fclose(f);
         for (q = 0; q < n; q++)
         {
            unsigned bpp = h[3] / 8, y = 1 + rnd() % (h[1] - 1), x = rnd() % 3 ? 0 : rnd() % (h[2] / bpp) * bpp; size_t rb = rnd() % 3 ? h[2] - x : bpp * (1 + rnd() % ((h[2] - x) / bpp));
            R[0] = P[0] = 0; memcpy(R + 1, px + (size_t)y * h[2] + x, rb); memcpy(P + 1, px + (size_t)(y - 1) * h[2] + x, rb);
            for (m = 0; m < 32; m++) one(rb, h[3], m << 3, 0, rnd() & 1);
         }
         free(px);
      }
   printf("%s: %ld rows, %ld differ; filter chosen none %ld sub %ld up %ld avg %ld paeth %ld\n", v[3], cases, bad, wins[0], wins[1], wins[2], wins[3], wins[4]);
   return bad != 0;
}
