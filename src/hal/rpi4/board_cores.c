/*
 * board_cores.c - R0542 (ADR-0081 D7, D17, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."): the
 * cores stage's HAL printers and its clock hook. The contract is in board_cores.h. Compiled only with AMINDS_SMP_CORES.
 *
 * It names no am_machine_t, no g_machine and no m->: the stage copies what it prints. Every literal it prints is in the token table of
 * tests/check_cores_log_grammar.sh (the grammar of SPEC 5.1 and 5.3). Direct prints (uart0_puts): the cores: block is part of the status
 * line, which is itself a direct print; the FATAL line precedes a halt.
 */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"
#include "board_cores.h"
#include "uart0.h"
#include "smp_rpi4.h"

#ifdef BOARD_CORES_HOST_SEAM
/* R0542 Part B (ADR-0081 D10.9): the host unit test (releases/R0542_Denise_Core1_Board/tests/host/test_k_instrument.c) compiles this file
 * with BOARD_CORES_HOST_SEAM and supplies every hardware read - the pattern of R0536's BAR_HOST_SEAM. No board image defines it. */
uint64_t board_cores_seam_cntpct(void);
uint64_t board_cores_seam_cycles(void);
int      board_cores_seam_events(uint64_t ev[6]);
uint64_t board_cores_seam_wakes(void);
#endif
/* ADR-0080 D10.2-D10.3: the deadline hook's clock, CNTPCT_EL0 (54 MHz); the isb keeps the read after the spin that precedes it */
static uint64_t bc_cntpct(void *ctx)
{
    uint64_t v;

    (void)ctx;
#ifdef BOARD_CORES_HOST_SEAM
    v = board_cores_seam_cntpct();
#else
    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory");
#endif
    return v;
}

am_cores_clock_t board_cores_clock(void)
{
    am_cores_clock_t k;

    k.now = bc_cntpct;
    k.ctx = NULL;
    k.delta = BOARD_CORES_DELTA;
    k.delta_lock = BOARD_CORES_DELTA_LOCK;
    return k;
}

static void bc_dec(uint64_t v)
{
    char b[21];
    int i = 20;

    b[i] = '\0';
    do {
        b[--i] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u);
    uart0_puts(&b[i]);
}

void board_cores_fatal_line(const am_cores_stall_t *sr, unsigned site)
{
    uart0_puts("FATAL cores-stall wait=");
    uart0_puts(am_cores_wait_name(sr->name));
    uart0_puts(" awaited=");
    bc_dec(sr->awaited);
    uart0_puts(" replayed=");
    bc_dec(sr->replayed);
    uart0_puts(" pub=");
    bc_dec(sr->pub);
    uart0_puts(" bus=");
    bc_dec(sr->bus_serial);
    uart0_puts(" paula=");
    bc_dec(sr->paula_serial);
    uart0_puts(" pending=");
    bc_dec((uint64_t)sr->pending);
    uart0_puts(" elapsed=");
    bc_dec(sr->elapsed);
    uart0_puts(" site=");
    uart0_puts(site == BOARD_CORES_SITE_STATUS ? "status" : (site == BOARD_CORES_SITE_SWITCH ? "switch" : "step"));
    if (sr->name == AM_CORES_W_LOCK) {
        uart0_puts(" lock=");
        bc_dec((uint64_t)sr->lock);
        uart0_puts(" holder=");
        bc_dec((uint64_t)sr->holder);
    }
    uart0_puts("\n");
}

#if defined(AM_CORES_FRAME_HASH) || defined(AM_CORES_SWITCH)
/* ADR-0081 D2.5, A-Q1 (lii): core 1 painted its own stack slice above the canary with SMP_STK_PATTERN in the worker's first act
 * (smp_den_worker.S); the lowest word no longer holding the pattern bounds what it has used. A diagnostic read, by core 0, of memory core 1
 * may be writing: volatile, and never acted on. */
