/*
 * test_lprof.c - R0537 (specs/line_profile.md 5.3) host tests LT1-LT8 and LT10 of the line profile's HAL unit.
 *
 * It #includes the REAL src/hal/rpi4/smp_lprof.c with LP_HOST_SEAM defined and supplies, before the include, lp_cyc over a SCRIPTED clock
 * (each read returns the clock and advances it by a fixed read cost; the tests advance it by the scripted work between reads) and the
 * uart0_puts / uart0_tx_flush stubs that append to a buffer. Build: -DAM_LINE_PROFILE=1 -DAMINDS_LINE_PROFILE=1.
 *
 *   LT1 arithmetic      a scripted machine of 3,130 lines with random B and D, the MEASURED cadence (4 or 5 Paula spans, one presentation span,
 *                       1 or 2 drain spans a line), the read cost 10, the calibration run first; the scripted truth binned independently
 *   LT2 bin edges       LT3 pairing (incl. the window-edge cases of L4, C8)    LT4 the merge      LT5 spans
 *   LT6 calibration     LT7 console goldens (written to lt6.txt, lt7.txt; compared by run_unit_tests.sh against the committed goldens)
 *   LT8 the wrapper     LT10 closure arithmetic
 * LT9 (the grammar checker) and LT11 (the machine does not notice) are run by run_unit_tests.sh; this test writes the captures LT9 needs
 * (lp_run.txt, lp_status.txt, lp_window.txt: what the C printed).
 *
 * Usage: test_lprof <capture-directory>        exit 0 iff every check holds
 */
#define LP_HOST_SEAM 1
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static uint64_t g_now;
static uint64_t g_cost = 10u;                                  /* what one counter read costs */
static inline uint64_t lp_cyc(void) { uint64_t v = g_now; g_now += g_cost; return v; }
static char g_out[1u << 20];
static size_t g_on;
void uart0_puts(const char *s) { size_t l = strlen(s); memcpy(g_out + g_on, s, l); g_on += l; g_out[g_on] = '\0'; }
void uart0_tx_flush(void) {}
uint64_t am_pmu_rpi4_cycles_sync(void) { return 0u; }

#include "smp_lprof.c"
#include "lt7_data.h"

