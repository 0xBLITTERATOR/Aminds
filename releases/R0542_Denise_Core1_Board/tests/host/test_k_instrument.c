/*
 * test_k_instrument.c - R0542 Part B (ADR-0081 D10.9, D7.3, D9.2, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a;
 * A-Q3 c."; specs/denise_core1_board.md 6.3-6.5): THE HOST UNIT TEST OF THE K INSTRUMENT, core 0's half. It compiles the board's own
 * src/hal/rpi4/board_cores.c (as the K image: AM_CORES, AM_CORES_SWITCH) with BOARD_CORES_HOST_SEAM, which takes the four hardware reads
 * from this file (PMCCNTR, CNTPCT, core 0's six events, core 1's wake word), defines the K cell and the ee cell here (the K wrapper, core 1's
 * unit, defines them on the board), captures uart0_puts, and drives board_cores_k_field_end and board_cores_k_status with synthetic reads -
 * the functions take plain integers, no am_machine_t. Every printed [CK]/[CH] line's check word is recomputed.
 *
 * What it proves (D10.9's list and the rest of the printed contract):
 *   T1  the first interval is not counted; the print's own interval and the 31 after it are not counted; the 32nd after is;
 *   T2  every accumulator adds counted intervals only: n, lines, cyc, ticks, the six events, fq/ww/mw (count and ticks), the lag, wk, ee;
 *   T3  the class that ends is the one charged: the table SSPSSPSSPSSPPPPP indexed by watch.fields at the read gives the interval that
 *       begins its class, P intervals cost 1,000 cycles a line and S intervals 2,000, and each class's T comes out exact;
 *   T4  pub < replayed_serial gives lag 0 (and the cores: block's pend 0), never the unsigned wrap;
 *   T5  the [CK] 1 line: a good snapshot's differences and k1/pm; a torn read (seq odd for all 8 attempts) prints snap=torn with no number
 *       it did not read, and the next good read prints snap=span over two windows; the overflow bin's window bound is the since-boot worst;
 *   T6  the [CH] line: printed once, after t=200's [CK] lines, pooling the P histograms of the windows labelled 185, 190, 195 and 200 only;
 *   T7  the median and p95 are the lower edges of the bins holding ranks ceil(n/2) and ceil(0.95 n); tmax is the exact worst interval T.
 * Its six mutants (mutate_k_instrument.sh, SPEC 6.4): the print interval counted; lines summed over all intervals; the first interval
 * counted; the class attributed after the switch; the taint tested after the decrement; lag as an unguarded unsigned subtraction.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include "aminds/am_cores.h"
#include "board_cores.h"
#include "smp_rpi4.h"
#include "smp_den_k.h"

/* ---- what the board provides elsewhere ---- */
smp_rec_t g_smp_rec[SMP_NSEC];
uint8_t   g_smp_stack[SMP_NSEC][SMP_STACK_SIZE];
k_cell_t  g_k_cell;
k_ee_t    g_k_ee;
const char *am_cores_wait_name(unsigned name) { (void)name; return "wrap"; }

static char   g_out[1 << 20];
static size_t g_outn;
void uart0_puts(const char *s)
{
    size_t n = strlen(s);
    if (g_outn + n < sizeof g_out) { memcpy(g_out + g_outn, s, n); g_outn += n; g_out[g_outn] = '\0'; }
}

/* ---- the seams ---- */
static uint64_t g_cyc, g_cnt, g_ev[6], g_wakes;
static int g_ev_ok = 1;
uint64_t board_cores_seam_cntpct(void) { return g_cnt; }
uint64_t board_cores_seam_cycles(void) { return g_cyc; }
int board_cores_seam_events(uint64_t ev[6]) { int i; for (i = 0; i < 6; i++) ev[i] = g_ev[i]; return g_ev_ok; }
uint64_t board_cores_seam_wakes(void) { return g_wakes; }

