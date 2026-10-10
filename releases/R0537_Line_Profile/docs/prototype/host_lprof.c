/* R0537 Gate 1 prototype (non-normative): smp_lprof.c on the host through its seam, with a fake clock whose every read costs READ cycles.
 * A scripted machine: line N has bus work B_N, a replay D_N, Paula spans, a presentation span, a drain span every 32nd line.
 * Checks that the board-side arithmetic recovers the TRUE e = Y(N-1) - B(N) exactly, and prints the console shape. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define LP_HOST_SEAM 1
static uint64_t g_now;
#define READ 10u
static inline uint64_t lp_cyc(void) { uint64_t v = g_now; g_now += READ; return v; }
static char g_out[1 << 20]; static size_t g_on;
void uart0_puts(const char *s) { size_t l = strlen(s); memcpy(g_out + g_on, s, l); g_on += l; g_out[g_on] = 0; }
void uart0_tx_flush(void) {}
uint64_t am_pmu_rpi4_cycles_sync(void) { return 0; }
#include "smp_lprof.c"   /* build: gcc -std=gnu17 -O1 -DAM_LINE_PROFILE=1 -DAMINDS_LINE_PROFILE=1 -Iinclude -Isrc/hal/rpi4 host_lprof.c, in a tree with gate1_scratch.patch applied */

static uint64_t rng = 88172645463325252ull;
static uint64_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; }

int main(void)
{
    uint64_t serial = 1000, prevD = 0, prevP = 0, prevR = 0, prevH = 0;
    int64_t sum_true[4] = {0,0,0,0}, sum_got = 0;
    static int64_t te[4][4000]; static uint32_t exp_e[4][LP_E_NB], exp_u[4], exp_o[4]; static uint64_t exp_us[4], exp_os[4];
    long nbad = 0, npair = 0;
    unsigned line;
    smp_lprof_calibrate(1);
    printf("%s", g_out); g_on = 0; g_out[0] = 0;
    /* the fake clock: a read costs READ cycles AFTER the value is taken, so a bracket holds READ extra cycles; calibration finds d_in = 10 */
    for (line = 0; line < 3130; line++) {
        uint64_t B = 20000 + rnd() % 80000, D = 5000 + rnd() % 60000, P1 = 300 + rnd() % 400, P2 = 100 + rnd() % 200, R = 2000 + rnd() % 6000, H = (line % 32 == 31) ? 4000 + rnd() % 3000 : 0;
        uint64_t n = 40 + rnd() % 200, nw = 100 + rnd() % 900;
        /* the interval before this replay: bus work B, then (from the previous line) its P, R, H spans were already done after the previous replay.
         * Here we script the interval as: P(prev) spans, R(prev) span, H(prev) span, then B. */
        if (line > 0) {
            uint64_t t;
            /* Paula's two spans for the previous record, a presentation span, a drain span */
            am_lprof_span_begin(LP_SPAN_PAULA); g_now += prevP / 2; am_lprof_span_end(LP_SPAN_PAULA);
            am_lprof_span_begin(LP_SPAN_PAULA); g_now += prevP - prevP / 2; am_lprof_span_end(LP_SPAN_PAULA);
            am_lprof_span_begin(LP_SPAN_PRES); g_now += prevR; am_lprof_span_end(LP_SPAN_PRES);
            if (prevH) { am_lprof_span_begin(LP_SPAN_DRAIN); g_now += prevH; am_lprof_span_end(LP_SPAN_DRAIN); }
            t = g_now; (void)t;
        }
        g_now += B;
        am_lprof_den_begin();
        g_now += D;
        am_lprof_den_end(0, (unsigned)n, (unsigned)nw, serial++);
        if (line > 0) {                                    /* the true e's, from the script */
            int64_t e1 = (int64_t)prevD - (int64_t)B;
            (void)e1; sum_true[0] += e1; sum_true[1] += e1 + (int64_t)prevP; sum_true[2] += e1 + (int64_t)prevP + (int64_t)prevR; sum_true[3] += e1 + (int64_t)prevP + (int64_t)prevR + (int64_t)prevH;
            for (int g=0; g<4; g++) { int64_t v = (g==0)? e1 : (g==1)? e1+(int64_t)prevP : (g==2)? e1+(int64_t)prevP+(int64_t)prevR : e1+(int64_t)prevP+(int64_t)prevR+(int64_t)prevH; te[g][npair]=v; }
            npair++;
        }
        prevD = D; prevP = P1 + P2; prevR = R; prevH = H;
        if (line % 313 == 312) { smp_lprof_field(0, 1); }
    }
    /* totals from the window (6 fields counted of 3130 lines = 10 fields) */
    for (int g = 0; g < 4; g++) for (long i = 0; i < npair; i++) { int64_t v = te[g][i];
        if (v < -(int64_t)LP_E_LO) { exp_u[g]++; exp_us[g] += (uint64_t)(-v); }
        else if (v >= (int64_t)(LP_E_NB << LP_E_SH) - (int64_t)LP_E_LO) { exp_o[g]++; exp_os[g] += (uint64_t)v; }
        else exp_e[g][(v + LP_E_LO) >> LP_E_SH]++; }
    { int bad = 0; for (int g = 0; g < 4; g++) { for (unsigned i = 0; i < LP_E_NB; i++) if (exp_e[g][i] != g_win.h.e[g][i]) bad++;
        if (exp_u[g] != g_win.h.eu_n[g] || exp_us[g] != g_win.h.eu_s[g] || exp_o[g] != g_win.h.eo_n[g] || exp_os[g] != g_win.h.eo_s[g]) bad++; }
      printf("EXACTNESS: %d mismatching bins/bins-sums over 4 groupings x %ld pairs\n", bad, npair); }
    smp_lprof_status_field(); uart0_puts("\n");
    smp_lprof_after_status(65);
    printf("%s", g_out);
    for (unsigned g = 0; g < 4; g++) {
        uint64_t n = (uint64_t)g_win.h.eu_n[g] + g_win.h.eo_n[g];
        for (unsigned i = 0; i < LP_E_NB; i++) n += g_win.h.e[g][i];
        printf("g%u: count %llu (pairs expected %ld)\n", g + 1, (unsigned long long)n, npair);
    }
    (void)sum_got; (void)nbad;
    return 0;
}
