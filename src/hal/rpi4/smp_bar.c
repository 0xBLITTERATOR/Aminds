/*
 * smp_bar.c -- R0536 (ADR-0075; specs/barrier_instrument.md 2.4). Core 0's side of the cross-core barrier and its in-image
 * instrument. Only with AMINDS_SMP_BARRIER (src/hal/rpi4/CMakeLists.txt adds it, compiled -fno-lto, as smp_rpi4.c is, so that
 * tests/check_smp_barrier.sh reads real machine code in its object). Core 0 alone runs this file; the workers run smp_bar_worker.S.
 *
 *   smp_bar_register_ring()   main.c, once: the closed-record ring's geometry, derived by the compiler from the machine's headers;
 *   smp_bar_part_a()          guest.c, after am_pmu_rpi4_begin(): the boot micro-benchmark (ADR-0075 D6), then Part B's begin line;
 *   smp_bar_boundary()        guest.c, beside am_pmu_rpi4_poll(), at every line boundary: the shadow barrier (D7);
 *   smp_bar_status_field()    main.c, ks_on_status, after smp_rpi4_status_field(): " bar: ..." (D10) and the window's reset.
 *
 * THE PRIMITIVE (D2): a star with one control cell and one acknowledgement cell per worker, each cell the sole property of one
 * writer. Core 0 stores the payload, then publishes the sequence by Store-Release (STLR); a worker acquires it (LDAXR + WFE, or
 * LDAR) and acknowledges by Store-Release of one word that holds its sequence. No read-modify-write, no STXR, no cache maintenance
 * (D5), no sev outside bar_sev_publish (Part A's comparison variant, D4).
 *
 * Grades and reasons are ADR-0075's; this file restates none of them beyond what a reader of the code needs.
 */
#include <stdint.h>
#include <stddef.h>
#include "uart0.h"
#include "smp_layout.h"
#include "smp_rpi4.h"
#include "am_pmu_rpi4.h"
#include "smp_bar.h"
#ifdef AMINDS_LINE_PROFILE
#include "smp_lprof.h"      /* R0537 (ADR-0076): the line profile rides this unit's hooks */
#endif

/* ---- storage: .bss, 128-aligned, written and read only after the join (D5) -------------------------------------------- */
smp_bar_cell_t g_bar_ctl[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));
smp_bar_cell_t g_bar_dat[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));
smp_bar_cell_t g_bar_ack[SMP_NSEC]  __attribute__((aligned(BAR_CELL_SIZE)));
smp_bar_cell_t g_bar_ring           __attribute__((aligned(BAR_CELL_SIZE)));