static uint64_t bc_stack_high_water(void)
{
    const volatile uint64_t *w = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[0][8];
    const volatile uint64_t *top = (const volatile uint64_t *)(uintptr_t)&g_smp_stack[0][SMP_STACK_SIZE];

    while (w < top && *w == SMP_STK_PATTERN) {
        w++;
    }
    return (uint64_t)((uintptr_t)top - (uintptr_t)w);
}

void board_cores_status_print(const board_cores_obs_t *o)
{
#if defined(AM_CORES_SWITCH)
    uart0_puts(" cores: kind=k");
#elif defined(AM_CORES_FORCE_WAIT)
    uart0_puts(" cores: kind=w");
#else
    uart0_puts(" cores: kind=h");
#endif
    uart0_puts(" fqw=");
    bc_dec(o->fqw);
    uart0_puts(" ww=");
    bc_dec(o->ww);
    uart0_puts(" wws=");
    bc_dec(o->wws);
    uart0_puts(" mw=");
    bc_dec(o->mw);
    uart0_puts(" fqt=");
    bc_dec(o->fqt);
    uart0_puts(" wwt=");
    bc_dec(o->wwt);
    uart0_puts(" mwt=");
    bc_dec(o->mwt);
    uart0_puts(" pend=");
    bc_dec(o->pub > o->repl ? o->pub - o->repl : 0u);   /* ADR-0081 D7.2 (C5): never the unsigned wrap of a stale pub */
    uart0_puts(" stkhw=");
    bc_dec(bc_stack_high_water());
}
#endif

#ifdef AM_CORES_SWITCH
/*
 * R0542 Part B (ADR-0081 D9-D12, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; SPEC 5.2, 6.3-6.6):
 * THE TRIPWIRE IMAGE'S INSTRUMENT, CORE 0'S HALF. Core 0 alone runs this code (the stage calls it); its state is file-static, core 0's.
 *
 * THE INTERVAL (D10.1-D10.4). The stage calls board_cores_k_field_end after on_field in the AM_LINE_WATCH_FIELD branch, after the class
 * switch: the read ends one interval and begins the next. The interval that ends is charged to the class it ran under (cur_s, set at the
 * previous read to the class the switch then chose), so the P -> S drain inside the switch is charged to P (ADR-0079 D5.3, N8) and the
 * S -> P call to S. The machine starts in P (am_machine_cores_start); the first interval (boot to the first field end) has no previous
 * read and is never counted. T of an interval = its PMCCNTR cycles over its lines (the watch's serial difference); T of a window and class
 * = the sum of the class's counted cycles over the sum of its counted lines (ADR-0081 D14.3).
 *
 * THE TAINT (D10.6, C2). A print sets taint = 32. At each field-end read `counted = (taint == 0)` is taken FIRST, then the taint is
 * decremented: the interval in which a print happened ends with taint 32 and is not counted, nor are the 31 after it (R0536's BAR_TAINT,
 * smp_bar.c). EVERY accumulator - n, lines, cycles, ticks, the histogram, the events, the waits, the lag, the wake and ee deltas, the pooled
 * histogram - adds counted intervals only.
 *
 * THE STATUS PRINT (D7.3, SPEC 6.5). After the status line's newline: `[CK] <t> P ...`, `[CK] <t> S ...`, `[CK] <t> 1 ...`, each ending
 * with its check (FNV-1a 64 of the text before it, 16 hex digits, [BH]'s rule), and at t = 200 once `[CH] 200 P ...`. Then the window's
 * accumulators are reset and the taint set (the print burst is a print).
 *
 * CORE 1'S LINE (D9.2-D9.3). The K cell is read under its sequence word, at most 8 attempts; a failed read prints `snap=torn` with no number
 * it did not read (`rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0`, k1 and pm as the last good snapshot holds them) and does NOT update the
 * previous snapshot, so the next good read covers two windows and prints `snap=span`. The window's figures are the difference of two good
 * snapshots; `worst=` is the window's upper bound (the upper edge of the highest non-empty bin of the histogram difference - for the
 * overflow bin, which has no upper edge, the exact since-boot worst, which bounds every replay of the window) and the exact since-boot worst
 * replay, in ticks. bc and ev print `-` unless the probe is ok.
 *
 * Hardware reads are the seams below (BOARD_CORES_HOST_SEAM: the host unit test supplies them). The lines are built in a buffer to compute
 * their check, then printed at once: every literal is a bk_puts argument, and tests/check_cores_log_grammar.sh's token table holds them all.
 */
