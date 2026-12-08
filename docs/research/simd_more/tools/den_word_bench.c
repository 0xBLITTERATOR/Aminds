/* den_word_bench.c - SIMD-more RESEARCH prototype (Roadmap section 6: no Gate, no src/ change; may be discarded).
 *
 * QUESTION: what does Denise's planar-to-pixel + palette cost per fetched word today, and what would it cost as a PER-WORD kernel
 * (the form R0553 3.4 said is the only one that could pay), in (S1) the best scalar spelling and (N1/N2) NEON intrinsics?
 *
 * BASELINE S0 IS TODAY'S CODE, NOT A COPY: this file #includes src/machine/am_denise.c (single-TU shape of R0553's test_denise_sprq.c)
 * and drives the real den_shift_cck (R0551's delayed-load form) and the real den_cpath + den_colour for one freshly loaded word
 * (left = 16, nothing pending): 8 colour clocks (lores) or 4 (hires), 4 periods each, one colour selection per period.
 *
 * DIFFERENTIAL: the kernels' per-period code[] and colour[] arrays, and the state den_sr / den_out / den_dl.left they would leave,
 * must equal S0's on every draw: random words, random palette, hires/lores, BPU 0..7, cpath 0 (ordinary) and 3 (EHB).
 * Out of scope here and falling back to today's code: dual playfield (cpath 1), HAM (cpath 2: sequential hold), a load decision
 * inside the word (scroll), a mid-word register write.
 *
 * build (host): gcc -O3 -I include -I src/machine -DAM_DENISE_HOISTS_SELFTEST den_word_bench.c -o den_word_bench
 */
#define AM_DENISE_HOISTS_SELFTEST
#include "am_denise.c"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <arm_neon.h>

static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
static uint64_t rnd64(void) { uint64_t x = g_rng; x ^= x >> 12; x ^= x << 25; x ^= x >> 27; g_rng = x; return x * 0x2545F4914F6CDD1Dull; }

static am_denise_t g_den;

/* ---------------------------------------------------------------- S0: today's code */
typedef struct { uint8_t code[32]; uint16_t rgb[32]; uint8_t den_out; uint16_t sr[6]; uint8_t left0, left1, srleft; } word_out_t;

__attribute__((noinline))
static void s0_word(am_denise_t *den, int hires, unsigned bpu, uint8_t cpath, const uint16_t w[6], word_out_t *o)
{
    unsigned c, q, i, ncck = hires ? 4u : 8u, n = 0;
    uint8_t bq[4];
    den->den_pf_quiet = 0u; den->den_dl.n = 0u; den->den_dl.left[0] = 16u; den->den_dl.left[1] = 16u;
    for (i = 0; i < 6; i++) den->den_sr[i] = w[i];
    for (c = 0; c < ncck; c++) {
        den_shift_cck(den, hires, (uint8_t)bpu, 0u, 0u, bq);
        for (q = 0; q < 4; q++, n++) {
            uint8_t code, p1, p2;
            o->rgb[n] = den_colour(den, bq[q], cpath, 0, &code, &p1, &p2);
            o->code[n] = code;
        }
    }
    o->den_out = den->den_out; for (i = 0; i < 6; i++) o->sr[i] = den->den_sr[i];
    o->left0 = den->den_dl.left[0]; o->left1 = den->den_dl.left[1]; o->srleft = den->den_sr_left;
}

#include "den_kernels.h"

/* ---------------------------------------------------------------- differential and timing */
static unsigned shown_of(int hires, unsigned bpu) { return (bpu == 7u) ? (hires ? 0u : 6u) : bpu; }

static int check_one(int hires, unsigned bpu, int ehb, const uint16_t w16[8], const word_out_t *s0, const kw_out_t *k, const char *nm)
{
    unsigned n, nper = hires ? 16u : 32u, i;
    for (n = 0; n < nper; n++) {
        unsigned px = hires ? n : n / 2u;
        if (s0->code[n] != k->code[px] || s0->rgb[n] != k->rgb[px]) { printf("MISMATCH %s hires=%d bpu=%u ehb=%d period %u: code %02x/%02x rgb %04x/%04x\n", nm, hires, bpu, ehb, n, s0->code[n], k->code[px], s0->rgb[n], k->rgb[px]); return 1; }
    }
    if (s0->den_out != k->den_out) { printf("MISMATCH %s den_out %02x/%02x\n", nm, s0->den_out, k->den_out); return 1; }
    for (i = 0; i < 6; i++) if (s0->sr[i] != 0) { printf("S0 left a non-empty serializer\n"); return 1; }
    if (s0->left0 != 0 || s0->left1 != 0 || s0->srleft != 0) { printf("S0 left counts non-zero\n"); return 1; }
    (void)w16;
    return 0;
}

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + 1e-9 * t.tv_nsec; }

#define NW 4096
static uint16_t W[NW][8] __attribute__((aligned(16)));
static word_out_t S0O[NW];
static kw_out_t KO[NW];