/* ---- the seams (R0535's pattern: every hardware access is here) ---------------------------------------------------- */
#ifndef BAR_HOST_SEAM
static inline uint64_t bar_cyc(void)  { return am_pmu_rpi4_cycles_sync(); }
static inline uint64_t bar_cnt(void)  { uint64_t v; __asm__ volatile("mrs %0, cntpct_el0" : "=r"(v) :: "memory"); return v; }
static inline uint64_t bar_freq(void) { uint64_t v; __asm__ volatile("mrs %0, cntfrq_el0"  : "=r"(v)); return v; }
static inline uint64_t bar_isar0(void){ uint64_t v; __asm__ volatile("mrs %0, id_aa64isar0_el1" : "=r"(v)); return v; }
static inline uint64_t bar_ctr(void)  { uint64_t v; __asm__ volatile("mrs %0, ctr_el0" : "=r"(v)); return v; }
static inline uint64_t bar_ldar(uintptr_t a) { uint64_t v; __asm__ volatile("ldar %0, [%1]" : "=r"(v) : "r"(a) : "memory"); return v; }
static inline void     bar_stlr(uintptr_t a, uint64_t v) { __asm__ volatile("stlr %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline uint64_t bar_ldr(uintptr_t a)  { uint64_t v; __asm__ volatile("ldr %0, [%1]" : "=r"(v) : "r"(a) : "memory"); return v; }
static inline void     bar_str(uintptr_t a, uint64_t v)  { __asm__ volatile("str %0, [%1]" :: "r"(v), "r"(a) : "memory"); }
static inline void     bar_dmb_ish(void) { __asm__ volatile("dmb ish" ::: "memory"); }
static inline void     bar_dsb_ish(void) { __asm__ volatile("dsb ish" ::: "memory"); }
static inline void     bar_sev_insn(void){ __asm__ volatile("sev" ::: "memory"); }
#endif

/* ---- constants ----------------------------------------------------------------------------------------------------- */
#define BAR_N           65536u          /* samples per Part A variant (after BAR_WARM discarded rounds) */
#define BAR_WARM        256u
#define BAR_CAL_N       4096u
#define BAR_TMO_A_DIV   500u            /* Part A wait bound: CNTFRQ / 500 = 2 ms */
#define BAR_TMO_B_DIV   10000u          /* Part B wait bound: CNTFRQ / 10000 = 100 us */
#define BAR_HB          512u            /* cycle histogram: 512 buckets of 8 cycles; the 513th collects the rest */
#define BAR_TB          256u            /* tick histogram: 256 buckets of 1 tick */
#define BAR_PERIOD      32u             /* the field schedule's period */
#define BAR_TAINT       32u             /* fields voided by a status print: the print's own and the 31 after it - one whole period, so the classes stay balanced */

enum { BAR_CLS_A = 0, BAR_CLS_B = 1, BAR_CLS_K1 = 2, BAR_CLS_K3 = 3, BAR_NCLS = 4 };
/* the period-32 table (ADR-0075 D7.3): every class 8 times, once at each residue modulo 8 (so a workload of period 2, 4 or 8 fields
 * falls on every class alike), and every ordered pair (previous field's class, this field's class) exactly twice (so a carry-over
 * that depends on the previous field's class falls on every class alike and cancels in C). Found by exhaustive search; rule B15. */
#define A_ BAR_CLS_A
#define B_ BAR_CLS_B
#define K1 BAR_CLS_K1
#define K3 BAR_CLS_K3
static const uint8_t k_sched[BAR_PERIOD] = { A_, A_, A_, B_, A_, B_, A_, K1, B_, B_, B_, K1, K1, A_, K1, A_,
                                             K3, K1, K1, K3, B_, K3, K3, B_, K1, K3, K3, A_, K3, K1, B_, K3 };
#undef A_
#undef B_
#undef K1
#undef K3
static const char    k_sched_txt[BAR_PERIOD + 1] = "AAABABA1BBB11A1A3113B33B133A31B3";   /* k_sched, as the [BAR] B begin line prints it */
_Static_assert(sizeof k_sched_txt == BAR_PERIOD + 1u && BAR_TB <= BAR_HB, "schedule text and histogram sizes");
#ifdef AMINDS_LINE_PROFILE
/* R0537 (ADR-0076 D5): the profile's class numbering is this table's - A and B (0, 1) are the OFF classes whose lines its e-histograms pool */
_Static_assert(BAR_NCLS == LP_NCLS && BAR_CLS_A == 0 && BAR_CLS_B == 1 && LP_OFF_CLASSES == 2u, "the line profile's classes are the schedule's");
#endif

/* ---- histograms ---------------------------------------------------------------------------------------------------- */
typedef struct { uint32_t h[BAR_HB + 1u]; uint32_t nb, sh; uint64_t n, min, max, sum; } bar_hist_t;

static void hist_init(bar_hist_t *s, uint32_t nb, uint32_t sh)
{
    uint32_t i;

    for (i = 0u; i <= BAR_HB; i++) {
        s->h[i] = 0u;
    }
    s->nb = nb; s->sh = sh; s->n = 0u; s->min = ~0ull; s->max = 0u; s->sum = 0u;
}

static void hist_add(bar_hist_t *s, uint64_t v)
{
    const uint64_t b = v >> s->sh;

    s->h[(b < s->nb) ? (uint32_t)b : s->nb]++;
    s->n++;
    s->sum += v;
    if (v < s->min) { s->min = v; }
    if (v > s->max) { s->max = v; }
}

/* the lower edge of the bucket holding the ceil(n * num / den)-th smallest sample; the overflow bucket answers with max */
static uint64_t hist_pct(const bar_hist_t *s, uint32_t num, uint32_t den)
{
    uint64_t want, acc = 0u;
    uint32_t i;

    if (s->n == 0u) {
        return 0u;
    }
    want = (s->n * num + den - 1u) / den;
    for (i = 0u; i < s->nb; i++) {
        acc += s->h[i];
        if (acc >= want) {
            const uint64_t edge = (uint64_t)i << s->sh;      /* the bucket's lower edge, held inside [min, max] so the order is real */

            return (edge < s->min) ? s->min : ((edge > s->max) ? s->max : edge);
        }
    }
    return s->max;
}

/* ---- formatting (own helpers, no printf) --------------------------------------------------------------------------- */
static void bar_put_hex(uint64_t v, unsigned digits)
{
    static const char k_hex[] = "0123456789ABCDEF";
    char b[2 + 16 + 1];
    unsigned i;

    b[0] = '0'; b[1] = 'x';
    for (i = 0u; i < digits; i++) {
        b[2 + i] = k_hex[(v >> (4u * (digits - 1u - i))) & 0xFu];
    }
    b[2 + digits] = '\0';
    uart0_puts(b);
}

static void bar_put_dec(uint64_t v)
{
    char b[21];
    unsigned i = sizeof b - 1u;

    b[i] = '\0';
    do { b[--i] = (char)('0' + (v % 10u)); v /= 10u; } while (v != 0u);
    uart0_puts(&b[i]);
}

static void bar_put_kv(const char *k, uint64_t v) { uart0_puts(k); bar_put_dec(v); }

/* ---- private state (core 0 only, plain statics) --------------------------------------------------------------------- */
typedef struct {
    int      ring_ok, b_on;
    unsigned mask, dead;                  /* usable workers; workers that timed out (bit n-1) */
    uint64_t cal, freq, tmo_a, tmo_b;
    uint64_t seqn[SMP_NSEC + 1u];         /* publishes so far to core n (index = core) */
    unsigned mode[SMP_NSEC + 1u];         /* the discipline core n is waiting in */
    uint64_t seen[SMP_NSEC + 1u];         /* the last round whose statistics were taken */
    uint64_t fields, prev_serial, s_prev, serial_prev_field;
    int      have_field;
    unsigned taint;                       /* fields still to be voided after a status print */
    uint64_t f_x, f_b;                    /* this field's pending X sum and boundary count (ON classes) */
    uint64_t f_ms, f_rd;                  /* this field's pending misses and worker rounds whose statistics were taken (ON classes) */
    /* the window (reset by smp_bar_status_field) */
    uint64_t nf[BAR_NCLS], sumf[BAR_NCLS], suml[BAR_NCLS], nbv[BAR_NCLS], xsv[BAR_NCLS];
    uint64_t lag[BAR_NCLS], to[BAR_NCLS], ms[BAR_NCLS], rd[BAR_NCLS];   /* ms and rd: counted fields only, the same set as nbv (P4) */
    uint64_t nls, nlr;                    /* 64-byte lines the workers read, and the rounds that read them */
} bar_state_t;

static bar_state_t g_bar;
static bar_hist_t  g_bar_x[2];            /* X_pipe, cycles: ON-1, ON-3 */
static bar_hist_t  g_bar_xd, g_bar_wt;    /* ticks, both ON classes */
static bar_hist_t  g_bar_a, g_bar_axd;    /* Part A: the variant's round trip (cycles) and one-way latency (ticks) */

/* ---- the primitive, core 0's half --------------------------------------------------------------------------------- */
static uintptr_t bar_ctl(unsigned n) { return (uintptr_t)&g_bar_ctl[n - 1u]; }
static uintptr_t bar_dat(unsigned n) { return (uintptr_t)&g_bar_dat[n - 1u]; }
static uintptr_t bar_ack(unsigned n) { return (uintptr_t)&g_bar_ack[n - 1u]; }

/* the one SEV in the image: Part A's comparison variant. noinline and noclone so that no loop duplicates it and -O3 makes no
 * specialised copy under another name (rule B6 names the symbol). */
static __attribute__((noinline, noclone)) void bar_sev_publish(uintptr_t ctl, uint64_t seq)
{
    bar_stlr(ctl + BAR_C_SEQ, seq);
    bar_dsb_ish();                        /* DDI 0487 D1.7.1.5: a DSB before any SEV */
    bar_sev_insn();
}

/* payload first, into the buffer of the sequence's parity, then the sequence, by the discipline the worker waits in.
 * O8 (ADR-0075 D3): the caller holds, by an acquiring load (or a load and DMB ISH), an acknowledgement >= seq - 2 from core n, so
 * buffer seq mod 2 was last read for round seq - 2 and that round is complete: bar_shadow waits for seq - 1 at each boundary,
 * Part A and bar_set_mode for seq itself. */
static void bar_publish(unsigned n, uint64_t seq, uint64_t cmd, uint64_t a0, unsigned mode)
{
    const uintptr_t c = bar_ctl(n);
    const uintptr_t pb = c + BAR_C_PAY + ((uintptr_t)(seq & 1u) << BAR_C_PAY_SH);

    bar_str(pb + BAR_P_CMD, cmd);
    bar_str(pb + BAR_P_A0, a0);
    bar_str(pb + BAR_P_TPUB, bar_cnt());
    if (mode == BAR_MODE_DMB) {
        bar_dmb_ish();
        bar_str(c + BAR_C_SEQ, seq);
    } else if (mode == BAR_MODE_SEV) {
        bar_sev_publish(c, seq);
    } else {
        bar_stlr(c + BAR_C_SEQ, seq);
    }
}

/* wait until core n's acknowledged sequence has reached `want` (modulo 2^32); the packed word is returned in *w.
 * 0 = reached, 1 = the bound passed first. The time is read only every 64th spin: the bound is coarse by design. */
static int bar_wait(unsigned n, uint64_t want, uint64_t tmo, unsigned mode, uint64_t *w)
{
    const uintptr_t a = bar_ack(n);
    uint64_t t0 = 0u, v;
    unsigned i = 0u;

    for (;;) {
        v = (mode == BAR_MODE_DMB) ? bar_ldr(a + BAR_A_WORD) : bar_ldar(a + BAR_A_WORD);
        if ((int32_t)((uint32_t)v - (uint32_t)want) >= 0) {
            break;
        }
        if (i == 0u) {
            t0 = bar_cnt();
        }
        if ((++i & 63u) == 0u && bar_cnt() - t0 > tmo) {
            *w = v;
            return 1;
        }
    }
    if (mode == BAR_MODE_DMB) {
        bar_dmb_ish();
    }
    *w = v;
    return 0;
}

static uint64_t bar_xd_of(uint64_t w) { return (w >> BAR_A_XD_SH) & BAR_A_FIELD12; }
static uint64_t bar_wt_of(uint64_t w) { return (w >> BAR_A_WT_SH) & BAR_A_FIELD12; }
static uint64_t bar_nl_of(uint64_t w) { return (w >> BAR_A_NL_SH) & BAR_A_NL_MAX; }
static uint64_t bar_ms_of(uint64_t w) { return (w >> BAR_A_MISS_SH) & 1u; }

/* switch core n's waiting discipline: one MODE publish in the discipline it is in now, its acknowledgement in the new one */
static int bar_set_mode(unsigned n, unsigned mode)
{
    uint64_t w;
    const uint64_t p = ++g_bar.seqn[n];

    bar_publish(n, p, BAR_CMD_MODE, mode, g_bar.mode[n]);
    if (bar_wait(n, p, g_bar.tmo_a, mode, &w) != 0) {
        g_bar.dead |= 1u << (n - 1u);
        return 1;
    }
    g_bar.mode[n] = mode;
    return 0;
}

/* ---- Part A: the boot micro-benchmark (D6) ------------------------------------------------------------------------- */
static void bar_a_cal(void)
{
    uint32_t i;
    uint64_t t0, t1;

    hist_init(&g_bar_a, BAR_HB, 3);
    for (i = 0u; i < BAR_CAL_N; i++) {
        t0 = bar_cyc();
        t1 = bar_cyc();
        hist_add(&g_bar_a, t1 - t0);
    }
    g_bar.cal = hist_pct(&g_bar_a, 1, 2);
    uart0_puts("[BAR] A id isar0="); bar_put_hex(bar_isar0(), 16);
    uart0_puts(" ctr=");             bar_put_hex(bar_ctr(), 16);
    bar_put_kv(" cntfrq=", g_bar.freq);
    bar_put_kv(" cal_min=", g_bar_a.min);
    bar_put_kv(" cal_p50=", g_bar.cal);
    bar_put_kv(" cal_max=", g_bar_a.max);
    bar_put_kv(" n=", BAR_CAL_N);
    uart0_puts("\n");
}

/* one variant: `k` workers in wmask, discipline `mode`, command `cmd`; the line is printed whatever happened */
static void bar_a_variant(const char *name, unsigned wmask, unsigned mode, unsigned cmd)
{
    unsigned n, k = 0u, w_ok = 1u;
    uint64_t chk_bad = 0u, to = 0u, r, rounds = 0u;
    uint64_t t0, t1, w;

    hist_init(&g_bar_a, BAR_HB, 3);
    hist_init(&g_bar_axd, BAR_TB, 0);
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wmask >> (n - 1u)) & 1u) {
            k++;
        }
    }
    if ((wmask & g_bar.dead) != 0u) {                            /* a worker that timed out earlier is not asked again */
        w_ok = 0u;
    }
    for (n = 1u; w_ok && n <= SMP_NSEC; n++) {
        if (((wmask >> (n - 1u)) & 1u) && mode != BAR_MODE_MON && bar_set_mode(n, mode) != 0) {
            w_ok = 0u;
            to++;                                                /* the switch into this discipline timed out: this variant's timeout */
        }
    }
    for (r = 0u; w_ok && r < (uint64_t)BAR_N + BAR_WARM; r++) {
        uint64_t seq[SMP_NSEC + 1u];

        for (n = 1u; n <= SMP_NSEC; n++) {                       /* the payload: eight words, before the publish */
            if (((wmask >> (n - 1u)) & 1u) && cmd == BAR_CMD_ECHO) {
                unsigned i;
                const uint64_t s = g_bar.seqn[n] + 1u;

                for (i = 0u; i < BAR_D_WORDS; i++) {
                    bar_str(bar_dat(n) + 8u * i, s + (uint64_t)i * BAR_DATA_K);
                }
            }
        }
        t0 = bar_cyc();
        for (n = 1u; n <= SMP_NSEC; n++) {
            if ((wmask >> (n - 1u)) & 1u) {
                seq[n] = ++g_bar.seqn[n];
                bar_publish(n, seq[n], cmd, 0u, mode);
            }
        }
        for (n = 1u; n <= SMP_NSEC; n++) {
            if (((wmask >> (n - 1u)) & 1u) && bar_wait(n, seq[n], g_bar.tmo_a, mode, &w) != 0) {
                to++;
                g_bar.dead |= 1u << (n - 1u);
                w_ok = 0u;
            }
        }
        t1 = bar_cyc();
        if (!w_ok) {
            break;
        }
        for (n = 1u; n <= SMP_NSEC; n++) {                       /* checks, outside the timed region */
            if ((wmask >> (n - 1u)) & 1u) {
                const uint64_t wv = bar_ldar(bar_ack(n) + BAR_A_WORD);

                if (cmd == BAR_CMD_ECHO) {
                    const uint64_t want = 8u * seq[n] + 28u * BAR_DATA_K;

                    if (bar_ldr(bar_ack(n) + BAR_A_CHK) != want || (uint32_t)wv != (uint32_t)seq[n]) {
                        chk_bad++;
                    }
                }
                if (r >= BAR_WARM) {
                    hist_add(&g_bar_axd, bar_xd_of(wv));
                }
            }
        }
        if (r >= BAR_WARM) {
            const uint64_t d = t1 - t0;

            hist_add(&g_bar_a, d > g_bar.cal ? d - g_bar.cal : 0u);
            rounds++;
        }
    }
    for (n = 1u; n <= SMP_NSEC; n++) {                           /* back to the monitor loop */
        if (((wmask >> (n - 1u)) & 1u) && mode != BAR_MODE_MON && !((g_bar.dead >> (n - 1u)) & 1u) && bar_set_mode(n, BAR_MODE_MON) != 0) {
            to++;                                                /* the switch back timed out: counted here, so P2's to=0 sees it */
        }
    }
    uart0_puts("[BAR] A "); uart0_puts(name);
    bar_put_kv(" k=", k);
    uart0_puts(" w=");
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wmask >> (n - 1u)) & 1u) { bar_put_dec(n); }
    }
    if (rounds == 0u) {                                          /* nothing was measured: a void line, with the reason */
        uart0_puts(" void reason=");
        uart0_puts(to != 0u ? "timeout" : "dead");
        uart0_puts("\n");
        uart0_tx_flush();
        return;
    }
    bar_put_kv(" n=", rounds);
    bar_put_kv(" min=", rounds != 0u ? g_bar_a.min : 0u);
    bar_put_kv(" p50=", hist_pct(&g_bar_a, 1, 2));
    bar_put_kv(" p99=", hist_pct(&g_bar_a, 99, 100));
    bar_put_kv(" max=", rounds != 0u ? g_bar_a.max : 0u);
    bar_put_kv(" xd50=", hist_pct(&g_bar_axd, 1, 2));
    bar_put_kv(" xd99=", hist_pct(&g_bar_axd, 99, 100));
    bar_put_kv(" xdmax=", g_bar_axd.n != 0u ? g_bar_axd.max : 0u);
    uart0_puts(cmd == BAR_CMD_ECHO ? " chk=" : " chk=-");
    if (cmd == BAR_CMD_ECHO) { bar_put_dec(chk_bad); }
    bar_put_kv(" to=", to);
    uart0_puts("\n");
    uart0_tx_flush();
}

