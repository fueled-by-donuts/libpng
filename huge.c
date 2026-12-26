/* rows around SIZE_MAX/128 in a 32-bit process */
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char u8; typedef size_t (*run)(u8 *, u8 *, u8 *, u8 *, size_t, int, int, u8 *);
int main(int c, char **v)
{
   size_t lim = (size_t)-1 / 128, i, L[6]; int k, m, j, bad = 0, cases = 0; u8 *b[4], *R, *P, *o[2]; run F[2]; size_t cap = lim + 4096; (void)c;
   L[0] = lim - 16; L[1] = lim - 1; L[2] = lim; L[3] = lim + 1; L[4] = lim + 40; L[5] = 100000;
   for (k = 0; k < 2; k++) { F[k] = (run)dlsym(dlopen(v[k + 1], RTLD_NOW), "f_run"); o[k] = malloc(cap); }
   for (k = 0; k < 4; k++) b[k] = malloc(cap);
   R = malloc(cap); P = malloc(cap); if (!R || !P || !o[1]) return puts("no memory");
   for (j = 0; j < 3; j++) /* all distances 128, the largest sum there is; noise; smooth */
   {
      unsigned s = 1; for (i = 0; i < cap; i++) { s = s * 1103515245u + 12345u; R[i] = (u8)(j == 0 ? 128 : j == 1 ? s >> 16 : i / 9); P[i] = (u8)(j == 0 ? 0 : j == 1 ? s >> 24 : i / 7); }
      R[0] = P[0] = 0;
      for (i = 0; i < 6; i++) for (m = 0; m < 32; m++)
      {
         size_t n[2]; for (k = 0; k < 2; k++) { memcpy(b[0], R, L[i] + 1); memcpy(b[1], P, L[i] + 1); n[k] = F[k](b[0], b[1], b[2], b[3], L[i], 8, m << 3, o[k]); }
         cases++; if (n[0] != n[1] || n[0] != L[i] + 1 || memcmp(o[0], o[1], n[0])) { bad++; printf("DIFFER %zu %x\n", L[i], m << 3); }
      }
   }
   printf("size_t %zu bytes, rows to %zu bytes: %d rows, %d differ\n", sizeof(size_t), L[4], cases, bad); return bad;
}
