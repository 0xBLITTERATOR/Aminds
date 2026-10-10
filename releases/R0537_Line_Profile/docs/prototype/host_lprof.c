/* R0537 Gate 1 prototype (non-normative): smp_lprof.c on the host through its seam, with a fake clock whose every read costs READ cycles.
 * A scripted machine: line N has bus work B_N, a replay D_N, Paula spans, a presentation span and drain spans.
 * REVISION 2 (Gate 2 attempt 1, C3): the span cadence is the MEASURED one (det_proto.c on the host, Kickstart 1.3, 150 fields: 46.0 machine steps a
 * line; the profile counted np = 211,365 Paula spans over 46,800 lines = 4.52 a line, because Paula is synchronised after every step that holds a
 * 64-CCK TAP): 4 or 5 Paula spans a line (mean 4.5), one presentation span, and the drain (guest.c DRAIN_EVERY = 32 steps) floor-spaced at
 * 46/32 = 1.4375 a line (1 or 2). Revision 1 scripted two Paula spans and one drain span every 32nd LINE; both were wrong by the factors 2.3 and 46.
 * Checks that the board-side arithmetic recovers the TRUE e = Y(N-1) - B(N) exactly, and prints the console shape.
 * Two builds: default = the exactness run (wide random B, D); -DSHAPE=1 = the shape example of SPEC 3.2 (B 78,000-87,000, D 22,000-36,000, one line in forty
 * D 74,000-88,000). Both print the per-line span counts the window accumulated (np/n, nr/n, nh/n). */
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
    uint64_t serial = 1000, prevD = 0, prevP = 0, prevR = 0, prevH = 0; unsigned prevnp = 0, prevnh = 0; uint64_t prevpd[5] = {0}, prevhd[2] = {0};
    int64_t sum_true[4] = {0,0,0,0}, sum_got = 0;
    static int64_t te[4][4000]; static uint32_t exp_e[4][LP_E_NB], exp_u[4], exp_o[4]; static uint64_t exp_us[4], exp_os[4];
    long nbad = 0, npair = 0;
    unsigned line;
    smp_lprof_calibrate(1);
    printf("%s", g_out); g_on = 0; g_out[0] = 0;
    /* the fake clock: a read costs READ cycles AFTER the value is taken, so a bracket holds READ extra cycles; calibration finds d_in = 10 */
    for (line = 0; line < 3130; line++) {
#ifdef SHAPE
        uint64_t B = 78000 + rnd() % 9000, D = (line % 40 == 39) ? 74000 + rnd() % 14000 : 22000 + rnd() % 14000;
#else
        uint64_t B = 20000 + rnd() % 80000, D = 5000 + rnd() % 60000;
#endif
        uint64_t R = 2000 + rnd() % 6000, H = 0, P = 0;
        unsigned npl = (line % 2) ? 5u : 4u, nhl = (unsigned)(((unsigned long)line * 46u) / 32u - ((unsigned long)(line ? line - 1u : 0u) * 46u) / 32u), q;
        uint64_t pd[5], hd[2];
        for (q = 0; q < npl; q++) { pd[q] = 80 + rnd() % 200; P += pd[q]; }
        for (q = 0; q < nhl && q < 2u; q++) { hd[q] = 2000 + rnd() % 3000; H += hd[q]; }
        uint64_t n = 40 + rnd() % 200, nw = 100 + rnd() % 900;
        /* the interval before this replay: bus work B, then (from the previous line) its P, R, H spans were already done after the previous replay.
         * Here we script the interval as: P(prev) spans, R(prev) span, H(prev) span, then B. */
        if (line > 0) {
            uint64_t t;
            /* Paula's 4 or 5 spans for the previous record, a presentation span, 1 or 2 drain spans (the measured cadence, header) */
            unsigned z;
            for (z = 0; z < prevnp; z++) { am_lprof_span_begin(LP_SPAN_PAULA); g_now += prevpd[z]; am_lprof_span_end(LP_SPAN_PAULA); }
            am_lprof_span_begin(LP_SPAN_PRES); g_now += prevR; am_lprof_span_end(LP_SPAN_PRES);
            for (z = 0; z < prevnh && z < 2u; z++) { am_lprof_span_begin(LP_SPAN_DRAIN); g_now += prevhd[z]; am_lprof_span_end(LP_SPAN_DRAIN); }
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
        prevD = D; prevP = P; prevR = R; prevH = H; prevnp = npl; prevnh = nhl; { unsigned z; for (z = 0; z < 5u; z++) prevpd[z] = (z < npl) ? pd[z] : 0; for (z = 0; z < 2u; z++) prevhd[z] = (z < nhl) ? hd[z] : 0; }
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
    for (unsigned g = 0; g < 4; g++) {
        uint64_t n = (uint64_t)g_win.h.eu_n[g] + g_win.h.eo_n[g];
        for (unsigned i = 0; i < LP_E_NB; i++) n += g_win.h.e[g][i];
        printf("g%u: count %llu (pairs expected %ld)\n", g + 1, (unsigned long long)n, npair);
    }
    printf("cadence in the window: np/n = %.3f  nr/n = %.3f  nh/n = %.3f   (n = %llu)\n", (double)g_win.cs[0].np / (double)g_win.cs[0].n, (double)g_win.cs[0].nr / (double)g_win.cs[0].n, (double)g_win.cs[0].nh / (double)g_win.cs[0].n, (unsigned long long)g_win.cs[0].n);
    smp_lprof_status_field(); uart0_puts("\n");
    smp_lprof_after_status(65);
    printf("%s", g_out);
    (void)sum_got; (void)nbad;
    return 0;
}
