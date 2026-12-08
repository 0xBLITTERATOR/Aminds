/* blt_bench.c - SIMD-more RESEARCH prototype (no Gate, no src/ change). The Blitter's two arithmetic kernels, today's text verbatim against
 * the best scalar spellings, with a differential (0 mismatches required) and a host timing; static instruction counts are taken with the board compiler.
 *   MINTERM: S0 = blt_minterm (src/machine/am_chipset.c:7166, verbatim). S1 = eight per-blit masks, branch-free. S2 = a three-level select tree on per-blit masks.
 *   FILL   : S0 = the 16-iteration bit loop of blt_area_word step 6 (am_chipset.c:7412-7425, verbatim logic). S1 = parallel-prefix XOR (exact: carry_i = fci ^ XOR_{k<i} in_k).
 * A NEON form is NOT written for these: both kernels take ONE 16-bit word whose inputs (A, B, C) arrive one colour clock apart through the bus arbiter
 * and whose result may be read back by a LATER word of the same blit (overlapping D/C), so words of a blit cannot be batched across lanes without breaking
 * the cycle-exact slot order (ADR-0036 D5); a 16-bit-wide operation has no lanes to fill.
 * build: gcc -O3 blt_bench.c -o blt_bench */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>
static uint64_t g_rng = 0x1234567887654321ull;
static uint64_t rnd64(void) { uint64_t x = g_rng; x ^= x >> 12; x ^= x << 25; x ^= x >> 27; g_rng = x; return x * 0x2545F4914F6CDD1Dull; }