static unsigned bar_lowest(unsigned m) { return m & (~m + 1u); }

void smp_bar_part_a(int pmu_ok)
{
    const unsigned usable = smp_rpi4_usable_mask();
    unsigned n, first;

    g_bar.freq = (bar_freq() != 0u) ? bar_freq() : (uint64_t)SMP_FREQ_DEFAULT;   /* the board's CNTFRQ, as R0535 reads it */
    g_bar.tmo_a = g_bar.freq / BAR_TMO_A_DIV;
    g_bar.tmo_b = g_bar.freq / BAR_TMO_B_DIV;
    if (!pmu_ok || usable == 0u || !g_bar.ring_ok) {
        uart0_puts("[BAR] A void reason=");
        uart0_puts(!pmu_ok ? "pmu" : (usable == 0u ? "no-worker" : "ring"));
        uart0_puts("\n");
#ifdef AMINDS_LINE_PROFILE
        smp_lprof_calibrate(0);
#endif
        return;
    }
    g_bar.mask = usable;
    bar_a_cal();
    first = bar_lowest(usable);
    for (n = 1u; n <= SMP_NSEC; n++) {                           /* the round trip to each core, four disciplines */
        const unsigned m = 1u << (n - 1u);

        if (!(usable & m)) { continue; }
        bar_a_variant("rt-mon", m, BAR_MODE_MON, BAR_CMD_ECHO);
        bar_a_variant("rt-spin", m, BAR_MODE_SPIN, BAR_CMD_ECHO);
        bar_a_variant("rt-dmb", m, BAR_MODE_DMB, BAR_CMD_ECHO);
        bar_a_variant("rt-sev", m, BAR_MODE_SEV, BAR_CMD_ECHO);
    }
    bar_a_variant("ping-mon", first, BAR_MODE_MON, BAR_CMD_PING);
    bar_a_variant("ping-spin", first, BAR_MODE_SPIN, BAR_CMD_PING);
    if ((usable & 3u) == 3u) {                                   /* the star: k = 2, k = 3 */
        bar_a_variant("star-mon", 3u, BAR_MODE_MON, BAR_CMD_ECHO);
        bar_a_variant("star-spin", 3u, BAR_MODE_SPIN, BAR_CMD_ECHO);
    }
    if (usable == 7u) {
        bar_a_variant("star-mon", 7u, BAR_MODE_MON, BAR_CMD_ECHO);
        bar_a_variant("star-spin", 7u, BAR_MODE_SPIN, BAR_CMD_ECHO);
    }
    g_bar.mask = usable & ~g_bar.dead;
    g_bar.b_on = (g_bar.mask != 0u);
    hist_init(&g_bar_x[0], BAR_HB, 3); hist_init(&g_bar_x[1], BAR_HB, 3);
    hist_init(&g_bar_xd, BAR_TB, 0);   hist_init(&g_bar_wt, BAR_TB, 0);
    uart0_puts("[BAR] B begin workers="); bar_put_hex(g_bar.mask, 1);
    uart0_puts(" sched="); uart0_puts(k_sched_txt);
    bar_put_kv(" tmo_us=", 1000000u / BAR_TMO_B_DIV);
    bar_put_kv(" cal=", g_bar.cal);
    uart0_puts("\n");
    uart0_tx_flush();
#ifdef AMINDS_LINE_PROFILE
    smp_lprof_calibrate(g_bar.b_on);
#endif
}