static int g_fail, g_pass;
#define CHECK(c, ...) do { if (c) { g_pass++; printf("  [PASS] "); } else { g_fail++; printf("  [FAIL] "); } printf(__VA_ARGS__); printf("\n"); } while (0)

static uint64_t fnv(const char *s, size_t n)
{
    uint64_t h = 0xcbf29ce484222325ull;
    size_t i;
    for (i = 0; i < n; i++) { h ^= (unsigned char)s[i]; h *= 0x100000001b3ull; }
    return h;
}

/* the machine's side, as the stage copies it */
static board_cores_obs_t g_o;
static uint64_t g_serial, g_fields;
static const char k_table[] = "SSPSSPSSPSSPPPPP";

/* one interval of `lines` lines at T cycles a line, then the field-end read with watch.fields = k */
static void interval(uint64_t lines, uint64_t T, uint64_t k)
{
    int i;
    g_cyc += lines * T;
    g_cnt += lines * T / 28u;
    for (i = 0; i < 6; i++) g_ev[i] += (uint64_t)(i + 1) * lines;
    g_o.fqw += 1; g_o.fqt += 10; g_o.ww += 2; g_o.wwt += 20; g_o.mw += 3; g_o.mwt += 30;
    g_wakes += 5;
    atomic_store(&g_k_ee.ee, atomic_load(&g_k_ee.ee) + 7u);
    g_serial += lines;
    g_fields = k;
    /* [R0555 / ADR-0085 D8.1 (RATIFIED by Francesco 2026-11-09, "R0555: Q1 a, ..."): the stage brackets am_machine_cores_set_class with the
     * switch pair before the field-end read; 3 ticks a switch here. Amended where it lives: T2 counts them into sw= and into ticks.] */
    board_cores_k_switch_begin(1, 0); g_cnt += 3u; board_cores_k_switch_end();   /* [R0558, ADR-0085 A2.1: the bracket arms on a class change; a P -> S call here, as before] */
    board_cores_k_field_end(&g_o, k, g_serial);
}

/* the printed lines since the last call, checked; returns the number of lines, each copied into L[] */
static char L[16][8192];
static int take(void)
{
    int n = 0;
    char *p = g_out, *e;
    while ((e = strchr(p, '\n')) != NULL && n < 16) {
        size_t len = (size_t)(e - p);
        char *sp;
        if (len >= sizeof L[0]) len = sizeof L[0] - 1u;
        memcpy(L[n], p, len); L[n][len] = '\0';
        sp = strrchr(L[n], ' ');
        if (strncmp(L[n], "[CK] ", 5) == 0 || strncmp(L[n], "[CH] ", 5) == 0) {
            char want[17];
            snprintf(want, sizeof want, "%016llx", (unsigned long long)fnv(L[n], (size_t)(sp - L[n])));
            if (sp == NULL || strcmp(sp + 1, want) != 0) { printf("  [FAIL] the check word of '%.60s...'\n", L[n]); g_fail++; }
        }
        n++;
        p = e + 1;
    }
    g_outn = 0; g_out[0] = '\0';
    return n;
}

static uint64_t fld(const char *line, const char *name)   /* name= the first decimal after " name=" */
{
    char key[32]; const char *q;
    snprintf(key, sizeof key, " %s=", name);
    q = strstr(line, key);
    return q ? strtoull(q + strlen(key), NULL, 10) : (uint64_t)-1;
}
static uint64_t fld2(const char *line, const char *name)  /* the number after the '/' of name=a/b */
{
    char key[32]; const char *q;
    snprintf(key, sizeof key, " %s=", name);
    q = strstr(line, key);
    if (!q) return (uint64_t)-1;
    q = strchr(q + strlen(key), '/');
    return q ? strtoull(q + 1, NULL, 10) : (uint64_t)-1;
}