#include <stdatomic.h>
#include "smp_den_k.h"
#include "am_pmu_rpi4.h"

#define BCK_TAINT     32u            /* a print voids its interval and the 31 after (ADR-0081 D10.6; R0536's BAR_TAINT) */
#define BCK_BIN_W     1024u          /* the interval-T histogram's bin, cycles (ADR-0079 D5.5: no coarser than 1,024) */
#define BCK_BINS      256u           /* + one overflow bin at index BCK_BINS, from 262,144 cycles */
#define BCK_RETRIES   8u             /* the K cell's read: at most 8 attempts (ADR-0081 D9.2) */
#define BCK_LINE_MAX  8192u          /* the longest line: [CH] with every one of its 257 bins non-empty, about 5 KB */
#define BCK_EV        AM_PMU_RPI4_COUNTERS

#ifdef BOARD_CORES_HOST_SEAM
#define BC_CYCLES()     board_cores_seam_cycles()
#define BC_EVENTS(ev)   board_cores_seam_events(ev)
#define BC_WAKES()      board_cores_seam_wakes()
#else
#define BC_CYCLES()     am_pmu_rpi4_cycles_sync()                                         /* isb; mrs pmccntr_el0; isb (R0536's read) */
static int bc_events(uint64_t ev[BCK_EV])
{
    uint64_t c;

    return am_pmu_rpi4_snapshot(&c, ev);                                                   /* core 0's six events, wrap-corrected */
}
#define BC_EVENTS(ev)   bc_events(ev)
#define BC_WAKES()      (*(const volatile uint64_t *)&g_smp_rec[0].l_wakes)              /* core 1's SMP_L_WAKES word, a plain read */
#endif

static const char k_class_table[16] = { 'S', 'S', 'P', 'S', 'S', 'P', 'S', 'S', 'P', 'S', 'S', 'P', 'P', 'P', 'P', 'P' };   /* ADR-0079 D5.3 */

typedef struct bck_acc {                     /* one class's counted intervals in the current window */
    uint64_t n, lines, cyc, ticks;
    uint64_t ev[BCK_EV];
    uint64_t fq_n, fq_t, ww_n, ww_t, mw_n, mw_t;
    uint64_t sw_n, sw_t;                     /* R0555 (ADR-0085 D8.1): the class switch's calls and ticks */
    uint64_t lag_sum, lag_max, wk, ee, tmax;
#ifdef AM_CORES_K_PROBE
    uint64_t pw_n, pw_t, pw_i;               /* R0558 (ADR-0085 A3 S1 (a)): the pace-wait's calls, ticks and iterations */
    uint64_t tmaxf, nb;                      /* R0558 (A3 S1 (b)): the field of the largest-T interval; the intervals over BCK_NB_EDGE */
#endif
    uint32_t hist[BCK_BINS + 1u];
} bck_acc_t;

#define BCK_P 0u
#define BCK_S 1u
static struct {
    int      have;                           /* a previous field-end read exists */
    unsigned cur_s;                          /* the class of the interval in progress: BCK_P (the start) or BCK_S */
    unsigned taint;
    int      ev_ok;                          /* the previous read's event snapshot succeeded */
    uint64_t cy, tk, serial, wk, ee;         /* the previous read */
    uint64_t ev[BCK_EV];
    uint64_t fqw, fqt, ww, wwt, mw, mwt;
    uint64_t sw_t0, sw_n, sw_t;              /* R0555 (ADR-0085 D8.1): the switch in progress, and the calls and ticks since the last read */
    int      sw_armed;                       /* R0558 (ADR-0085 A2.1): the bracket in progress is a class change */
#ifdef AM_CORES_K_PROBE
    uint64_t pw_t0, pw_n, pw_t, pw_i;        /* R0558 (A3 S1 (a)): the pace bracket in progress, and its calls, ticks and iterations since the last read */
    int      pw_armed;
#endif
    bck_acc_t acc[2];
    uint32_t pool[BCK_BINS + 1u];            /* the pooled P histogram of the windows labelled 185, 190, 195, 200 (ADR-0081 D7.3) */
    uint64_t pool_n;
    int      pool_printed;
    k_priv_t prev;                           /* the last good snapshot of the K cell (zero before the first) */
    int      prev_torn;                      /* the last read failed: the next good one spans two windows */
} g_bck;