/* ---- the ring and Part B (D7) -------------------------------------------------------------------------------------- */
void smp_bar_register_ring(const smp_bar_ring_t *r)
{
    unsigned i;

    for (i = 0u; i < 16u; i++) {
        g_bar_ring.w[i] = ((const uint64_t *)r)[i];
    }
    g_bar.ring_ok = (r->base0 != 0u && r->base1 != 0u && r->cap_e != 0u && r->cap_w != 0u && r->rec_size > r->off_tail);
}

static void bar_window_reset(void)
{
    unsigned c;

    for (c = 0u; c < BAR_NCLS; c++) {
        g_bar.nf[c] = g_bar.sumf[c] = g_bar.suml[c] = g_bar.nbv[c] = g_bar.xsv[c] = 0u;
        g_bar.lag[c] = g_bar.to[c] = g_bar.ms[c] = g_bar.rd[c] = 0u;
    }
    g_bar.nls = g_bar.nlr = 0u;
    hist_init(&g_bar_x[0], BAR_HB, 3); hist_init(&g_bar_x[1], BAR_HB, 3);
    hist_init(&g_bar_xd, BAR_TB, 0);   hist_init(&g_bar_wt, BAR_TB, 0);
}

/* one ON boundary: publish to every active worker, then wait for each to have acknowledged the PREVIOUS publish (the merge's
 * S+k-2: everything but the line just closed); X_pipe is the cycles of all of it, minus the bracket's own cost */