__attribute__((noinline)) static uint16_t mt0(uint8_t lf, uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t na = (uint16_t)~a, nb = (uint16_t)~b, nc = (uint16_t)~c, d = 0u;
    if ((lf & 0x80u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & b  & c )); }
    if ((lf & 0x40u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & b  & nc)); }
    if ((lf & 0x20u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & nb & c )); }
    if ((lf & 0x10u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & nb & nc)); }
    if ((lf & 0x08u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & b  & c )); }
    if ((lf & 0x04u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & b  & nc)); }
    if ((lf & 0x02u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & nb & c )); }
    if ((lf & 0x01u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & nb & nc)); }
    return d;
}
typedef struct { uint16_t m[8]; } mm_t;                     /* per-blit: bit k of LF as an all-ones/all-zero mask (computed once at blt_start) */
static mm_t mm_make(uint8_t lf) { mm_t t; unsigned k; for (k = 0; k < 8; k++) t.m[k] = (lf >> k) & 1u ? 0xFFFFu : 0u; return t; }
__attribute__((noinline)) static uint16_t mt1(const mm_t *t, uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t na = (uint16_t)~a, nb = (uint16_t)~b, nc = (uint16_t)~c;
    return (uint16_t)((t->m[7] & a & b & c) | (t->m[6] & a & b & nc) | (t->m[5] & a & nb & c) | (t->m[4] & a & nb & nc)
                    | (t->m[3] & na & b & c) | (t->m[2] & na & b & nc) | (t->m[1] & na & nb & c) | (t->m[0] & na & nb & nc));
}
#define SEL(x, p, q) ((uint16_t)((q) ^ ((x) & ((p) ^ (q)))))   /* x ? p : q, bitwise */
__attribute__((noinline)) static uint16_t mt2(const mm_t *t, uint16_t a, uint16_t b, uint16_t c)
{   /* LF bit index = A*4 + B*2 + C */
    uint16_t c3 = SEL(c, t->m[7], t->m[6]), c2 = SEL(c, t->m[5], t->m[4]), c1 = SEL(c, t->m[3], t->m[2]), c0 = SEL(c, t->m[1], t->m[0]);
    uint16_t b1 = SEL(b, c3, c2), b0 = SEL(b, c1, c0);
    return SEL(a, b1, b0);
}
/* NOTE: mt2 selects among masks, so c3.. are 16-bit words whose bit i is the answer for that pixel's (A,B,C) - exact because masks are all-ones/all-zero. */
__attribute__((noinline)) static uint16_t fill0(uint16_t d, int ife, uint8_t *carry)
{
    uint16_t out = 0u; unsigned i;
    for (i = 0u; i < 16u; i++) {
        uint8_t in = (uint8_t)((d >> i) & 1u);
        uint8_t bit = (uint8_t)(ife ? (uint8_t)(in | *carry) : (uint8_t)(in ^ *carry));
        *carry = (uint8_t)(*carry ^ in);
        if (bit != 0u) { out = (uint16_t)(out | (uint16_t)(1u << i)); }
    }
    return out;
}
__attribute__((noinline)) static uint16_t fill1(uint16_t d, int ife, uint8_t *carry)
{
    uint32_t x = d;
    x ^= x << 1; x ^= x << 2; x ^= x << 4; x ^= x << 8;                         /* x_i = XOR_{k<=i} in_k  (bits 0..15 valid; bit 15..: we need P_15 too) */
    uint16_t P = (uint16_t)x;
    uint16_t cvec = (uint16_t)((uint16_t)(P << 1) ^ (*carry ? 0xFFFFu : 0u));   /* carry_i = fci ^ P_(i-1); (P << 1) has bit 0 clear so carry_0 = fci */
    *carry = (uint8_t)(*carry ^ (uint8_t)((P >> 15) & 1u));                       /* carry_16 = fci ^ P_15 */
    return ife ? (uint16_t)(d | cvec) : (uint16_t)(d ^ cvec);
}
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }
#define N 8192
static uint16_t A[N], B[N], C[N], R[N]; static uint8_t LF[N];
int main(void)
{
    long mism = 0, n = 0; unsigned lf, i, rep; volatile uint32_t sink = 0;
    for (lf = 0; lf < 256; lf++) { mm_t t = mm_make((uint8_t)lf);
        for (i = 0; i < 20000; i++) { uint16_t a = (uint16_t)rnd64(), b = (uint16_t)rnd64(), c = (uint16_t)rnd64(); uint16_t r = mt0((uint8_t)lf, a, b, c);
            if (r != mt1(&t, a, b, c) || r != mt2(&t, a, b, c)) mism++; n++; } }
    printf("MINTERM differential: all 256 LF x 20000 random (A,B,C) = %ld cases, mismatches %ld (S1 and S2 vs verbatim S0)\n", n, mism);
    long fm = 0, fn = 0;
    for (i = 0; i < 4000000; i++) { uint16_t d = (uint16_t)rnd64(); uint8_t c0 = (uint8_t)(rnd64() & 1), c1 = c0; int ife = (int)(rnd64() & 1);
        if (i < 70000) d = (uint16_t)i;   /* every d exhaustively, both carries and both modes follow from the draws */
        uint16_t r0 = fill0(d, ife, &c0), r1 = fill1(d, ife, &c1); if (r0 != r1 || c0 != c1) fm++; fn++; }
    for (unsigned d = 0; d < 65536; d++) for (int ife = 0; ife < 2; ife++) for (unsigned ci = 0; ci < 2; ci++) { uint8_t c0 = (uint8_t)ci, c1 = (uint8_t)ci; if (fill0((uint16_t)d, ife, &c0) != fill1((uint16_t)d, ife, &c1) || c0 != c1) fm++; fn++; }
    printf("FILL differential: %ld cases (65,536 words x 2 modes x 2 carries exhaustive, plus 4,000,000 random), mismatches %ld\n", fn, fm);
    for (i = 0; i < N; i++) { A[i] = (uint16_t)rnd64(); B[i] = (uint16_t)rnd64(); C[i] = (uint16_t)rnd64(); LF[i] = 0xCA; }
    double best[3] = {1e9, 1e9, 1e9}, fb[2] = {1e9, 1e9}; mm_t t = mm_make(0xCA);
    for (rep = 0; rep < 30; rep++) { double t0, t1;
        t0 = now(); for (i = 0; i < N; i++) R[i] = mt0(LF[i], A[i], B[i], C[i]); t1 = now(); if ((t1 - t0) / N * 1e9 < best[0]) best[0] = (t1 - t0) / N * 1e9; sink += R[rep];
        t0 = now(); for (i = 0; i < N; i++) R[i] = mt1(&t, A[i], B[i], C[i]); t1 = now(); if ((t1 - t0) / N * 1e9 < best[1]) best[1] = (t1 - t0) / N * 1e9; sink += R[rep];
        t0 = now(); for (i = 0; i < N; i++) R[i] = mt2(&t, A[i], B[i], C[i]); t1 = now(); if ((t1 - t0) / N * 1e9 < best[2]) best[2] = (t1 - t0) / N * 1e9; sink += R[rep];
        uint8_t c0 = 0, c1 = 0;
        t0 = now(); for (i = 0; i < N; i++) R[i] = fill0(A[i], 0, &c0); t1 = now(); if ((t1 - t0) / N * 1e9 < fb[0]) fb[0] = (t1 - t0) / N * 1e9; sink += R[rep] + c0;
        t0 = now(); for (i = 0; i < N; i++) R[i] = fill1(A[i], 0, &c1); t1 = now(); if ((t1 - t0) / N * 1e9 < fb[1]) fb[1] = (t1 - t0) / N * 1e9; sink += R[rep] + c1; }
    printf("MINTERM ns/word (LF=$CA, the cookie-cut; host): S0 verbatim %.2f  S1 masks %.2f  S2 select-tree %.2f\n", best[0], best[1], best[2]);
    printf("FILL    ns/word (host): S0 16-iteration loop %.2f  S1 prefix-xor %.2f\n", fb[0], fb[1]);
    return mism || fm;
}