static char     g_bck_line[BCK_LINE_MAX];
static unsigned g_bck_len;

static void bk_puts(const char *s)
{
    while (*s != '\0' && g_bck_len < BCK_LINE_MAX - 20u) {
        g_bck_line[g_bck_len++] = *s++;
    }
}

static void bk_dec(uint64_t v)
{
    char b[21];
    int i = 20;

    b[i] = '\0';
    do {
        b[--i] = (char)('0' + (int)(v % 10u));
        v /= 10u;
    } while (v != 0u);
    bk_puts(&b[i]);
}

static void bk_hex(uint64_t v, int digits, int upper)
{
    static const char lo[] = "0123456789abcdef";
    static const char up[] = "0123456789ABCDEF";
    char b[17];
    int i;

    for (i = digits - 1; i >= 0; i--) {
        b[i] = (upper ? up : lo)[v & 15u];
        v >>= 4;
    }
    b[digits] = '\0';
    bk_puts(b);
}

/* the line's check (FNV-1a 64 of everything before it, [BH]'s rule), its newline, and the print */
static void bk_end(void)
{
    uint64_t h = 0xcbf29ce484222325ull;
    unsigned i;

    for (i = 0u; i < g_bck_len; i++) {
        h ^= (uint64_t)(unsigned char)g_bck_line[i];
        h *= 0x100000001b3ull;
    }
    bk_puts(" ");
    bk_hex(h, 16, 0);
    bk_puts("\n");
    g_bck_line[g_bck_len] = '\0';
    uart0_puts(g_bck_line);
    g_bck_len = 0u;
}

int board_cores_k_class(uint64_t watch_fields)
{
#ifdef AM_CORES_K_ALLP
    /* R0555 (ADR-0085 D8.2, RATIFIED 2026-11-09): every interval P - no P -> S switch, whose drain-switch would put the field-end wait back
     * inside the ending P interval (F10); the reading of R-SPEED-SPOOKY's closing rule (D8.3 (a)) */
    (void)watch_fields;
    (void)k_class_table;
    return 1;
#else
    return k_class_table[watch_fields % 16u] == 'P';
#endif
}

void board_cores_k_class_fatal(uint64_t watch_fields)
{
    uart0_puts("FATAL cores-class refused class=");
    uart0_puts(board_cores_k_class(watch_fields) ? "P" : "S");
    uart0_puts(" field=");
    bc_dec(watch_fields);
    uart0_puts("\n");
}

void board_cores_k_switch_begin(int cur_p, int want_p)
{
    /* R0558 (ADR-0085 A2.1): a call that changes nothing is not a wait - nothing is armed */
    g_bck.sw_armed = ((cur_p != 0) != (want_p != 0));
    if (g_bck.sw_armed) {
        g_bck.sw_t0 = bc_cntpct(NULL);
    }
}

void board_cores_k_switch_end(void)
{
    if (!g_bck.sw_armed) {
        return;
    }
    g_bck.sw_armed = 0;
    g_bck.sw_n++;
    g_bck.sw_t += bc_cntpct(NULL) - g_bck.sw_t0;
}

#ifdef AM_CORES_K_PROBE
void board_cores_k_pace_begin(void)
{
    g_bck.pw_t0 = bc_cntpct(NULL);
    g_bck.pw_armed = 1;
}