static void bar_shadow(unsigned cls, uint64_t serial)
{
    const unsigned wm = (cls == BAR_CLS_K1) ? bar_lowest(g_bar.mask & ~g_bar.dead) : (g_bar.mask & ~g_bar.dead);
    uint64_t p[SMP_NSEC + 1u], w[SMP_NSEC + 1u], t0, t1, x;
    unsigned n;

    t0 = bar_cyc();
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wm >> (n - 1u)) & 1u) {
            p[n] = ++g_bar.seqn[n];
            bar_publish(n, p[n], BAR_CMD_STREAM, serial - 1u, BAR_MODE_MON);
        }
    }
    for (n = 1u; n <= SMP_NSEC; n++) {
        if ((wm >> (n - 1u)) & 1u) {
            const uint64_t want = p[n] - 1u;

            w[n] = bar_ldar(bar_ack(n) + BAR_A_WORD);
            if ((int32_t)((uint32_t)w[n] - (uint32_t)want) < 0) {
                const uint64_t lag = (uint32_t)want - (uint32_t)w[n];

                if (lag > g_bar.lag[cls]) { g_bar.lag[cls] = lag; }
                if (bar_wait(n, want, g_bar.tmo_b, BAR_MODE_MON, &w[n]) != 0) {
                    g_bar.to[cls]++;
                    g_bar.dead |= 1u << (n - 1u);
                }
            }
        }
    }
    t1 = bar_cyc();
    x = (t1 - t0 > g_bar.cal) ? (t1 - t0 - g_bar.cal) : 0u;
    hist_add(&g_bar_x[cls - BAR_CLS_K1], x);
    g_bar.f_x += x;
    g_bar.f_b++;
    for (n = 1u; n <= SMP_NSEC; n++) {                            /* each worker's newest completed round, once */
        if (((wm >> (n - 1u)) & 1u) && !((g_bar.dead >> (n - 1u)) & 1u) && (uint32_t)w[n] != (uint32_t)g_bar.seen[n]) {
            g_bar.seen[n] = w[n];
            hist_add(&g_bar_xd, bar_xd_of(w[n]));
            hist_add(&g_bar_wt, bar_wt_of(w[n]));
            g_bar.f_ms += bar_ms_of(w[n]);
            g_bar.f_rd++;
            g_bar.nls += bar_nl_of(w[n]);
            g_bar.nlr++;
        }
    }
}