int main(int argc, char **argv)
{
    long ndiff = (argc > 1) ? atol(argv[1]) : 2000000, mism = 0, tested = 0, d;
    ptab_t pt; unsigned i, rep;
    init_tables();
    memset(&g_den, 0, sizeof g_den);
    /* ---- differential: random + boundary-weighted ---- */
    for (d = 0; d < ndiff; d++) {
        int hires = (int)(rnd64() & 1u), ehb;
        unsigned bpu = (unsigned)(rnd64() % 8u), shown;
        uint16_t w[8] __attribute__((aligned(16))) = {0};
        word_out_t s0; kw_out_t k;
        uint64_t r = rnd64();
        unsigned cp;
        for (i = 0; i < 6; i++) { uint64_t m = rnd64(); w[i] = (uint16_t)((r >> i) & 1u ? ((m & 3u) == 0 ? 0 : (m & 3u) == 1 ? 0xFFFFu : (uint16_t)(m >> 8)) : (uint16_t)(m >> 8)); }
        for (i = 0; i < 32; i++) g_den.colour[i] = (uint16_t)(rnd64() >> 20);
        /* cpath as den_cpath derives it: EHB when bpu==6 or (bpu==7 && !hires) with HOMOD=0, DBLPF=0 */
        cp = den_cpath((uint16_t)((hires ? AM_CHIPSET_BPLCON0_HIRES : 0u) | ((unsigned)bpu << AM_CHIPSET_BPLCON0_BPU_SHIFT)));
        if (cp != 0u && cp != 3u) continue;
        ehb = (cp == 3u); shown = shown_of(hires, bpu);
        s0_word(&g_den, hires, bpu, (uint8_t)cp, w, &s0);
        build_ptab(&pt, g_den.colour, ehb);
        s1_word(w, shown, &pt, &k);  mism += check_one(hires, bpu, ehb, w, &s0, &k, "S1");
        n1_word(w, shown, &pt, &k);  mism += check_one(hires, bpu, ehb, w, &s0, &k, "N1");
        if (!ehb) { n2_word(w, shown, &pt, &k); mism += check_one(hires, bpu, ehb, w, &s0, &k, "N2"); }
        tested++;
        if (mism > 20) break;
    }
    printf("DIFFERENTIAL vs today's den_shift_cck + den_colour: %ld words tested (S1, N1, and N2 on the ordinary path), mismatches %ld\n", tested, mism);
    if (mism) return 1;

    /* ---- timing: lores 5 planes ordinary (the common demo mode), lores 6 planes EHB, hires 4 planes ---- */
    struct { const char *name; int hires; unsigned bpu; int ehb; } cfg[] = {
        {"lores BPU5 ordinary", 0, 5, 0}, {"lores BPU3 ordinary", 0, 3, 0}, {"lores BPU6 EHB", 0, 6, 1}, {"hires BPU4 ordinary", 1, 4, 0}, {"lores BPU1 (Workbench-like 2 colours)", 0, 1, 0}};
    printf("%-38s %9s %9s %9s %9s %9s %9s   (ns per fetched word of 16 pixels, host, min of 25 x %d words)\n", "config", "S0 today", "S1 scal", "N1 4tbl", "N2 2tbl", "S1+tab", "N1+tab", NW);
    for (unsigned c = 0; c < sizeof cfg / sizeof cfg[0]; c++) {
        int hires = cfg[c].hires; unsigned bpu = cfg[c].bpu, shown = shown_of(hires, bpu); int ehb = cfg[c].ehb;
        uint8_t cp = (uint8_t)den_cpath((uint16_t)((hires ? AM_CHIPSET_BPLCON0_HIRES : 0u) | (bpu << AM_CHIPSET_BPLCON0_BPU_SHIFT)));
        double best[6] = {1e9, 1e9, 1e9, 1e9, 1e9, 1e9}; volatile unsigned sink = 0;
        for (unsigned n = 0; n < NW; n++) for (i = 0; i < 6; i++) W[n][i] = (uint16_t)(rnd64() >> 17);
        for (i = 0; i < 32; i++) g_den.colour[i] = (uint16_t)(rnd64() >> 20);
        build_ptab(&pt, g_den.colour, ehb);
        for (rep = 0; rep < 25; rep++) {
            double t0, t1; unsigned n;
            t0 = now(); for (n = 0; n < NW; n++) { s0_word(&g_den, hires, bpu, cp, W[n], &S0O[n]); } t1 = now(); if ((t1 - t0) / NW * 1e9 < best[0]) best[0] = (t1 - t0) / NW * 1e9; sink += S0O[rep].rgb[1];
            t0 = now(); for (n = 0; n < NW; n++) { s1_word(W[n], shown, &pt, &KO[n]); } t1 = now(); if ((t1 - t0) / NW * 1e9 < best[1]) best[1] = (t1 - t0) / NW * 1e9; sink += KO[rep].rgb[1];
            t0 = now(); for (n = 0; n < NW; n++) { n1_word(W[n], shown, &pt, &KO[n]); } t1 = now(); if ((t1 - t0) / NW * 1e9 < best[2]) best[2] = (t1 - t0) / NW * 1e9; sink += KO[rep].rgb[1];
            t0 = now(); for (n = 0; n < NW; n++) { n2_word(W[n], shown, &pt, &KO[n]); } t1 = now(); if ((t1 - t0) / NW * 1e9 < best[3]) best[3] = (t1 - t0) / NW * 1e9; sink += KO[rep].rgb[1];
            /* with the per-palette table REBUILT for every word (the worst case: a Copper colour change per word) */
            t0 = now(); for (n = 0; n < NW; n++) { build_ptab(&pt, g_den.colour, ehb); s1_word(W[n], shown, &pt, &KO[n]); } t1 = now(); if ((t1 - t0) / NW * 1e9 < best[4]) best[4] = (t1 - t0) / NW * 1e9; sink += KO[rep].rgb[1];
            t0 = now(); for (n = 0; n < NW; n++) { build_ptab(&pt, g_den.colour, ehb); n1_word(W[n], shown, &pt, &KO[n]); } t1 = now(); if ((t1 - t0) / NW * 1e9 < best[5]) best[5] = (t1 - t0) / NW * 1e9; sink += KO[rep].rgb[1];
        }
        printf("%-38s %9.1f %9.1f %9.1f %9.1f %9.1f %9.1f\n", cfg[c].name, best[0], best[1], best[2], best[3], best[4], best[5]);
        (void)sink;
    }
    return 0;
}
