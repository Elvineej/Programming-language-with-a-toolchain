/* Elya. Copyright (c) 2026 Elvin Elakkattu (https://github.com/Elvineej).
 * SPDX-License-Identifier: PolyForm-Strict-1.0.0 (see LICENSE.md)
 *
 * runtime/float128.c against GCC's __float128 (libgcc's soft-fp, correctly
 * rounded) and libquadmath (spec 2026-12-19-elya-float128 F7): random
 * values of every kind (subnormals, the extremes, infinities, zeros, near
 * one), each operation's bits compared, and each text read back by
 * strtoflt128 and checked to be the shortest that does. Run by
 * scripts/float128.sh. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <quadmath.h>
static void rt_puts(int fd, const char *s) { (void)fd; fputs(s, stderr); }
static void elya_platform_exit(int c) { exit(c); }
static void *elya_alloc(int64_t w) { return calloc((size_t)w, 8); }
static char lastbuf[6000]; static int64_t lastlen;
void *elya_str_lit(int64_t tag, const char *b, int64_t n) { (void)tag; memcpy(lastbuf, b, (size_t)n); lastbuf[n] = 0; lastlen = n; return lastbuf; }
#include "../../runtime/float128.c"
typedef unsigned __int128 U;
static U rnd_state = 0x123456789abcdefULL;
static uint64_t r64(void){ rnd_state = rnd_state * (U)0x5851f42d4c957f2dULL + 1; return (uint64_t)(rnd_state >> 64); }
static U pick(void){
  int k = r64() % 10; U v = ((U)r64() << 64) | r64();
  switch (k) {
    case 0: return v & (((U)1<<127)-1) & ~((U)0x7fff<<112) ; /* subnormal */
    case 1: return ((U)(r64()&1)<<127) | ((U)0x7fff<<112); /* inf */
    case 2: return (U)(r64()&1)<<127; /* zero */
    case 3: { int e = 16383 + (int)(r64()%40) - 20; return ((U)(r64()&1)<<127) | ((U)e<<112) | (v & (((U)1<<112)-1)); }
    case 4: { int e = 1 + (int)(r64()%3); return ((U)(r64()&1)<<127) | ((U)e<<112) | (v & (((U)1<<112)-1)); }
    case 5: { int e = 0x7ffe - (int)(r64()%3); return ((U)(r64()&1)<<127) | ((U)e<<112) | (v & (((U)1<<112)-1)); }
    default: { U x = v; if ((((int)(x>>112))&0x7fff)==0x7fff) x ^= (U)1<<112; return x; }
  }
}
static U q2u(__float128 q){ U u; memcpy(&u,&q,16); return u; }
static __float128 u2q(U u){ __float128 q; memcpy(&q,&u,16); return q; }
static int same(U a, U b){ if (f128_is_nan(a) && f128_is_nan(b)) return 1; return a == b; }
int main(int argc, char **argv){
  long n = argc > 1 ? atol(argv[1]) : 1000000; long bad = 0;
  for (long i = 0; i < n; i++) {
    U a = pick(), b = pick();
    __float128 qa = u2q(a), qb = u2q(b);
    U r;
    if (!same(r = f128_add_bits(a,b), q2u(qa+qb))) { if (bad++<5) printf("add mismatch\n"); }
    if (!same(r = f128_add_bits(a,b ^ ((U)1<<127)), q2u(qa-qb))) { if (bad++<5) printf("sub mismatch\n"); }
    if (!same(r = f128_mul_bits(a,b), q2u(qa*qb))) { if (bad++<5) printf("mul mismatch\n"); }
    if (!same(r = f128_div_bits(a,b), q2u(qa/qb))) { if (bad++<5) printf("div mismatch\n"); }
    if (!same(r = f128_sqrt_bits(a), q2u(sqrtq(qa)))) { if (bad++<5) printf("sqrt mismatch\n"); }
    double da; uint64_t du = r64(); memcpy(&da,&du,8);
    if (!same(f128_of_double_bits(du), q2u((__float128)da))) { if (bad++<5) printf("of_double mismatch\n"); }
    double back = (double)qa; uint64_t bu; memcpy(&bu,&back,8);
    uint64_t mine = f128_to_double_bits(a);
    if (!(back != back && ((mine>>52)&0x7ff)==0x7ff && (mine&0xfffffffffffffULL)) && mine != bu) { if (bad++<5) printf("to_double mismatch\n"); }
    int64_t ii = (int64_t)r64() >> (r64()%64);
    if (!same(f128_of_int_bits(ii), q2u((__float128)ii))) { if (bad++<5) printf("of_int mismatch\n"); }
    int c = f128_cmp(a,b); if (!f128_is_nan(a) && !f128_is_nan(b)) { int qc = qa < qb ? -1 : qa > qb ? 1 : 0; if (c != qc) { if (bad++<5) printf("cmp mismatch\n"); } }
  }
  printf("arith: %ld cases, %ld bad\n", n, bad);
  /* text: reads back, and one digit fewer does not */
  long tbad = 0, tn = argc > 2 ? atol(argv[2]) : 20000;
  for (long i = 0; i < tn; i++) {
    U a = pick(); if (f128_is_nan(a) || f128_is_inf(a) || f128_is_zero(a)) continue;
    void *box = f128_box(0, a); elya_f128_to_string(0, box);
    __float128 back = strtoflt128(lastbuf, NULL);
    if (q2u(back) != a) { if (tbad++<5) printf("text does not read back: %s\n", lastbuf); continue; }
    /* shortest: quadmath's %.{k}Qg for k = digits-1 must not read back */
    int digits = 0; for (char *p = lastbuf; *p; p++) if (*p>='0'&&*p<='9') digits++;
    /* strip leading zeros count */
    char *p = lastbuf; while (*p=='-'||*p=='0'||*p=='.') p++; int sig=0; int seen=0; for (char *s=p; *s; s++) if (*s>='0'&&*s<='9') sig++;
    /* trailing zeros after the last nonzero don't count */
    char *end = lastbuf + strlen(lastbuf) - 1; while (end > p && (*end=='0'||*end=='.')) { if (*end=='0') sig--; end--; }
    (void)seen; (void)digits;
    if (sig > 1) { char fmt[16], buf[128]; snprintf(fmt, sizeof fmt, "%%.%dQe", sig - 2); quadmath_snprintf(buf, sizeof buf, fmt, u2q(a)); if (q2u(strtoflt128(buf,NULL)) == a) { if (tbad++<5) printf("not shortest: %s vs %s\n", lastbuf, buf); } }
  }
  printf("text: %ld cases, %ld bad\n", tn, tbad);
  return bad || tbad;
}