static int g_checks, g_fail;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_fail++; printf("  [FAIL] %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

static uint64_t g_rng = 88172645463325252ull;
static uint64_t rnd(void) { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 7; g_rng ^= g_rng << 17; return g_rng; }

static void out_clear(void) { g_on = 0u; g_out[0] = '\0'; }

/* a fresh profile: the calibration runs on the scripted clock (finding d_in = s_in = the read cost) and leaves the state empty and the stamps on */
static void fresh(void)
{
    g_now = 1000u;
    g_cost = 10u;
    smp_lprof_calibrate(1);
    out_clear();
}

/* one scripted record: bus work b before the replay, the replay d, then the record is closed with the given serial */
static void rec_line(uint64_t b, uint64_t d, unsigned reset_only, unsigned n, unsigned nw, uint64_t serial)
{
    g_now += b;
    am_lprof_den_begin();
    g_now += d;
    am_lprof_den_end(reset_only, n, nw, serial);
}

/* the independent truth (LT1, LT2): floor division, not the C's shifts */
static int e_class(int64_t v)       /* -1 underflow, -2 overflow, else the bin */
{
    if (v < -8192) return -1;
    if (v >= 16384) return -2;
    return (int)((v + 8192) / 128);
}

/* ------------------------------------------------------------------------------------------------------------------------------------ */
static void lt1(void)
{
    enum { LINES = 3130 };
    static int64_t te[4][LINES];
    static uint32_t exp_e[4][192], exp_u[4], exp_o[4], exp_mb[65], exp_md[65];
    static uint64_t exp_us[4], exp_os[4];
    uint64_t serial = 1000u, prevD = 0u, prevP = 0u, prevR = 0u, prevH = 0u, sumD = 0u, sumP = 0u, sumR = 0u, sumH = 0u, sumNp = 0u, sumNr = 0u, sumNh = 0u;
    uint64_t prevpd[5] = { 0u }, prevhd[2] = { 0u };
    unsigned prevnp = 0u, prevnh = 0u, line, g, i;
    long npair = 0, bad = 0;

    fresh();
    CHECK(g_lp.d_in == 10 && g_lp.s_in == 10, "LT1: the calibration found d_in=%lld s_in=%lld, want the read cost 10", (long long)g_lp.d_in, (long long)g_lp.s_in);
    CHECK(g_lp.on == 1, "LT1: the stamps are on after the calibration");
    for (line = 0u; line < LINES; line++) {
        const uint64_t B = 20000u + rnd() % 80000u, D = 5000u + rnd() % 60000u, R = 2000u + rnd() % 6000u;
        const unsigned npl = (line % 2u) ? 5u : 4u;
        const unsigned nhl = line == 0u ? 1u : (unsigned)(((unsigned long)line * 46ul) / 32ul - ((unsigned long)(line - 1u) * 46ul) / 32ul);
        const unsigned n = 40u + (unsigned)(rnd() % 200u), nw = 100u + (unsigned)(rnd() % 900u);
        uint64_t pd[5], hd[2], P = 0u, H = 0u;
        unsigned q;

        for (q = 0u; q < npl; q++) { pd[q] = 80u + rnd() % 200u; P += pd[q]; }
        for (q = 0u; q < nhl && q < 2u; q++) { hd[q] = 2000u + rnd() % 3000u; H += hd[q]; }
        if (line > 0u) {                      /* the previous record's spans lie in the interval before this replay: Paula's, the sink's, the drain's */
            for (q = 0u; q < prevnp; q++) { am_lprof_span_begin(LP_SPAN_PAULA); g_now += prevpd[q]; am_lprof_span_end(LP_SPAN_PAULA); }
            am_lprof_span_begin(LP_SPAN_PRES); g_now += prevR; am_lprof_span_end(LP_SPAN_PRES);
            for (q = 0u; q < prevnh; q++) { am_lprof_span_begin(LP_SPAN_DRAIN); g_now += prevhd[q]; am_lprof_span_end(LP_SPAN_DRAIN); }
            sumNp += prevnp; sumNr += 1u; sumNh += prevnh; sumP += prevP; sumR += prevR; sumH += prevH;
        }
        rec_line(B, D, 0u, n, nw, serial++);
        sumD += D;
        if (line > 0u) {                      /* the true e of each grouping, from the script alone */
            const int64_t e1 = (int64_t)prevD - (int64_t)B;
            te[0][npair] = e1;
            te[1][npair] = e1 + (int64_t)prevP;
            te[2][npair] = e1 + (int64_t)prevP + (int64_t)prevR;
            te[3][npair] = e1 + (int64_t)prevP + (int64_t)prevR + (int64_t)prevH;
            npair++;
            exp_mb[B / 2048u < 64u ? B / 2048u : 64u]++;
        }
        exp_md[D / 2048u < 64u ? D / 2048u : 64u]++;
        prevD = D; prevP = P; prevR = R; prevH = H; prevnp = npl; prevnh = nhl < 2u ? nhl : 2u;
        for (q = 0u; q < 5u; q++) { prevpd[q] = q < npl ? pd[q] : 0u; }
        for (q = 0u; q < 2u; q++) { prevhd[q] = q < nhl ? hd[q] : 0u; }
        if (line % 313u == 312u) { smp_lprof_field(0u, 1u); }
    }
    for (g = 0u; g < 4u; g++) {
        for (long k = 0; k < npair; k++) {
            const int64_t v = te[g][k];
            const int c = e_class(v);
            if (c == -1) { exp_u[g]++; exp_us[g] += (uint64_t)(-v); }
            else if (c == -2) { exp_o[g]++; exp_os[g] += (uint64_t)v; }
            else { exp_e[g][c]++; }
        }
    }
    for (g = 0u; g < 4u; g++) {
        for (i = 0u; i < 192u; i++) { if (exp_e[g][i] != g_win.h.e[g][i]) { bad++; } }
        if (exp_u[g] != g_win.h.eu_n[g] || exp_us[g] != g_win.h.eu_s[g] || exp_o[g] != g_win.h.eo_n[g] || exp_os[g] != g_win.h.eo_s[g]) { bad++; }
    }
    CHECK(npair == LINES - 1, "LT1: %ld pairs, want %d", npair, LINES - 1);
    CHECK(bad == 0, "LT1: %ld mismatching bins or bin sums over 4 groupings x %ld pairs", bad, npair);
    for (i = 0u; i <= 64u; i++) { if (exp_mb[i] != g_win.h.mb[i] || exp_md[i] != g_win.h.md[i]) { bad++; } }
    CHECK(bad == 0, "LT1: the marginals of B and D have %ld mismatching bins", bad);
    CHECK(g_win.cs[0].n == LINES, "LT1: n=%llu", (unsigned long long)g_win.cs[0].n);
    CHECK(g_win.cs[0].d == sumD + 10u * LINES, "LT1: sum of D' (raw) %llu, want %llu", (unsigned long long)g_win.cs[0].d, (unsigned long long)(sumD + 10u * LINES));
    CHECK(g_win.cs[0].np == sumNp && g_win.cs[0].nr == sumNr && g_win.cs[0].nh == sumNh, "LT1: span counts %llu/%llu/%llu, want %llu/%llu/%llu",
          (unsigned long long)g_win.cs[0].np, (unsigned long long)g_win.cs[0].nr, (unsigned long long)g_win.cs[0].nh,
          (unsigned long long)sumNp, (unsigned long long)sumNr, (unsigned long long)sumNh);
    CHECK(g_win.cs[0].p == sumP + 10u * sumNp && g_win.cs[0].r == sumR + 10u * sumNr && g_win.cs[0].h == sumH + 10u * sumNh,
          "LT1: span sums (raw) P' %llu R' %llu H' %llu", (unsigned long long)g_win.cs[0].p, (unsigned long long)g_win.cs[0].r, (unsigned long long)g_win.cs[0].h);
    CHECK(g_lp.bad == 0u && g_win.xs.neg == 0u && g_win.xs.ro == 0u, "LT1: bad=%u neg=%llu ro=%llu", g_lp.bad, (unsigned long long)g_win.xs.neg, (unsigned long long)g_win.xs.ro);
    CHECK(g_win.xs.pr == (uint64_t)npair, "LT1: pr=%llu, want %ld", (unsigned long long)g_win.xs.pr, npair);
    printf("  LT1: %d lines, %ld pairs, np/n=%.3f nr/n=%.3f nh/n=%.3f; %ld mismatching bins\n", LINES, npair, (double)sumNp / LINES, (double)sumNr / LINES, (double)sumNh / LINES, bad);
}

static void lt2(void)
{
    static const int64_t vals[] = { -8193, -8192, -8191, -1, 0, 127, 128, 16383, 16384, 40000 };
    static const int want[]     = { -1,    0,     0,     63, 64, 64,  65,  191,   -2,    -2 };   /* -1 underflow, -2 overflow */
    static const int64_t mv[]   = { -5, 0, 2047, 2048, 131071, 131072 };
    static const unsigned mw[]  = { 0u, 0u, 0u,  1u,   63u,    64u };
    lp_hist_t h;
    unsigned k;

    memset(&h, 0, sizeof h);
    for (k = 0u; k < sizeof vals / sizeof vals[0]; k++) {
        const unsigned b = lp_ebin(vals[k]);
        const int got = b == LP_E_NB + 1u ? -1 : (b == LP_E_NB ? -2 : (int)b);

        CHECK(got == want[k], "LT2: lp_ebin(%lld) = %d, want %d", (long long)vals[k], got, want[k]);
        lp_e_add(&h, 0u, vals[k]);
    }
    CHECK(h.eu_n[0] == 1u && h.eu_s[0] == 8193u, "LT2: underflow count/sum %u/%llu, want 1/8193 (|e| added)", h.eu_n[0], (unsigned long long)h.eu_s[0]);
    CHECK(h.eo_n[0] == 2u && h.eo_s[0] == 16384u + 40000u, "LT2: overflow count/sum %u/%llu, want 2/%u (e added)", h.eo_n[0], (unsigned long long)h.eo_s[0], 16384u + 40000u);
    CHECK(h.e[0][0] == 2u && h.e[0][63] == 1u && h.e[0][64] == 2u && h.e[0][65] == 1u && h.e[0][191] == 1u, "LT2: the bins hold 2/1/2/1/1 at 0/63/64/65/191");
    for (k = 0u; k < sizeof mv / sizeof mv[0]; k++) {
        CHECK(lp_mbin(mv[k]) == mw[k], "LT2: lp_mbin(%lld) = %u, want %u", (long long)mv[k], lp_mbin(mv[k]), mw[k]);
    }
    printf("  LT2: %zu e values and %zu marginal values at the bin edges\n", sizeof vals / sizeof vals[0], sizeof mv / sizeof mv[0]);
}

static void lt3(void)
{
    uint64_t stamps = 0u;
    const lp_xs_t *x;

    /* the first line of a run is not paired; consecutive lines are; a gap voids that line's pairing only */
    fresh();
    rec_line(50000u, 20000u, 0u, 10u, 20u, 100u); stamps++;
    CHECK(g_pend.cs.n == 1u && g_pend.xs.pr == 0u, "LT3: the first line: n=%llu pr=%llu", (unsigned long long)g_pend.cs.n, (unsigned long long)g_pend.xs.pr);
    rec_line(50000u, 20000u, 0u, 10u, 20u, 101u); stamps++;
    CHECK(g_pend.cs.n == 2u && g_pend.xs.pr == 1u, "LT3: two consecutive serials: n=%llu pr=%llu", (unsigned long long)g_pend.cs.n, (unsigned long long)g_pend.xs.pr);
    rec_line(50000u, 20000u, 0u, 10u, 20u, 105u); stamps++;
    CHECK(g_pend.cs.n == 3u && g_pend.xs.pr == 1u, "LT3: a serial gap voids that pairing: n=%llu pr=%llu", (unsigned long long)g_pend.cs.n, (unsigned long long)g_pend.xs.pr);
    rec_line(50000u, 20000u, 0u, 10u, 20u, 106u); stamps++;
    CHECK(g_pend.xs.pr == 2u, "LT3: the line after a gap is paired again: pr=%llu", (unsigned long long)g_pend.xs.pr);
    /* a reset-only record: counted in ro, not in n; the next pairing is void and only that one */
    rec_line(50000u, 20000u, 1u, 0u, 0u, 107u); stamps++;
    CHECK(g_pend.xs.ro == 1u && g_pend.cs.n == 4u, "LT3: a reset-only record: ro=%llu n=%llu", (unsigned long long)g_pend.xs.ro, (unsigned long long)g_pend.cs.n);
    rec_line(50000u, 20000u, 0u, 10u, 20u, 108u); stamps++;
    CHECK(g_pend.cs.n == 5u && g_pend.xs.pr == 2u, "LT3: the line after a reset-only record is unpaired: n=%llu pr=%llu", (unsigned long long)g_pend.cs.n, (unsigned long long)g_pend.xs.pr);
    rec_line(50000u, 20000u, 0u, 10u, 20u, 109u); stamps++;
    CHECK(g_pend.xs.pr == 3u, "LT3: and the next is paired: pr=%llu", (unsigned long long)g_pend.xs.pr);
    /* three consecutive lines */
    rec_line(50000u, 20000u, 0u, 10u, 20u, 110u); rec_line(50000u, 20000u, 0u, 10u, 20u, 111u); rec_line(50000u, 20000u, 0u, 10u, 20u, 112u); stamps += 3u;
    x = &g_pend.xs;
    CHECK(g_pend.cs.n == 9u && x->pr == 6u, "LT3: three consecutive lines: n=%llu pr=%llu", (unsigned long long)g_pend.cs.n, (unsigned long long)x->pr);
    CHECK(g_pend.cs.n + x->ro == stamps, "LT3: n + ro = %llu, the stamps taken %llu", (unsigned long long)(g_pend.cs.n + x->ro), (unsigned long long)stamps);
    CHECK(g_pend.cs.n - x->pr == 3u, "LT3: voided pairings %llu, want 3 (the first line, the gap, after the reset-only record)", (unsigned long long)(g_pend.cs.n - x->pr));

    /* C8: a reset-only record as the LAST record of one window; the window opens after dropped fields (pairing state continues across them) */
    fresh();
    rec_line(50000u, 20000u, 0u, 10u, 20u, 200u); rec_line(50000u, 20000u, 0u, 10u, 20u, 201u); rec_line(50000u, 20000u, 0u, 10u, 20u, 202u);
    smp_lprof_field(0u, 0u);                                              /* a dropped field */
    rec_line(50000u, 20000u, 0u, 10u, 20u, 203u); rec_line(50000u, 20000u, 0u, 10u, 20u, 204u); rec_line(50000u, 20000u, 0u, 10u, 20u, 205u);
    rec_line(50000u, 20000u, 1u, 0u, 0u, 206u);                          /* the reset-only record closes the counted field */
    smp_lprof_field(0u, 1u);
    CHECK(g_win.cs[0].n == 3u && g_win.xs.pr == 3u && g_win.xs.ro == 1u, "LT3 (exit edge): n=%llu pr=%llu ro=%llu", (unsigned long long)g_win.cs[0].n,
          (unsigned long long)g_win.xs.pr, (unsigned long long)g_win.xs.ro);
    CHECK(g_win.cs[0].n - g_win.xs.pr + 1u == g_win.xs.ro, "LT3 (exit edge): u = n - pr = %llu, want ro - 1 = %llu", (unsigned long long)(g_win.cs[0].n - g_win.xs.pr),
          (unsigned long long)(g_win.xs.ro - 1u));
    smp_lprof_after_status(65u); out_clear();
    rec_line(50000u, 20000u, 0u, 10u, 20u, 207u); rec_line(50000u, 20000u, 0u, 10u, 20u, 208u);   /* after it: dropped */
    smp_lprof_field(0u, 0u);
    rec_line(50000u, 20000u, 0u, 10u, 20u, 209u); rec_line(50000u, 20000u, 0u, 10u, 20u, 210u); rec_line(50000u, 20000u, 0u, 10u, 20u, 211u);
    smp_lprof_field(0u, 1u);
    CHECK(g_win.cs[0].n == 3u && g_win.xs.pr == 3u && g_win.xs.ro == 0u, "LT3 (quiet window): n=%llu pr=%llu ro=%llu", (unsigned long long)g_win.cs[0].n,
          (unsigned long long)g_win.xs.pr, (unsigned long long)g_win.xs.ro);
    smp_lprof_after_status(70u); out_clear();
    /* C8: a reset-only record as the last record BEFORE the window's entry (it sits in the dropped fields) */
    rec_line(50000u, 20000u, 0u, 10u, 20u, 212u); rec_line(50000u, 20000u, 1u, 0u, 0u, 213u);
    smp_lprof_field(0u, 0u);
    rec_line(50000u, 20000u, 0u, 10u, 20u, 214u); rec_line(50000u, 20000u, 0u, 10u, 20u, 215u); rec_line(50000u, 20000u, 0u, 10u, 20u, 216u);
    smp_lprof_field(0u, 1u);
    CHECK(g_win.cs[0].n == 3u && g_win.xs.pr == 2u && g_win.xs.ro == 0u, "LT3 (entry edge): n=%llu pr=%llu ro=%llu", (unsigned long long)g_win.cs[0].n,
          (unsigned long long)g_win.xs.pr, (unsigned long long)g_win.xs.ro);
    CHECK(g_win.cs[0].n - g_win.xs.pr == g_win.xs.ro + 1u, "LT3 (entry edge): u = %llu, want ro + 1 = %llu", (unsigned long long)(g_win.cs[0].n - g_win.xs.pr),
          (unsigned long long)(g_win.xs.ro + 1u));
    smp_lprof_after_status(75u); out_clear();
    printf("  LT3: first line, serial gap, reset-only record, three consecutive, and the window edges (u = ro - 1 and ro + 1)\n");
}

static void make_pending(unsigned lines, uint64_t serial0)
{
    unsigned k;

    for (k = 0u; k < lines; k++) { rec_line(40000u + 100u * k, 15000u + 50u * k, 0u, 12u + k, 30u + k, serial0 + k); }
}

static void lt4(void)
{
    lp_win_t before;
    lp_pend_t copy;
    lp_pend_t zero;
    uint64_t s = 5000u;

    memset(&zero, 0, sizeof zero);
    fresh();
    /* class A, counted: sums and the OFF histograms are added; the pending set is emptied */
    make_pending(6u, s); s += 6u;
    copy = g_pend;
    smp_lprof_field(0u, 1u);
    CHECK(memcmp(&g_win.cs[0], &copy.cs, sizeof copy.cs) == 0, "LT4: class A's sums are the pending set's");
    CHECK(memcmp(&g_win.h, &copy.h, sizeof copy.h) == 0, "LT4: class A adds its histograms");
    CHECK(g_win.xs.pr == copy.xs.pr && g_win.xs.sn == copy.xs.sn && g_win.xs.mxn == copy.xs.mxn, "LT4: class A adds the pooled sums");
    CHECK(memcmp(&g_pend, &zero, sizeof zero) == 0, "LT4: the pending set is empty after a merge");
    /* class 1 (an ON class), counted: the sums are added, the histograms are not */
    before = g_win;
    make_pending(5u, s); s += 5u;
    copy = g_pend;
    smp_lprof_field(2u, 1u);
    CHECK(memcmp(&g_win.cs[2], &copy.cs, sizeof copy.cs) == 0, "LT4: an ON class adds its sums");
    CHECK(memcmp(&g_win.h, &before.h, sizeof before.h) == 0, "LT4: an ON class adds NO histogram");
    CHECK(g_win.xs.sn == before.xs.sn + copy.xs.sn && g_win.xs.pr == before.xs.pr + copy.xs.pr, "LT4: the pooled sums grow for an ON class");
    CHECK(memcmp(&g_pend, &zero, sizeof zero) == 0, "LT4: the pending set is empty after an ON-class merge");
    /* an uncounted field: nothing is added */
    before = g_win;
    make_pending(4u, s); s += 4u;
    smp_lprof_field(1u, 0u);
    CHECK(memcmp(&g_win, &before, sizeof before) == 0, "LT4: an uncounted field adds nothing");
    CHECK(memcmp(&g_pend, &zero, sizeof zero) == 0, "LT4: the pending set is empty after an uncounted field");
    /* an out-of-range class: nothing is added */
    make_pending(4u, s); s += 4u;
    smp_lprof_field(LP_NCLS, 1u);
    CHECK(memcmp(&g_win, &before, sizeof before) == 0, "LT4: a class >= LP_NCLS adds nothing");
    CHECK(memcmp(&g_pend, &zero, sizeof zero) == 0, "LT4: the pending set is empty after an out-of-range class");
    printf("  LT4: class A counted, an ON class counted, uncounted, out of range\n");
}

static void lt5(void)
{
    unsigned b0;

    fresh();                                                              /* a balanced run leaves bad = 0 */
    am_lprof_span_begin(LP_SPAN_PAULA); g_now += 100u; am_lprof_span_end(LP_SPAN_PAULA);
    rec_line(1000u, 1000u, 0u, 1u, 1u, 1u);
    CHECK(g_lp.bad == 0u, "LT5: a balanced run: bad=%u", g_lp.bad);
    fresh();                                                              /* a span of kind 3 */
    am_lprof_span_begin(3u);
    CHECK(g_lp.bad == 1u && g_lp.open_s[0] == 0u && g_lp.open_s[1] == 0u && g_lp.open_s[2] == 0u, "LT5: begin(3): bad=%u, nothing opened", g_lp.bad);
    fresh();                                                              /* an end without its begin */
    am_lprof_span_end(LP_SPAN_DRAIN);
    CHECK(g_lp.bad == 1u && g_lp.sp_n[LP_SPAN_DRAIN] == 0u && g_lp.sp_acc[LP_SPAN_DRAIN] == 0u, "LT5: end without begin: bad=%u, sp_n=%llu, nothing accumulated", g_lp.bad,
          (unsigned long long)g_lp.sp_n[LP_SPAN_DRAIN]);
    fresh();                                                              /* two begins of one kind */
    am_lprof_span_begin(LP_SPAN_PRES); b0 = g_lp.bad;
    am_lprof_span_begin(LP_SPAN_PRES);
    CHECK(b0 == 0u && g_lp.bad == 1u, "LT5: two begins of one kind: bad %u -> %u", b0, g_lp.bad);
    am_lprof_span_end(LP_SPAN_PRES);
    CHECK(g_lp.bad == 1u && g_lp.sp_n[LP_SPAN_PRES] == 1u, "LT5: ... and the one end closes one span: bad=%u sp_n=%llu", g_lp.bad, (unsigned long long)g_lp.sp_n[LP_SPAN_PRES]);
    fresh();                                                              /* a den_end while a span is open */
    am_lprof_span_begin(LP_SPAN_PAULA);
    rec_line(1000u, 1000u, 0u, 1u, 1u, 1u);
    CHECK(g_lp.bad == 1u, "LT5: a den_end while a span is open: bad=%u", g_lp.bad);
    fresh();                                                              /* a den_end without its den_begin */
    am_lprof_den_end(0u, 1u, 1u, 7u);
    CHECK(g_lp.bad == 1u, "LT5: a den_end without its den_begin: bad=%u", g_lp.bad);
    fresh();                                                              /* two den_begins */
    am_lprof_den_begin(); am_lprof_den_begin();
    CHECK(g_lp.bad == 1u, "LT5: two den_begins: bad=%u", g_lp.bad);
    printf("  LT5: kind 3, end without begin, two begins, den_end with a span open, unbalanced replay stamps: bad rises by exactly 1 each\n");
}

static FILE *cap(const char *dir, const char *name)
{
    char p[512];
    FILE *f;

    snprintf(p, sizeof p, "%s/%s", dir, name);
    f = fopen(p, "w");
    if (f == NULL) { fprintf(stderr, "cannot write %s\n", p); exit(2); }
    return f;
}

static void lt6(const char *dir)
{
    FILE *f = cap(dir, "lt6.txt");
    FILE *r = cap(dir, "lp_run.txt");
    char *p;

    fresh();
    out_clear();
    g_now = 1000u; g_cost = 10u;
    smp_lprof_calibrate(1);
    CHECK(g_lp.on == 1 && g_lp.d_in == 10 && g_lp.s_in == 10 && g_lp.d_out == 10 && g_lp.s_out == 10, "LT6: calibrated: on=%d d_in=%lld d_out=%lld s_in=%lld s_out=%lld", g_lp.on,
          (long long)g_lp.d_in, (long long)g_lp.d_out, (long long)g_lp.s_in, (long long)g_lp.s_out);
    fputs(g_out, r);
    for (p = g_out; *p != '\0';) {
        char *nl = strchr(p, '\n');
        if (nl != NULL) { *nl = '\0'; }
        fprintf(f, "LT6 cal: %s\n", p);
        p = nl != NULL ? nl + 1 : p + strlen(p);
    }
    fclose(r);
    /* the void path: a fresh state */
    memset(&g_lp, 0, sizeof g_lp);
    lp_zero_pend(); lp_zero_win();
    out_clear();
    smp_lprof_calibrate(0);
    CHECK(g_lp.on == 0, "LT6: calibrate(0) leaves the stamps off");
    fprintf(f, "LT6 void: %s", g_out);
    am_lprof_den_begin(); g_now += 100u; am_lprof_den_end(0u, 1u, 1u, 1u); am_lprof_span_begin(LP_SPAN_PAULA); am_lprof_span_end(LP_SPAN_PAULA);
    CHECK(g_pend.cs.n == 0u && g_lp.bad == 0u && g_lp.sp_n[LP_SPAN_PAULA] == 0u && g_lp.tb == 0u, "LT6: with the profile off every stamp is a no-op");
    out_clear();
    smp_lprof_status_field();
    fprintf(f, "LT6 void status: \"%s\"\n", g_out);
    CHECK(strcmp(g_out, " lp=void") == 0, "LT6: the void status field is ' lp=void'");
    out_clear();
    smp_lprof_after_status(5u);
    CHECK(g_on == 0u, "LT6: the void profile prints no window line");
    fclose(f);
    printf("  LT6: the calibration lines and the void path\n");
}

static void lt7(const char *dir)
{
    FILE *f = cap(dir, "lt7.txt");
    FILE *s = cap(dir, "lp_status.txt");
    FILE *w = cap(dir, "lp_window.txt");
    int c;
    size_t longest = 0u;

    for (c = 0; c < LT7_CASES; c++) {
        char *p;

        fresh();
        lt7_load(c);
        out_clear();
        smp_lprof_status_field();
        fprintf(f, "LT7 %s status: %s\n", k_lt7_names[c], g_out);
        if (c == 0) { fputs(g_out, s); }
        out_clear();
        smp_lprof_after_status(65u);
        if (c == 0) { fputs(g_out, w); }
        for (p = g_out; *p != '\0';) {
            char *nl = strchr(p, '\n');
            size_t l;

            if (nl != NULL) { *nl = '\0'; }
            l = strlen(p);
            if (l > longest) { longest = l; }
            fprintf(f, "LT7 %s line: %s\n", k_lt7_names[c], p);
            p = nl != NULL ? nl + 1 : p + l;
        }
        CHECK(memcmp(&g_win, &(lp_win_t){ 0 }, sizeof g_win) == 0, "LT7: the window is reset after its lines (case %s)", k_lt7_names[c]);
    }
    CHECK(longest <= 2100u, "LT7: the longest [LP] line is %zu characters, want <= 2100", longest);
    fclose(f); fclose(s); fclose(w);
    printf("  LT7: three windows printed (the longest [LP] line is %zu characters)\n", longest);
}

static int g_sink_lines, g_sink_frames;
static void *g_sink_ctx_seen;
static const am_display_line_t *g_sink_line_seen;
static void sink_on_line(void *ctx, const am_display_line_t *line) { g_sink_lines++; g_sink_ctx_seen = ctx; g_sink_line_seen = line; g_now += 77u; }
static void sink_on_frame(void *ctx) { g_sink_frames++; g_sink_ctx_seen = ctx; g_now += 33u; }

static void lt8(void)
{
    static int token;
    am_display_sink_t orig = { sink_on_line, sink_on_frame, &token };
    am_display_sink_t no_frame = { sink_on_line, NULL, &token };
    const am_display_sink_t *w;
    const am_display_line_t *fake = (const am_display_line_t *)(uintptr_t)0x1234u;

    fresh();
    w = smp_lprof_wrap_display(&orig);
    CHECK(w != NULL && w != &orig && w->on_line != NULL && w->on_frame != NULL, "LT8: a wrapped sink with both callbacks");
    w->on_line(w->ctx, fake);
    CHECK(g_sink_lines == 1 && g_sink_ctx_seen == &token && g_sink_line_seen == fake, "LT8: on_line received the ORIGINAL ctx and the same line pointer");
    CHECK(g_lp.sp_n[LP_SPAN_PRES] == 1u && g_lp.sp_acc[LP_SPAN_PRES] == 77u + 10u, "LT8: one presentation span of the callback's 77 cycles plus one read: n=%llu acc=%llu",
          (unsigned long long)g_lp.sp_n[LP_SPAN_PRES], (unsigned long long)g_lp.sp_acc[LP_SPAN_PRES]);
    w->on_frame(w->ctx);
    CHECK(g_sink_frames == 1 && g_sink_ctx_seen == &token && g_lp.sp_n[LP_SPAN_PRES] == 2u, "LT8: on_frame is wrapped the same way");
    w = smp_lprof_wrap_display(&no_frame);
    CHECK(w != NULL && w->on_line != NULL && w->on_frame == NULL, "LT8: an on_frame that is NULL stays NULL");
    CHECK(smp_lprof_wrap_display(NULL) == NULL, "LT8: NULL in, NULL out");
    memset(&g_lp, 0, sizeof g_lp);                                        /* the profile off */
    CHECK(smp_lprof_wrap_display(&orig) == &orig, "LT8: with the profile off the argument is returned unchanged");
    printf("  LT8: the wrapper keeps ctx and line, times one span each, keeps a NULL on_frame, passes NULL and the profile-off case\n");
}

static void lt10(void)
{
    enum { FIELDS = 4, LINES = 7 };
    static const uint64_t off[FIELDS + 1] = { 311u, 250u, 777u, 40u, 512u };      /* field boundary read minus the field's last replay end */
    uint64_t bound_sum = 0u, s_prev;
    uint64_t serial = 9000u, te_last = 0u, te_last_prev = 0u;
    unsigned f, l;

    fresh();
    for (l = 0u; l < LINES; l++) { rec_line(30000u + 977u * l, 12000u + 311u * l, 0u, 5u, 5u, serial++); }     /* a dropped field first */
    te_last_prev = g_lp.te_prev;
    s_prev = te_last_prev + off[0];
    smp_lprof_field(0u, 0u);
    for (f = 1u; f <= FIELDS; f++) {
        uint64_t s;

        for (l = 0u; l < LINES; l++) { rec_line(30000u + 1311u * l + 17u * f, 12000u + 411u * l + 29u * f, 0u, 5u, 5u, serial++); }
        te_last = g_lp.te_prev;
        s = te_last + off[f];                                            /* the boundary read, `off` cycles after the field's last replay */
        bound_sum += s - s_prev;
        s_prev = s;
        smp_lprof_field(0u, 1u);
    }
    {
        const uint64_t profile = g_win.cs[0].i + g_win.cs[0].d;
        const int64_t diff = (int64_t)profile - (int64_t)bound_sum;

        CHECK(g_win.cs[0].n == (uint64_t)(FIELDS * LINES), "LT10: n=%llu", (unsigned long long)g_win.cs[0].n);
        CHECK(diff == (int64_t)off[0] - (int64_t)off[FIELDS], "LT10: sum I + sum D' - sum(boundary reads) = %lld, want delta_0 - delta_L = %lld", (long long)diff,
              (long long)off[0] - (long long)off[FIELDS]);
        printf("  LT10: 4 fields of 7 lines: sum I + sum D' = %llu, the boundary reads %llu, difference %lld = the first and last offsets' difference\n",
               (unsigned long long)profile, (unsigned long long)bound_sum, (long long)diff);
    }
    smp_lprof_after_status(1u); out_clear();
}

int main(int argc, char **argv)
{
    const char *dir = argc > 1 ? argv[1] : ".";

    printf("=== R0537 host tests LT1-LT8, LT10 (smp_lprof.c through its seam; scripted clock) ===\n");
    lt1(); lt2(); lt3(); lt4(); lt5(); lt6(dir); lt7(dir); lt8(); lt10();
    printf("%d checks, %d failed\n", g_checks, g_fail);
    return g_fail ? 1 : 0;
}