void board_cores_k_pace_end(uint32_t iterations)
{
    if (!g_bck.pw_armed) {
        return;                                               /* an end that no begin armed adds nothing */
    }
    g_bck.pw_armed = 0;
    g_bck.pw_n++;
    g_bck.pw_t += bc_cntpct(NULL) - g_bck.pw_t0;
    g_bck.pw_i += iterations;
}
#endif

void board_cores_k_taint(void)
{
    g_bck.taint = BCK_TAINT;
}

void board_cores_k_field_end(const board_cores_obs_t *o, uint64_t watch_fields, uint64_t watch_serial)
{
    const uint64_t cy = BC_CYCLES();
    uint64_t tk, ev[BCK_EV], wk, ee, lag;
    int ev_ok, counted;
    unsigned i;

    tk = bc_cntpct(NULL);
    ev_ok = BC_EVENTS(ev);
    wk = BC_WAKES();
    ee = atomic_load_explicit(&g_k_ee.ee, memory_order_relaxed);
    lag = o->pub > o->repl ? o->pub - o->repl : 0u;          /* ADR-0081 D7.2 (C5): a stale pub in an S field is not a wrap to 2^64 */
    counted = g_bck.have && g_bck.taint == 0u;                /* D10.6: tested at the read that ends the interval, before the decrement */
    if (g_bck.taint != 0u) {
        g_bck.taint--;
    }
    if (counted) {
        bck_acc_t *a = &g_bck.acc[g_bck.cur_s];               /* the class that ended */
        const uint64_t lines = watch_serial - g_bck.serial;
        const uint64_t dc = cy - g_bck.cy;
        const uint64_t T = (lines != 0u) ? dc / lines : dc;   /* a FIELD read always follows a closed line: lines >= 1 */
        const uint64_t bin = T / BCK_BIN_W;

        a->n++;
        a->lines += lines;
        a->cyc += dc;
        a->ticks += tk - g_bck.tk;
        if (ev_ok && g_bck.ev_ok) {
            for (i = 0u; i < BCK_EV; i++) {
                a->ev[i] += ev[i] - g_bck.ev[i];
            }
        }
        a->fq_n += o->fqw - g_bck.fqw;
        a->fq_t += o->fqt - g_bck.fqt;
        a->ww_n += o->ww - g_bck.ww;
        a->ww_t += o->wwt - g_bck.wwt;
        a->mw_n += o->mw - g_bck.mw;
        a->mw_t += o->mwt - g_bck.mwt;
        a->sw_n += g_bck.sw_n;                                /* R0555 (ADR-0085 D8.1): the switch ran before this read, inside the interval */
        a->sw_t += g_bck.sw_t;
        a->lag_sum += lag;
        if (lag > a->lag_max) {
            a->lag_max = lag;
        }
        a->wk += wk - g_bck.wk;
        a->ee += ee - g_bck.ee;
        a->hist[bin < BCK_BINS ? bin : BCK_BINS]++;
        if (T > a->tmax) {
            a->tmax = T;
#ifdef AM_CORES_K_PROBE
            a->tmaxf = watch_fields;                          /* R0558 (A3 S1 (b)): the first of a tie keeps its field (strict >) */
#endif
        }
#ifdef AM_CORES_K_PROBE
        if (T > BCK_NB_EDGE) {
            a->nb++;
        }
        a->pw_n += g_bck.pw_n;                                /* the pace bracket ran before this read, inside the interval */
        a->pw_t += g_bck.pw_t;
        a->pw_i += g_bck.pw_i;
#endif
    }
    g_bck.have = 1;
    g_bck.cy = cy;
    g_bck.tk = tk;
    g_bck.serial = watch_serial;
    g_bck.wk = wk;
    g_bck.ee = ee;
    g_bck.ev_ok = ev_ok;
    for (i = 0u; i < BCK_EV; i++) {
        g_bck.ev[i] = ev[i];
    }
    g_bck.fqw = o->fqw; g_bck.fqt = o->fqt;
    g_bck.ww = o->ww;   g_bck.wwt = o->wwt;
    g_bck.mw = o->mw;   g_bck.mwt = o->mwt;
    g_bck.sw_n = 0u;    g_bck.sw_t = 0u;
#ifdef AM_CORES_K_PROBE
    g_bck.pw_n = 0u;    g_bck.pw_t = 0u;    g_bck.pw_i = 0u;
#endif
    g_bck.cur_s = board_cores_k_class(watch_fields) ? BCK_P : BCK_S;   /* the class the switch chose for the interval that begins */
}

