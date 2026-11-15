/* Research instrument (scratch only): per colour clock, classify "idle" under a strict diff definition and record run-length histograms.
 * Variants k = 0..5: audio assumption a (0 = V0 strict: any change of the chipset state, a period-counter step included;
 *                                        1 = V1: a +-1 step of an audio output-state period counter, a CIA timer counter, a serial bit counter is closed-form)
 *                    x level   (A: runs cut at every 68000 bus cycle and every settle/elapse segment, tap clocks are events;
 *                               B: cut only at a 68000 access to the register space 0xBF0000-0xDFFFFF, tap clocks are events;
 *                               Bt: as B, tap clocks (cck%64==0) are closed-form).
 * k = 3*a + level. The line's last clock (hpos 0 after the tick), a drive boundary and any Denise-record append are events in all variants. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "idle_instr.h"
#define NB 40
#define NV 12
typedef struct { uint64_t total, idle[NV], cnt[NV][NB], sum[NV][NB], orig_idle[3][2], orig_tot[3]; uint64_t hp[NV][227]; uint64_t grp[12], evclk, drvc, recc, lendc, tapc; } win_t;
#define MAXW 2000
static win_t W[MAXW]; static unsigned cur_w; static uint64_t run[NV], last_seg, last_reg; static int started;
static int bin(uint64_t l) { if (l <= 32) return (int)l; if (l <= 48) return 33; if (l <= 64) return 34; if (l <= 96) return 35; if (l <= 128) return 36; if (l <= 192) return 37; if (l <= 227) return 38; return 39; }
void idle_set_window(unsigned w) { if (w >= MAXW) w = MAXW - 1; cur_w = w; }
static void flush(int k, win_t *w) { if (run[k]) { int b = bin(run[k]); w->cnt[k][b]++; w->sum[k][b] += run[k]; run[k] = 0; } }
void idle_note(int origin, unsigned hpos, const int *ev, int evother, int lend, int tap, unsigned long long seg, unsigned long long reg, unsigned vpos)
{
    win_t *w = &W[cur_w]; int k; int idle[NV]; (void)vpos;
    if (!started) { last_seg = seg; last_reg = reg; started = 1; }
    if (seg != last_seg) { for (k = 0; k < NV; k += 3) flush(k, w); last_seg = seg; }
    if (reg != last_reg) { for (k = 0; k < NV; k++) flush(k, w); last_reg = reg; }
    w->total++; w->orig_tot[origin]++;
    { unsigned g, gm = (unsigned)evother >> 8; evother &= 0xFF; if (ev[3] || evother || lend) w->evclk++; for (g = 0; g < 11; g++) if (gm & (1u << g)) w->grp[g]++;
      if (evother & 1) w->drvc++; if (lend) w->lendc++; if (tap) w->tapc++; }
    for (k = 0; k < NV; k++) {
        int a = k / 3, lv = k % 3; int e = ev[a] | (evother & 0xFF) | lend;
        if (lv < 2 && tap) e = 1;
        idle[k] = !e;
        if (idle[k]) { run[k]++; w->idle[k]++; w->hp[k][hpos % 227]++; if (k == 10) w->orig_idle[origin][0]++; if (k == 9) w->orig_idle[origin][1]++; }
        else flush(k, w);
    }
}
void idle_dump(FILE *f, unsigned nwin)
{
    unsigned i; int k, b;
    for (i = 0; i < nwin && i < MAXW; i++) {
        win_t *w = &W[i]; if (!w->total) continue;
        fprintf(f, "W %u total %llu orig_tot %llu %llu %llu\n", i, (unsigned long long)w->total, (unsigned long long)w->orig_tot[0], (unsigned long long)w->orig_tot[1], (unsigned long long)w->orig_tot[2]);
        fprintf(f, "O %u idleV3B origin0 %llu origin1 %llu origin2 %llu idleV1A origin0 %llu origin1 %llu origin2 %llu\n", i,
            (unsigned long long)w->orig_idle[0][0], (unsigned long long)w->orig_idle[1][0], (unsigned long long)w->orig_idle[2][0],
            (unsigned long long)w->orig_idle[0][1], (unsigned long long)w->orig_idle[1][1], (unsigned long long)w->orig_idle[2][1]);
        for (k = 0; k < NV; k++) {
            fprintf(f, "V %u %d idle %llu cnt", i, k, (unsigned long long)w->idle[k]);
            for (b = 1; b < NB; b++) fprintf(f, " %llu", (unsigned long long)w->cnt[k][b]);
            fprintf(f, " sum");
            for (b = 1; b < NB; b++) fprintf(f, " %llu", (unsigned long long)w->sum[k][b]);
            fprintf(f, "\n");
        }
        fprintf(f, "G %u evclk %llu drive_or_rec %llu lend %llu tap %llu grp", i, (unsigned long long)w->evclk, (unsigned long long)w->drvc, (unsigned long long)w->lendc, (unsigned long long)w->tapc);
        for (b = 0; b < 11; b++) fprintf(f, " %llu", (unsigned long long)w->grp[b]);
        fprintf(f, "\n");
        for (k = 1; k < NV; k += 3) { fprintf(f, "H %u %d", i, k); for (b = 0; b < 227; b++) fprintf(f, " %llu", (unsigned long long)w->hp[k][b]); fprintf(f, "\n"); }
    }
}
#ifdef IDLE_BASE
unsigned long long g_seg_id, g_reg_id; int g_origin, idle_active;
#endif