void smp_bar_boundary(uint64_t serial, unsigned is_field)
{
    unsigned cls;

    if (!g_bar.b_on) {
        return;
    }
    cls = k_sched[g_bar.fields % BAR_PERIOD];
    if (cls >= BAR_CLS_K1) {
        bar_shadow(cls, serial);
    }
    g_bar.prev_serial = serial;
    if (is_field) {
        const uint64_t s = bar_cyc();
#ifdef AMINDS_LINE_PROFILE
        unsigned lp_counted = 0u;
#endif

        if (g_bar.have_field && g_bar.taint == 0u && serial > g_bar.serial_prev_field && s > g_bar.s_prev) {
#ifdef AMINDS_LINE_PROFILE
            lp_counted = 1u;
#endif
            g_bar.nf[cls]++;
            g_bar.sumf[cls] += s - g_bar.s_prev;
            g_bar.suml[cls] += serial - g_bar.serial_prev_field;
            g_bar.nbv[cls] += g_bar.f_b;
            g_bar.xsv[cls] += g_bar.f_x;
            g_bar.ms[cls] += g_bar.f_ms;
            g_bar.rd[cls] += g_bar.f_rd;
        }
#ifdef AMINDS_LINE_PROFILE
        smp_lprof_field(cls, lp_counted);       /* R0537 (ADR-0076 D5): the field's lines join the class's window, or are dropped, by this rule */
#endif
        g_bar.have_field = 1;
        if (g_bar.taint != 0u) {
            g_bar.taint--;
        }
        g_bar.s_prev = s;
        g_bar.serial_prev_field = serial;
        g_bar.f_x = g_bar.f_b = g_bar.f_ms = g_bar.f_rd = 0u;
        g_bar.fields++;
    }
}