/* the lower edge of the bin holding rank r (1-based) of a histogram of n entries; 0 when n is 0 */
static uint64_t bck_rank_edge(const uint32_t *h, uint64_t n, uint64_t r)
{
    uint64_t cum = 0u;
    unsigned b;

    if (n == 0u) {
        return 0u;
    }
    for (b = 0u; b <= BCK_BINS; b++) {
        cum += h[b];
        if (cum >= r) {
            return (uint64_t)b * BCK_BIN_W;
        }
    }
    return (uint64_t)BCK_BINS * BCK_BIN_W;
}

static void bck_class_line(uint64_t t, const char *tag, const bck_acc_t *a)
{
    unsigned i;

    bk_puts("[CK] ");
    bk_dec(t);
    bk_puts(tag);
    bk_dec(a->n);
    bk_puts(" lines=");
    bk_dec(a->lines);
    bk_puts(" cyc=");
    bk_dec(a->cyc);
    bk_puts(" ticks=");
    bk_dec(a->ticks);
    bk_puts(" tmed=");
    bk_dec(bck_rank_edge(a->hist, a->n, (a->n + 1u) / 2u));            /* rank ceil(n / 2) */
    bk_puts(" tp95=");
    bk_dec(bck_rank_edge(a->hist, a->n, (95u * a->n + 99u) / 100u));   /* rank ceil(0.95 n) */
    bk_puts(" tmax=");
    bk_dec(a->tmax);
#ifdef AM_CORES_K_PROBE
    bk_puts(" tmaxf=");                                       /* R0558 (A3 S1 (b)) */
    bk_dec(a->tmaxf);
    bk_puts(" nb=");
    bk_dec(a->nb);
    bk_puts("@");
    bk_dec(BCK_NB_EDGE);
#endif
    bk_puts(" ev=");
    for (i = 0u; i < BCK_EV; i++) {
        if (i != 0u) {
            bk_puts("/");
        }
        bk_dec(a->ev[i]);
    }
    bk_puts(" fq=");
    bk_dec(a->fq_n);
    bk_puts("/");
    bk_dec(a->fq_t);
    bk_puts(" ww=");
    bk_dec(a->ww_n);
    bk_puts("/");
    bk_dec(a->ww_t);
    bk_puts(" mw=");
    bk_dec(a->mw_n);
    bk_puts("/");
    bk_dec(a->mw_t);
    bk_puts(" sw=");                                          /* R0555 (ADR-0085 D8.1) */
    bk_dec(a->sw_n);
    bk_puts("/");
    bk_dec(a->sw_t);
#ifdef AM_CORES_K_PROBE
    bk_puts(" pw=");                                          /* R0558 (A3 S1 (a)) */
    bk_dec(a->pw_n);
    bk_puts("/");
    bk_dec(a->pw_t);
    bk_puts("/");
    bk_dec(a->pw_i);
#endif
    bk_puts(" lag=");
    bk_dec(a->lag_sum);
    bk_puts("/");
    bk_dec(a->lag_max);
    bk_puts(" wk=");
    bk_dec(a->wk);
    bk_puts(" ee=");
    bk_dec(a->ee);
    bk_end();
}