static void cell_publish(uint64_t replays, uint64_t worst, unsigned top_bin, uint32_t probe)
{
    uint64_t s = atomic_load(&g_k_cell.seq);
    atomic_store(&g_k_cell.seq, s + 1u);
    atomic_store(&g_k_cell.replays, replays);
    atomic_store(&g_k_cell.bticks, replays * 1000u);
    atomic_store(&g_k_cell.bcycles, replays * 48000u);
    atomic_store(&g_k_cell.ev[0], replays * 3u);
    atomic_store(&g_k_cell.worst_ticks, worst);
    atomic_store(&g_k_cell.probe, probe);
    atomic_store(&g_k_cell.pmceid0, 0x7FFF0F3Fu);
    atomic_store(&g_k_cell.hist[top_bin], atomic_load(&g_k_cell.hist[top_bin]) + 1u);
    atomic_store(&g_k_cell.seq, s + 2u);
}

int main(void)
{
    int n, i;
    uint64_t k = 0;

    printf("=== R0542 test_k_instrument: the K instrument's core-0 half on synthetic reads (ADR-0081 D10.9) ===\n");

    /* ---------------- T1, T2: class P throughout (watch.fields = 12, 13, 14, 15: all P) ---------------- */
    interval(312, 1000, 12);                                  /* the first read: no previous, nothing counted */
    for (i = 0; i < 40; i++) interval(312, 1000, 12u + (uint64_t)(i % 4));
    board_cores_k_status(&g_o, 5);
    n = take();
    CHECK(n == 3 && strncmp(L[0], "[CK] 5 P ", 9) == 0 && strncmp(L[1], "[CK] 5 S ", 9) == 0 && strncmp(L[2], "[CK] 5 1 ", 9) == 0,
          "T1: a status print gives exactly three lines, [CK] 5 P, [CK] 5 S, [CK] 5 1 (%d)", n);
    CHECK(fld(L[0], "n") == 40, "T1: the first interval is not counted: 41 reads, n = %llu (want 40)", (unsigned long long)fld(L[0], "n"));
    CHECK(fld(L[0], "lines") == 40u * 312u && fld(L[0], "cyc") == 40u * 312u * 1000u && fld(L[1], "n") == 0,
          "T2: lines %llu, cyc %llu over the 40 counted P intervals; S n = %llu", (unsigned long long)fld(L[0], "lines"),
          (unsigned long long)fld(L[0], "cyc"), (unsigned long long)fld(L[1], "n"));
    for (i = 0; i < 40; i++) interval(312, 1000, 12u + (uint64_t)(i % 4));
    board_cores_k_status(&g_o, 10);
    n = take();
    CHECK(n == 3 && fld(L[0], "n") == 8, "T1: after the print, the print's interval and the 31 after are not counted: 40 intervals, n = %llu (want 8)",
          (unsigned long long)fld(L[0], "n"));
    CHECK(fld(L[0], "lines") == 8u * 312u && fld(L[0], "cyc") == 8u * 312u * 1000u && fld(L[0], "ticks") == 8u * (312u * 1000u / 28u + 3u),   /* [R0555: + the switch's 3] */
          "T2: lines, cyc and ticks add the 8 counted intervals only (%llu %llu %llu)", (unsigned long long)fld(L[0], "lines"),
          (unsigned long long)fld(L[0], "cyc"), (unsigned long long)fld(L[0], "ticks"));
    {
        char want[128];
        snprintf(want, sizeof want, " ev=%u/%u/%u/%u/%u/%u ", 8u * 312u, 16u * 312u, 24u * 312u, 32u * 312u, 40u * 312u, 48u * 312u);
        CHECK(strstr(L[0], want) != NULL, "T2: the six events add the counted intervals only (%s)", want);
        CHECK(strstr(L[0], " fq=8/80 ww=16/160 mw=24/240 sw=8/24 ") != NULL && fld(L[0], "wk") == 40u && fld(L[0], "ee") == 56u,
              "T2: the waits (count/ticks), the switches (R0555, ADR-0085 D8.1: sw=8/24), wk and ee add the counted intervals only (%.70s)", strstr(L[0], " fq="));
    }
    /* a print of the loop (board_cores_k_taint) voids likewise */
    for (i = 0; i < 31; i++) interval(312, 1000, 12u + (uint64_t)(i % 4));   /* the status print's 32 voided reads end here at 31 + ... */
    interval(312, 1000, 12);                                                   /* the 32nd: the status taint is spent, counted from the next */
    board_cores_k_taint();
    for (i = 0; i < 33; i++) interval(312, 1000, 12u + (uint64_t)(i % 4));
    board_cores_k_status(&g_o, 15);
    n = take();
    CHECK(n == 3 && fld(L[0], "n") == 1, "T1: board_cores_k_taint() voids its interval and the 31 after: n = %llu (want 1: the 33rd read)",
          (unsigned long long)fld(L[0], "n"));

    /* ---------------- T3: the class table; P intervals 1,000 a line, S 2,000 ---------------- */
    for (i = 0; i < 32; i++) { interval(312, 1000, 12); }                     /* spend the status taint, in P */
    k = 16;                                                                   /* table index 0 */
    for (i = 0; i < 160; i++) {
        const uint64_t T = (k_table[(k - 1) % 16] == 'P') ? 1000u : 2000u;   /* the interval that ends began at the previous read */
        interval(312, T, k);
        k++;
    }
    board_cores_k_status(&g_o, 20);
    n = take();
    {
        uint64_t nP = fld(L[0], "n"), nS = fld(L[1], "n");
        CHECK(n == 3 && nP + nS == 160u && nP == 80u && nS == 80u, "T3: 160 counted intervals, P %llu and S %llu (the table is half P)",
              (unsigned long long)nP, (unsigned long long)nS);
        CHECK(fld(L[0], "cyc") == fld(L[0], "lines") * 1000u && fld(L[1], "cyc") == fld(L[1], "lines") * 2000u,
              "T3: the class that ends is charged: T_P = %llu/%llu, T_S = %llu/%llu (want exactly 1,000 and 2,000 a line)",
              (unsigned long long)fld(L[0], "cyc"), (unsigned long long)fld(L[0], "lines"), (unsigned long long)fld(L[1], "cyc"),
              (unsigned long long)fld(L[1], "lines"));
        CHECK(fld(L[0], "tmed") == 0u && fld(L[0], "tp95") == 0u && fld(L[0], "tmax") == 1000u && fld(L[1], "tmed") == 1024u && fld(L[1], "tmax") == 2000u,
              "T7: tmed/tp95 are bin lower edges (P 1,000 in [0, 1,024), S 2,000 in [1,024, 2,048)) and tmax the exact worst");
    }

    /* ---------------- T4: pub < replayed_serial ---------------- */
    for (i = 0; i < 32; i++) interval(312, 1000, 12);
    g_o.pub = 5; g_o.repl = 10;
    for (i = 0; i < 10; i++) interval(312, 1000, 12);
    board_cores_k_status(&g_o, 25);
    n = take();
    CHECK(n == 3 && fld(L[0], "lag") == 0u && fld2(L[0], "lag") == 0u, "T4: pub 5 < replayed_serial 10: lag %llu/%llu (want 0/0, never 2^64 - 5)",
          (unsigned long long)fld(L[0], "lag"), (unsigned long long)fld2(L[0], "lag"));
    g_o.pub = 14; g_o.repl = 10;
    for (i = 0; i < 32; i++) interval(312, 1000, 12);
    for (i = 0; i < 10; i++) interval(312, 1000, 12);
    board_cores_k_status(&g_o, 30);
    n = take();
    CHECK(n == 3 && fld(L[0], "lag") == 40u && fld2(L[0], "lag") == 4u, "T4: pub 14 > replayed_serial 10: lag sum/max %llu/%llu (want 40/4)",
          (unsigned long long)fld(L[0], "lag"), (unsigned long long)fld2(L[0], "lag"));
    g_o.pub = 5; g_o.repl = 10;
    board_cores_status_print(&g_o);
    n = (int)g_outn;
    CHECK(strstr(g_out, " pend=0 ") != NULL, "T4: the cores: block's pend with pub < replayed_serial is 0 (%.*s)", n > 120 ? 120 : n, g_out);
    g_outn = 0; g_out[0] = '\0';

    /* ---------------- T5: core 1's line ---------------- */
    /* the windows so far printed core 1's line from an empty cell: rp=0 ... k1=pending */
    cell_publish(100, 2087, 41, K_PROBE_OK);
    for (i = 0; i < 2; i++) interval(312, 1000, 12);
    board_cores_k_status(&g_o, 35);
    n = take();
    CHECK(n == 3 && fld(L[2], "rp") == 100u && fld(L[2], "bc") == 4800000u && strstr(L[2], " worst=2100/2087 k1=ok pm=0x7FFF0F3F snap=ok ") != NULL,
          "T5: a good snapshot: rp, bc, the window bound (bin 41's upper edge 2,100) and the exact worst, k1, pm, snap=ok (%s)", L[2]);
    atomic_store(&g_k_cell.seq, atomic_load(&g_k_cell.seq) + 1u);             /* odd for good: every attempt fails */
    board_cores_k_status(&g_o, 40);
    n = take();
    CHECK(n == 3 && strstr(L[2], " 1 rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0 k1=ok pm=0x7FFF0F3F snap=torn ") != NULL,
          "T5: a torn read prints no number it did not read, k1/pm from the last good snapshot (%s)", L[2]);
    atomic_store(&g_k_cell.seq, atomic_load(&g_k_cell.seq) + 1u);             /* even again */
    cell_publish(250, 60000, 149, K_PROBE_OK);                                /* an overflow-bin replay */
    board_cores_k_status(&g_o, 45);
    n = take();
    CHECK(n == 3 && fld(L[2], "rp") == 150u && strstr(L[2], " worst=60000/60000 ") != NULL && strstr(L[2], " snap=span ") != NULL,
          "T5: the next good read spans two windows (rp 150 = 250 - 100), snap=span; the overflow bin's window bound is the since-boot worst (%s)", L[2]);
    cell_publish(260, 60000, 3, K_PROBE_VOID);
    board_cores_k_status(&g_o, 50);
    n = take();
    CHECK(n == 3 && strstr(L[2], " bc=- ev=-/-/-/-/-/- worst=200/60000 k1=void ") != NULL && strstr(L[2], " snap=ok ") != NULL,
          "T5: a void probe prints bc and ev as '-' (%s)", L[2]);

    /* ---------------- T6: the pooled histogram ---------------- */
    {
        const uint64_t ts[] = { 180, 185, 190, 195, 200, 205 };
        const uint64_t Tw[] = { 50000, 80000, 81000, 82000, 83000, 99000 };
        int w, ch = 0;
        uint64_t chn = 0;
        char chline[8192] = "";
        for (w = 0; w < 6; w++) {
            for (i = 0; i < 32; i++) interval(312, 1000, 12);
            for (i = 0; i < 10; i++) interval(312, Tw[w], 12);
            board_cores_k_status(&g_o, ts[w]);
            n = take();
            for (i = 0; i < n; i++) if (strncmp(L[i], "[CH] ", 5) == 0) { ch++; memcpy(chline, L[i], sizeof chline - 1u); chline[sizeof chline - 1u] = '\0'; chn = fld(L[i], "n"); }
            if (ts[w] == 200) CHECK(n == 4 && strncmp(L[3], "[CH] 200 P ", 11) == 0, "T6: t=200 prints its three [CK] lines and then [CH] (%d lines)", n);
        }
        CHECK(ch == 1 && chn == 40u && strstr(chline, " bins=4 79872:10 80896:10 81920:10 82944:10 ") != NULL,
              "T6: [CH] printed once, pooling windows 185-200 only (n=40, four bins of 10; not 180's 50,000 nor 205's 99,000): %s", chline);
    }

    printf("test_k_instrument: %d checks, %d failures\n", g_pass + g_fail, g_fail);
    return g_fail ? 1 : 0;
}