/* ---- the status field and the window's reset (D10) ----------------------------------------------------------------- */
static void bar_put_cls(unsigned c, const char *tag)
{
    uart0_puts(tag);
    bar_put_dec(g_bar.nf[c]);
    uart0_puts("/");
    if (g_bar.suml[c] != 0u) { bar_put_dec(g_bar.sumf[c] / g_bar.suml[c]); } else { uart0_puts("-"); }
    uart0_puts("/");
    bar_put_dec(g_bar.suml[c]);
    if (c >= BAR_CLS_K1) {
        const bar_hist_t *x = &g_bar_x[c - BAR_CLS_K1];

        uart0_puts("/"); bar_put_dec(g_bar.nbv[c]);
        uart0_puts("/"); bar_put_dec(g_bar.xsv[c]);
        uart0_puts("/"); bar_put_dec(hist_pct(x, 1, 2));
        uart0_puts("/"); bar_put_dec(hist_pct(x, 99, 100));
        uart0_puts("/"); bar_put_dec(x->n != 0u ? x->max : 0u);
        uart0_puts("/"); bar_put_dec(g_bar.lag[c]);
        uart0_puts("/"); bar_put_dec(g_bar.to[c]);
        uart0_puts("/"); bar_put_dec(g_bar.ms[c]);
        uart0_puts("/"); bar_put_dec(g_bar.rd[c]);
    }
}