/* the K cell under its sequence word: 1 and a consistent copy, or 0 after BCK_RETRIES failed attempts */
static int bck_snapshot(k_priv_t *out)
{
    unsigned attempt, i;

    for (attempt = 0u; attempt < BCK_RETRIES; attempt++) {
        const uint64_t s1 = atomic_load_explicit(&g_k_cell.seq, memory_order_acquire);
        uint64_t s2;

        if ((s1 & 1u) != 0u) {
            continue;                                         /* a publish in progress */
        }
        out->replays = atomic_load_explicit(&g_k_cell.replays, memory_order_relaxed);
        out->bticks = atomic_load_explicit(&g_k_cell.bticks, memory_order_relaxed);
        out->bcycles = atomic_load_explicit(&g_k_cell.bcycles, memory_order_relaxed);
        for (i = 0u; i < K_EVENTS; i++) {
            out->ev[i] = atomic_load_explicit(&g_k_cell.ev[i], memory_order_relaxed);
        }
        out->worst_ticks = atomic_load_explicit(&g_k_cell.worst_ticks, memory_order_relaxed);
        out->worst_cycles = atomic_load_explicit(&g_k_cell.worst_cycles, memory_order_relaxed);
        out->probe = atomic_load_explicit(&g_k_cell.probe, memory_order_relaxed);
        out->pmceid0 = atomic_load_explicit(&g_k_cell.pmceid0, memory_order_relaxed);
        for (i = 0u; i < K_HIST_BINS; i++) {
            out->hist[i] = atomic_load_explicit(&g_k_cell.hist[i], memory_order_relaxed);
        }
        atomic_thread_fence(memory_order_acquire);
        s2 = atomic_load_explicit(&g_k_cell.seq, memory_order_relaxed);
        if (s1 == s2) {
            return 1;
        }
    }
    return 0;
}

/* the upper edge, in ticks, of replay-histogram bin b (D9.3); the overflow bin has none */
static uint64_t bck_bin_top(unsigned b)
{
    if (b < K_HIST_FINE) {
        return (uint64_t)(b + 1u) * K_HIST_FINE_W;
    }
    return K_HIST_COARSE0 + (uint64_t)(b - K_HIST_FINE + 1u) * K_HIST_COARSE_W;
}

/* prev <- cur, field by field: a structure assignment of this size is a call to memcpy under -flto, which the image does not link */
static void bck_keep(k_priv_t *prev, const k_priv_t *cur)
{
    unsigned i;

    prev->replays = cur->replays;
    prev->bticks = cur->bticks;
    prev->bcycles = cur->bcycles;
    for (i = 0u; i < K_EVENTS; i++) {
        prev->ev[i] = cur->ev[i];
    }
    prev->worst_ticks = cur->worst_ticks;
    prev->worst_cycles = cur->worst_cycles;
    prev->probe = cur->probe;
    prev->pmceid0 = cur->pmceid0;
    for (i = 0u; i < K_HIST_BINS; i++) {
        prev->hist[i] = cur->hist[i];
    }
}

static void bck_probe_word(uint32_t probe)
{
    bk_puts(probe == K_PROBE_OK ? "ok" : (probe == K_PROBE_VOID ? "void" : "pending"));
}

static void bck_core1_line(uint64_t t)
{
    static k_priv_t cur;                                      /* core 0's copy (static: about 0.8 KB, off the stack) */
    unsigned i;

    bk_puts("[CK] ");
    bk_dec(t);
    if (!bck_snapshot(&cur)) {                                /* torn: print no number that was not read; prev stays */
        bk_puts(" 1 rp=0 bt=0 bc=- ev=-/-/-/-/-/- worst=0/0 k1=");
        bck_probe_word(g_bck.prev.probe);
        bk_puts(" pm=0x");
        bk_hex(g_bck.prev.pmceid0, 8, 1);
        bk_puts(" snap=torn");
        g_bck.prev_torn = 1;
        bk_end();
        return;
    }
    {
        const int ok = (cur.probe == K_PROBE_OK);
        uint64_t wtop = 0u;
        unsigned top = K_HIST_BINS;

        for (i = K_HIST_BINS; i-- > 0u;) {
            if (cur.hist[i] != g_bck.prev.hist[i]) {
                top = i;
                break;
            }
        }
        if (top == K_HIST_BINS - 1u) {
            wtop = cur.worst_ticks;                           /* the overflow bin: the since-boot worst bounds the window's */
        } else if (top < K_HIST_BINS) {
            wtop = bck_bin_top(top);
        }
        bk_puts(" 1 rp=");
        bk_dec(cur.replays - g_bck.prev.replays);
        bk_puts(" bt=");
        bk_dec(cur.bticks - g_bck.prev.bticks);
        bk_puts(" bc=");
        if (ok) {
            bk_dec(cur.bcycles - g_bck.prev.bcycles);
        } else {
            bk_puts("-");
        }
        if (ok) {
            bk_puts(" ev=");
            for (i = 0u; i < K_EVENTS; i++) {
                if (i != 0u) {
                    bk_puts("/");
                }
                bk_dec(cur.ev[i] - g_bck.prev.ev[i]);
            }
        } else {
            bk_puts(" ev=-/-/-/-/-/-");
        }
        bk_puts(" worst=");
        bk_dec(wtop);
        bk_puts("/");
        bk_dec(cur.worst_ticks);
        bk_puts(" k1=");
        bck_probe_word(cur.probe);
        bk_puts(" pm=0x");
        bk_hex(cur.pmceid0, 8, 1);
        bk_puts(g_bck.prev_torn ? " snap=span" : " snap=ok");
        bk_end();
        bck_keep(&g_bck.prev, &cur);
        g_bck.prev_torn = 0;
    }
}

void board_cores_k_status(const board_cores_obs_t *o, uint64_t t)
{
    unsigned b;

    (void)o;                                                  /* the window's figures are the field-end reads'; the cores: block printed o */
    bck_class_line(t, " P n=", &g_bck.acc[BCK_P]);
    bck_class_line(t, " S n=", &g_bck.acc[BCK_S]);
    bck_core1_line(t);
    if (t == 185u || t == 190u || t == 195u || t == 200u) {   /* ADR-0079 D5.6: the P fields of the windows 185-200 of one boot */
        for (b = 0u; b <= BCK_BINS; b++) {
            g_bck.pool[b] += g_bck.acc[BCK_P].hist[b];
        }
        g_bck.pool_n += g_bck.acc[BCK_P].n;
    }
    if (t == 200u && !g_bck.pool_printed) {
        unsigned k = 0u;

        for (b = 0u; b <= BCK_BINS; b++) {
            k += (g_bck.pool[b] != 0u) ? 1u : 0u;
        }
        bk_puts("[CH] 200 P n=");
        bk_dec(g_bck.pool_n);
        bk_puts(" bins=");
        bk_dec(k);
        for (b = 0u; b <= BCK_BINS; b++) {
            if (g_bck.pool[b] != 0u) {
                bk_puts(" ");
                bk_dec((uint64_t)b * BCK_BIN_W);
                bk_puts(":");
                bk_dec(g_bck.pool[b]);
            }
        }
        bk_end();
        g_bck.pool_printed = 1;
    }
    for (b = 0u; b < 2u; b++) {                               /* the next window starts empty */
        bck_acc_t *a = &g_bck.acc[b];
        unsigned i;

        a->n = a->lines = a->cyc = a->ticks = 0u;
        for (i = 0u; i < BCK_EV; i++) {
            a->ev[i] = 0u;
        }
        a->fq_n = a->fq_t = a->ww_n = a->ww_t = a->mw_n = a->mw_t = 0u;
        a->sw_n = a->sw_t = 0u;
        a->lag_sum = a->lag_max = a->wk = a->ee = a->tmax = 0u;
#ifdef AM_CORES_K_PROBE
        a->pw_n = a->pw_t = a->pw_i = a->tmaxf = a->nb = 0u;
#endif
        for (i = 0u; i <= BCK_BINS; i++) {
            a->hist[i] = 0u;
        }
    }
    g_bck.taint = BCK_TAINT;                                  /* the print burst is a print (D10.6) */
}
#endif