static void bar_put_tri(const char *tag, const bar_hist_t *s)
{
    uart0_puts(tag);
    bar_put_dec(hist_pct(s, 1, 2));
    uart0_puts("/"); bar_put_dec(hist_pct(s, 99, 100));
    uart0_puts("/"); bar_put_dec(s->n != 0u ? s->max : 0u);
}

void smp_bar_status_field(void)
{
    if (!g_bar.b_on) {
        uart0_puts(" bar=void");
#ifdef AMINDS_LINE_PROFILE
        smp_lprof_status_field();                                /* prints " lp=void": the profile rides the shadow's hook */
#endif
        return;
    }
    g_bar.taint = BAR_TAINT;                                     /* the print and the UART drain behind it are not machine work */
    bar_put_cls(BAR_CLS_A, " bar: A=");
    bar_put_cls(BAR_CLS_B, " B=");
    bar_put_cls(BAR_CLS_K1, " 1=");
    bar_put_cls(BAR_CLS_K3, " 3=");
    bar_put_tri(" xd=", &g_bar_xd);
    bar_put_tri(" wt=", &g_bar_wt);
    uart0_puts(" rl="); bar_put_dec(g_bar.nls); uart0_puts("/"); bar_put_dec(g_bar.nlr);
    uart0_puts(" dead="); bar_put_hex(g_bar.dead, 1);
#ifdef AMINDS_LINE_PROFILE
    smp_lprof_status_field();                                    /* R0537 (ADR-0076 D6): " lp: ..." after " dead=" */
#endif
    bar_window_reset();
}
