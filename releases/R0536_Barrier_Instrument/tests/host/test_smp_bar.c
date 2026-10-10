/*
 * test_smp_bar.c -- R0536 (specs/barrier_instrument.md 5.3): the host unit test T1-T9 and T12 of core 0's side of the barrier.
 *
 * It #includes the REAL smp_bar.c with BAR_HOST_SEAM defined and supplies its seams over a fake world (the one gen_golden.py models, which
 * produces the goldens independently of this code):
 *   - the real g_bar_* cells are the fake memory; every seam call is checked against them;
 *   - a cycle clock: bar_cyc() returns it then advances it by STEP; every load seam (bar_ldar, bar_ldr) advances it by POLL;
 *   - a tick clock: bar_cnt() returns 0, 1, 2, ...;
 *   - an event log ("op cell<n>+0x<off>", "cnt", "cyc", "dmb", "dsb", "sev") when switched on, and always the O8 monitor (T12): for every
 *     publish of sequence s to worker n (a store to its control cell's word 0), the highest acknowledgement core 0 has acquired from n (an
 *     ldar of its acknowledgement word, or an ldr of it followed by a dmb ish) must be >= s - 2;
 *   - a scripted fake worker, run by every load of an acknowledgement word: 'at-once' (the newest publish is acknowledged on the first poll
 *     after it), 'after-K-polls' (a sequence once its word was polled K times since its publish), 'never', with refusals (a sequence bound, a
 *     MODE publish of a given discipline) and a wrong check word in a chosen round. It reads its payload from the buffer of the sequence's
 *     parity, as the real worker does.
 * Usage: test_smp_bar <capture-directory>      (writes t4.txt .. t8.txt, kbar_run.txt, status1.txt; exit 0 iff every check holds)
 */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stddef.h>

/* ---- the fake world's constants: = gen_golden.py ---------------------------------------------------------------------------------- */
#define FW_FREQ     50000u
#define FW_STEP     20u
#define FW_POLL     30u
#define FW_C0       1000000u
#define FW_ISAR0    0x0000000000A11120ull
#define FW_CTR      0x000000008444C004ull
static const char FW_SCHED[] = "AAABABA1BBB11A1A3113B33B133A31B3";   /* spec 2.4: the harness's own copy, not k_sched */
static const uint64_t FW_LINE_COST[4] = { 1000u, 1010u, 1020u, 1030u };

/* ---- the seams' prototypes; defined after the include, where the cells are visible ----------------------------------------------- */
static uint64_t bar_cyc(void);
static uint64_t bar_cnt(void);
static uint64_t bar_freq(void);
static uint64_t bar_isar0(void);
static uint64_t bar_ctr(void);
static uint64_t bar_ldar(uintptr_t a);
static void     bar_stlr(uintptr_t a, uint64_t v);
static uint64_t bar_ldr(uintptr_t a);
static void     bar_str(uintptr_t a, uint64_t v);
static void     bar_dmb_ish(void);
static void     bar_dsb_ish(void);
static void     bar_sev_insn(void);
#define BAR_HOST_SEAM 1

/* ---- what smp_bar.c links against --------------------------------------------------------------------------------------------- */
static char     g_out[1u << 16];
static size_t   g_nout;
void uart0_puts(const char *s) { size_t k = strlen(s); if (g_nout + k < sizeof g_out) { memcpy(g_out + g_nout, s, k); g_nout += k; g_out[g_nout] = '\0'; } }
void uart0_tx_flush(void) { }
uint64_t am_pmu_rpi4_cycles_sync(void) { return bar_cyc(); }
static unsigned g_usable = 7u;
unsigned smp_rpi4_usable_mask(void) { return g_usable; }

#include "smp_bar.c"

/* ---- the fake world ------------------------------------------------------------------------------------------------------------- */
static uint64_t g_cyc, g_cnt;
static unsigned long g_polls, g_acc[SMP_NSEC + 1u], g_pub[SMP_NSEC + 1u];
static int g_log_on;
static char g_log[4096][40];
static unsigned g_nlog;
static uint64_t g_acq[SMP_NSEC + 1u], g_pend[SMP_NSEC + 1u];
static int g_pend_on[SMP_NSEC + 1u];
static unsigned long g_o8_pubs, g_o8_viol;

enum { FW_AT_ONCE, FW_AFTER, FW_NEVER };
typedef struct {
    int script;
    unsigned kpolls;
    uint64_t allow_max;          /* sequences above it are never acknowledged */
    uint64_t wrong_chk;          /* this sequence's ECHO check word is wrong (0: none) */
    int refuse_mode;             /* a MODE publish with A0 == refuse_mode is never acknowledged (-1: none) */
    uint64_t pq[1024];           /* after-K-polls: pending sequences and their poll counts */
    unsigned pc[1024], np;
} fw_t;
static fw_t g_fw[SMP_NSEC + 1u];

static int cell_of(uintptr_t a, const char **nm, unsigned *n, unsigned *off)
{
    static const struct { const char *nm; smp_bar_cell_t *base; unsigned cnt; } k[] = {
        { "ctl", g_bar_ctl, SMP_NSEC }, { "dat", g_bar_dat, SMP_NSEC }, { "ack", g_bar_ack, SMP_NSEC }, { "ring", &g_bar_ring, 1u } };
    unsigned i;

    for (i = 0u; i < 4u; i++) {
        const uintptr_t b = (uintptr_t)k[i].base;
        if (a >= b && a < b + (uintptr_t)k[i].cnt * BAR_CELL_SIZE) {
            *nm = k[i].nm; *n = (unsigned)((a - b) / BAR_CELL_SIZE) + 1u; *off = (unsigned)((a - b) % BAR_CELL_SIZE);
            return 1;
        }
    }
    return 0;
}

static void ev(const char *op, uintptr_t a, int has_a)
{
    const char *nm; unsigned n, off;

    if (has_a && cell_of(a, &nm, &n, &off)) {
        g_acc[n] += (strcmp(nm, "ring") != 0);
        if (g_log_on && g_nlog < 4096u) { snprintf(g_log[g_nlog++], sizeof g_log[0], "%s %s%u+0x%02x", op, nm, n, off); }
    } else if (g_log_on && g_nlog < 4096u) {
        snprintf(g_log[g_nlog++], sizeof g_log[0], "%s", op);
    }
}

static uint64_t *word(uintptr_t a) { return (uint64_t *)a; }

static int fw_allowed(unsigned n, uint64_t s)
{
    const fw_t *f = &g_fw[n];
    const uint64_t *b = &g_bar_ctl[n - 1u].w[(BAR_C_PAY + ((s & 1u) << BAR_C_PAY_SH)) / 8u];

    if (f->script == FW_NEVER || s > f->allow_max) { return 0; }
    if (f->refuse_mode >= 0 && b[BAR_P_CMD / 8u] == BAR_CMD_MODE && b[BAR_P_A0 / 8u] == (uint64_t)f->refuse_mode) { return 0; }
    return 1;
}

static void fw_ack(unsigned n, uint64_t s)
{
    fw_t *f = &g_fw[n];
    const uint64_t *b = &g_bar_ctl[n - 1u].w[(BAR_C_PAY + ((s & 1u) << BAR_C_PAY_SH)) / 8u];   /* the payload of the sequence's parity */
    const uint64_t cmd = b[BAR_P_CMD / 8u];
    uint64_t chk = 0u, nl = 0u, miss = 0u;
    unsigned i, j;

    if (cmd == BAR_CMD_ECHO) {
        for (i = 0u; i < BAR_D_WORDS; i++) { chk += g_bar_dat[n - 1u].w[i]; }
        if (s == f->wrong_chk) { chk ^= 1u; }
    }
    if (cmd == BAR_CMD_STREAM) { nl = 10u + s % 5u; miss = (s % 17u == 3u); }
    g_bar_ack[n - 1u].w[BAR_A_CHK / 8u] = chk;
    g_bar_ack[n - 1u].w[0] = (s & 0xFFFFFFFFu) | ((s % 7u) << BAR_A_XD_SH) | ((40u + s % 9u) << BAR_A_WT_SH) | (nl << BAR_A_NL_SH) | (miss << BAR_A_MISS_SH);
    for (i = j = 0u; i < f->np; i++) {
        if (f->pq[i] > s) { f->pq[j] = f->pq[i]; f->pc[j] = f->pc[i]; j++; }
    }
    f->np = j;
}

static void fw_poll(unsigned n)
{
    fw_t *f = &g_fw[n];
    const uint64_t cur = g_bar_ack[n - 1u].w[0] & 0xFFFFFFFFu;
    const uint64_t latest = g_bar_ctl[n - 1u].w[0];
    unsigned i;

    if (f->script == FW_AT_ONCE) {
        if (latest > cur && fw_allowed(n, latest)) { fw_ack(n, latest); }
    } else if (f->script == FW_AFTER) {
        uint64_t best = 0u;

        for (i = 0u; i < f->np; i++) {
            f->pc[i]++;
            if (f->pc[i] >= f->kpolls && f->pq[i] > cur && f->pq[i] > best && fw_allowed(n, f->pq[i])) { best = f->pq[i]; }
        }
        if (best != 0u) { fw_ack(n, best); }
    }
}

static int ack_word(uintptr_t a, unsigned *n)
{
    const char *nm; unsigned off;

    return cell_of(a, &nm, n, &off) && strcmp(nm, "ack") == 0 && off == BAR_A_WORD;
}

static void o8_publish(uintptr_t a, uint64_t v)
{
    const char *nm; unsigned n, off;

    if (cell_of(a, &nm, &n, &off) && strcmp(nm, "ctl") == 0 && off == BAR_C_SEQ) {
        g_o8_pubs++;
        g_pub[n]++;
        if (v >= 3u && g_acq[n] + 2u < v) { g_o8_viol++; }
        if (g_fw[n].np < 1024u) { g_fw[n].pq[g_fw[n].np] = v; g_fw[n].pc[g_fw[n].np] = 0u; g_fw[n].np++; }
    }
}

static uint64_t bar_cyc(void)  { const uint64_t v = g_cyc; g_cyc += FW_STEP; ev("cyc", 0u, 0); return v; }
static uint64_t bar_cnt(void)  { const uint64_t v = g_cnt; g_cnt += 1u; ev("cnt", 0u, 0); return v; }
static uint64_t bar_freq(void) { return FW_FREQ; }
static uint64_t bar_isar0(void){ return FW_ISAR0; }
static uint64_t bar_ctr(void)  { return FW_CTR; }
static uint64_t bar_ldar(uintptr_t a)
{
    unsigned n;
    uint64_t v;

    g_cyc += FW_POLL;
    if (ack_word(a, &n)) { g_polls++; fw_poll(n); }
    v = *word(a);
    if (ack_word(a, &n) && (v & 0xFFFFFFFFu) > g_acq[n]) { g_acq[n] = v & 0xFFFFFFFFu; }
    ev("ldar", a, 1);
    return v;
}
static uint64_t bar_ldr(uintptr_t a)
{
    unsigned n;
    uint64_t v;

    g_cyc += FW_POLL;
    if (ack_word(a, &n)) { g_polls++; fw_poll(n); }
    v = *word(a);
    if (ack_word(a, &n)) { g_pend[n] = v & 0xFFFFFFFFu; g_pend_on[n] = 1; }
    ev("ldr", a, 1);
    return v;
}
static void bar_stlr(uintptr_t a, uint64_t v) { ev("stlr", a, 1); *word(a) = v; o8_publish(a, v); }
static void bar_str(uintptr_t a, uint64_t v)  { ev("str", a, 1); *word(a) = v; o8_publish(a, v); }
static void bar_dmb_ish(void)
{
    unsigned n;

    for (n = 1u; n <= SMP_NSEC; n++) {
        if (g_pend_on[n]) { if (g_pend[n] > g_acq[n]) { g_acq[n] = g_pend[n]; } g_pend_on[n] = 0; }
    }
    ev("dmb", 0u, 0);
}
static void bar_dsb_ish(void)  { ev("dsb", 0u, 0); }
static void bar_sev_insn(void) { ev("sev", 0u, 0); }

/* ---- harness ------------------------------------------------------------------------------------------------------------------ */
static unsigned g_checks, g_failed;
#define CHECK(c, ...) do { g_checks++; if (!(c)) { g_failed++; printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); } } while (0)

static void reset_world(void)
{
    unsigned n;

    memset(&g_bar, 0, sizeof g_bar);
    memset(g_bar_ctl, 0, sizeof g_bar_ctl); memset(g_bar_dat, 0, sizeof g_bar_dat); memset(g_bar_ack, 0, sizeof g_bar_ack);
    memset(&g_bar_ring, 0, sizeof g_bar_ring);
    memset(g_bar_x, 0, sizeof g_bar_x); memset(&g_bar_xd, 0, sizeof g_bar_xd); memset(&g_bar_wt, 0, sizeof g_bar_wt);
    memset(&g_bar_a, 0, sizeof g_bar_a); memset(&g_bar_axd, 0, sizeof g_bar_axd);
    g_cyc = FW_C0; g_cnt = 0u; g_polls = 0u; g_log_on = 0; g_nlog = 0u; g_nout = 0u; g_out[0] = '\0';
    g_o8_pubs = g_o8_viol = 0u; g_usable = 7u;
    for (n = 0u; n <= SMP_NSEC; n++) {
        g_acc[n] = g_pub[n] = 0u; g_acq[n] = g_pend[n] = 0u; g_pend_on[n] = 0;
        memset(&g_fw[n], 0, sizeof g_fw[n]);
        g_fw[n].script = FW_AT_ONCE; g_fw[n].kpolls = 3u; g_fw[n].allow_max = ~0ull; g_fw[n].refuse_mode = -1;
    }
}

static void set_bounds(void) { g_bar.freq = FW_FREQ; g_bar.tmo_a = FW_FREQ / BAR_TMO_A_DIV; g_bar.tmo_b = FW_FREQ / BAR_TMO_B_DIV; }

static FILE *cap(const char *dir, const char *name)
{
    char p[1024];
    FILE *f;

    snprintf(p, sizeof p, "%s/%s", dir, name);
    f = fopen(p, "w");
    if (!f) { perror(p); exit(2); }
    return f;
}

/* the printed lines since the last reset, each written with a prefix (newlines in g_out split them) */
static void put_lines(FILE *f, const char *prefix, const char *suffix)
{
    char *s = g_out, *e;

    while (*s) {
        e = strchr(s, '\n');
        if (!e) { e = s + strlen(s); }
        fprintf(f, "%s%.*s%s\n", prefix, (int)(e - s), s, suffix);
        s = *e ? e + 1 : e;
    }
}

static void register_ring(void)
{
    const smp_bar_ring_t r = { 0x1000u, 0x3000u, 0u, 8u, 10u, 16u, 20u, 4096u, 2u, 200u, 1000u, 6448u, 6680u, 0u, 0u, 0u };

    smp_bar_register_ring(&r);
}

/* ---- T1 histograms ---------------------------------------------------------------------------------------------------------------- */
static void t1(void)
{
    bar_hist_t c, t, e, m;

    hist_init(&c, BAR_HB, 3);
    hist_add(&c, 0); hist_add(&c, 7); hist_add(&c, 8); hist_add(&c, 4095); hist_add(&c, 4096); hist_add(&c, 100000);
    CHECK(c.h[0] == 2u && c.h[1] == 1u && c.h[511] == 1u && c.h[512] == 2u && c.n == 6u, "T1: cycle histogram buckets h0=%u h1=%u h511=%u h512=%u",
          c.h[0], c.h[1], c.h[511], c.h[512]);
    CHECK(c.min == 0u && c.max == 100000u, "T1: cycle min/max %llu/%llu", (unsigned long long)c.min, (unsigned long long)c.max);
    CHECK(hist_pct(&c, 1, 2) == 8u && hist_pct(&c, 99, 100) == 100000u, "T1: cycle p50 %llu (want 8), p99 %llu (want 100000: the overflow bucket answers max)",
          (unsigned long long)hist_pct(&c, 1, 2), (unsigned long long)hist_pct(&c, 99, 100));
    hist_init(&t, BAR_TB, 0);
    hist_add(&t, 0); hist_add(&t, 255); hist_add(&t, 256); hist_add(&t, 4095);
    CHECK(t.h[0] == 1u && t.h[255] == 1u && t.h[256] == 2u && t.h[257] == 0u, "T1: tick histogram h0=%u h255=%u h256=%u h257=%u", t.h[0], t.h[255], t.h[256], t.h[257]);
    CHECK(hist_pct(&t, 1, 2) == 255u && hist_pct(&t, 99, 100) == 4095u, "T1: tick p50 %llu (want 255) p99 %llu (want 4095)",
          (unsigned long long)hist_pct(&t, 1, 2), (unsigned long long)hist_pct(&t, 99, 100));
    hist_init(&e, BAR_HB, 3);
    CHECK(hist_pct(&e, 1, 2) == 0u && hist_pct(&e, 99, 100) == 0u, "T1: an empty histogram answers 0");
    hist_init(&m, BAR_HB, 3);
    hist_add(&m, 3); hist_add(&m, 5);
    /* 3 and 5 share bucket 0 (lower edge 0): both percentiles are that edge held up to min = 3 */
    CHECK(hist_pct(&m, 1, 2) == 3u && hist_pct(&m, 99, 100) == 3u, "T1: the lower edge is held inside [min, max] (p50 %llu want 3, p99 %llu want 3)",
          (unsigned long long)hist_pct(&m, 1, 2), (unsigned long long)hist_pct(&m, 99, 100));
}

/* ---- T2 the schedule -------------------------------------------------------------------------------------------------------------- */
static void t2(void)
{
    unsigned i, c, pairs[4][4] = { { 0 } }, res[4][8] = { { 0 } }, cnt[4] = { 0 };
    int ok_txt = 1, ok_res = 1, ok_pairs = 1;

    for (i = 0u; i < BAR_PERIOD; i++) {
        const unsigned want = (FW_SCHED[i] == 'A') ? 0u : (FW_SCHED[i] == 'B') ? 1u : (FW_SCHED[i] == '1') ? 2u : 3u;
        CHECK(k_sched[i] == want, "T2: k_sched[%u] = %u, want %u", i, k_sched[i], want);
        ok_txt &= (k_sched_txt[i] == FW_SCHED[i]);
        cnt[k_sched[i]]++;
        res[k_sched[i]][i % 8u]++;
        pairs[k_sched[(i + BAR_PERIOD - 1u) % BAR_PERIOD]][k_sched[i]]++;
    }
    for (c = 0u; c < 4u; c++) {
        CHECK(cnt[c] == 8u, "T2: class %u occurs %u times", c, cnt[c]);
        for (i = 0u; i < 8u; i++) { ok_res &= (res[c][i] == 1u); }
        for (i = 0u; i < 4u; i++) { ok_pairs &= (pairs[c][i] == 2u); }
    }
    CHECK(ok_txt && k_sched_txt[BAR_PERIOD] == '\0', "T2: k_sched_txt is not %s", FW_SCHED);
    CHECK(ok_res, "T2: a class is not once at each index modulo 8");
    CHECK(ok_pairs, "T2: an ordered pair (previous, current; cyclic) is not exactly twice");
}

/* ---- T3 bar_wait ------------------------------------------------------------------------------------------------------------------ */
static void t3(void)
{
    uint64_t w;
    int r;

    reset_world(); set_bounds();
    g_bar.seqn[1] = 1u; bar_publish(1u, 1u, BAR_CMD_PING, 0u, BAR_MODE_MON); g_polls = 0u;
    r = bar_wait(1u, 1u, 100u, BAR_MODE_MON, &w);
    CHECK(r == 0 && g_polls == 1u, "T3: acknowledged at once: r=%d after %lu polls (want 0 after 1)", r, g_polls);
    reset_world(); set_bounds(); g_fw[1].script = FW_AFTER; g_fw[1].kpolls = 5u;
    g_bar.seqn[1] = 1u; bar_publish(1u, 1u, BAR_CMD_PING, 0u, BAR_MODE_MON); g_polls = 0u;
    r = bar_wait(1u, 1u, 100u, BAR_MODE_MON, &w);
    CHECK(r == 0 && g_polls == 5u, "T3: after 5 polls: r=%d after %lu polls (want 0 after 5)", r, g_polls);
    reset_world(); set_bounds(); g_fw[1].script = FW_NEVER;
    g_bar.seqn[1] = 1u; bar_publish(1u, 1u, BAR_CMD_PING, 0u, BAR_MODE_MON); g_polls = 0u; g_cnt = 0u;
    r = bar_wait(1u, 1u, 100u, BAR_MODE_MON, &w);
    CHECK(r == 1 && g_polls == 6464u && g_cnt == 102u, "T3: never, bound 100: r=%d after %lu polls, %llu clock reads (want 1, 6464, 102)", r, g_polls,
          (unsigned long long)g_cnt);
    reset_world(); set_bounds(); g_fw[1].script = FW_NEVER;
    g_bar_ack[0].w[0] = 0xFFFFFFFFu; g_polls = 0u; g_cnt = 0u;
    r = bar_wait(1u, 1ull << 32, 100u, BAR_MODE_MON, &w);
    CHECK(r == 1 && g_polls == 6464u, "T3: the wrap: want 2^32, acknowledged 0xFFFFFFFF: r=%d (want 1, not reached) after %lu polls", r, g_polls);
    g_bar_ack[0].w[0] = 0u; g_polls = 0u;
    r = bar_wait(1u, 1ull << 32, 100u, BAR_MODE_MON, &w);
    CHECK(r == 0 && g_polls == 1u, "T3: the wrap: want 2^32, acknowledged 0: r=%d (want 0, reached) after %lu polls", r, g_polls);
    reset_world(); set_bounds();
    g_bar.seqn[1] = 1u; bar_publish(1u, 1u, BAR_CMD_PING, 0u, BAR_MODE_DMB);
    g_log_on = 1; g_nlog = 0u;
    r = bar_wait(1u, 1u, 100u, BAR_MODE_DMB, &w);
    CHECK(r == 0 && g_nlog == 2u && strcmp(g_log[0], "ldr ack1+0x00") == 0 && strcmp(g_log[1], "dmb") == 0,
          "T3: the dmb discipline: r=%d, events %u (%s | %s), want ldr ack1+0x00 then dmb", r, g_nlog, g_nlog > 0 ? g_log[0] : "", g_nlog > 1 ? g_log[1] : "");
}

/* ---- T4 bar_publish --------------------------------------------------------------------------------------------------------------- */
static void t4(const char *dir)
{
    static const struct { unsigned mode; const char *nm; } md[] = { { BAR_MODE_MON, "MON" }, { BAR_MODE_DMB, "DMB" }, { BAR_MODE_SEV, "SEV" } };
    FILE *f = cap(dir, "t4.txt");
    unsigned i, s, k;

    for (i = 0u; i < 3u; i++) {
        for (s = 2u; s <= 3u; s++) {
            reset_world(); set_bounds();
            g_log_on = 1; g_nlog = 0u;
            bar_publish(1u, s, BAR_CMD_ECHO, 7u, md[i].mode);
            fprintf(f, "T4 %s seq=%u: ", md[i].nm, s);
            for (k = 0u; k < g_nlog; k++) { fprintf(f, "%s%s", k ? " | " : "", g_log[k]); }
            fprintf(f, "\n");
            CHECK(g_bar_ctl[0].w[0] == s, "T4: the sequence word holds %llu, want %u", (unsigned long long)g_bar_ctl[0].w[0], s);
        }
    }
    fclose(f);
}

/* ---- T5 a Part A variant ---------------------------------------------------------------------------------------------------------- */
static void t5(const char *dir)
{
    FILE *f = cap(dir, "t5.txt");
    static const char *names[] = { "healthy", "wrong-chk-100", "never", "dead", "spin-no-mode-in", "spin-no-mode-back" };
    unsigned c;

    for (c = 0u; c < 6u; c++) {
        reset_world(); set_bounds(); g_bar.cal = 20u;
        if (c == 1u) { g_fw[1].wrong_chk = 100u; }
        if (c == 2u) { g_fw[1].script = FW_NEVER; }
        if (c == 3u) { g_bar.dead = 1u; }
        if (c == 4u) { g_fw[1].refuse_mode = BAR_MODE_SPIN; }
        if (c == 5u) { g_fw[1].refuse_mode = BAR_MODE_MON; }
        if (c >= 4u) { bar_a_variant("rt-spin", 1u, BAR_MODE_SPIN, BAR_CMD_ECHO); } else { bar_a_variant("rt-mon", 1u, BAR_MODE_MON, BAR_CMD_ECHO); }
        {
            char sfx[32];
            snprintf(sfx, sizeof sfx, " dead=0x%X", g_bar.dead);
            fprintf(f, "T5 %s: ", names[c]);
            put_lines(f, "", sfx);
        }
        if (c == 3u) { CHECK(g_acc[1] == 0u, "T5: %lu seam accesses to the dead worker's cells (want none)", g_acc[1]); }
        if (c == 0u) {
            CHECK(g_o8_viol == 0u, "T12: T5's healthy run: %lu of %lu publishes held an acknowledgement below s - 2", g_o8_viol, g_o8_pubs);
            printf("  T12 run=t5-healthy publishes=%lu violations=%lu\n", g_o8_pubs, g_o8_viol);
        }
    }
    fclose(f);
}

/* ---- T6 smp_bar_part_a, then (T12) Part B after it ------------------------------------------------------------------------------- */
static void t6(const char *dir)
{
    FILE *f = cap(dir, "t6.txt");
    FILE *k = cap(dir, "kbar_run.txt");
    static const char *names[] = { "pmu", "no-worker", "ring", "full" };
    unsigned c, fl, ln;
    uint64_t serial = 1000u;

    for (c = 0u; c < 4u; c++) {
        reset_world();
        g_usable = (c == 1u) ? 0u : 7u;
        if (c != 2u) { register_ring(); }
        smp_bar_part_a(c == 0u ? 0 : 1);
        {
            char pfx[32];
            snprintf(pfx, sizeof pfx, "T6 %s: ", names[c]);
            put_lines(f, pfx, "");
        }
    }
    put_lines(k, "", "");
    fclose(k);
    /* T12: the Part A -> Part B sequence: sixteen fields of Part B right after the full Part A run (fields 7, 11, 12, 14 are class 1) */
    for (fl = 0u; fl < 16u; fl++) {
        for (ln = 0u; ln < 312u; ln++) { g_cyc += FW_LINE_COST[0]; serial++; smp_bar_boundary(serial, ln == 311u); }
    }
    CHECK(g_o8_viol == 0u && g_bar.fields == 16u && g_bar.dead == 0u, "T12: Part A -> Part B: %lu violations, %llu fields, dead 0x%X",
          g_o8_viol, (unsigned long long)g_bar.fields, g_bar.dead);
    printf("  T12 run=part-a-then-b publishes=%lu violations=%lu\n", g_o8_pubs, g_o8_viol);
    fclose(f);
}

/* ---- T7 smp_bar_boundary ---------------------------------------------------------------------------------------------------------- */
static void t7(const char *dir)
{
    FILE *f = cap(dir, "t7.txt");
    static const char *names[] = { "plain", "print40", "backwards", "timeout5", "after3", "calsat" };
    unsigned r, c, fl, ln;

    for (r = 0u; r < 6u; r++) {
        uint64_t serial = 1000u;
        char status[4096] = "";

        reset_world(); set_bounds();
        g_bar.b_on = 1; g_bar.mask = 7u; g_bar.dead = 0u; g_bar.cal = (r == 5u) ? 1000000000u : 25u;
        bar_window_reset();
        if (r == 4u) { for (c = 1u; c <= SMP_NSEC; c++) { g_fw[c].script = FW_AFTER; g_fw[c].kpolls = 3u; } }
        if (r == 3u) { g_fw[1].allow_max = 3u; }
        for (fl = 0u; fl < 128u; fl++) {
            const unsigned cls = (FW_SCHED[fl % 32u] == 'A') ? 0u : (FW_SCHED[fl % 32u] == 'B') ? 1u : (FW_SCHED[fl % 32u] == '1') ? 2u : 3u;
            for (ln = 0u; ln < 312u; ln++) {
                if (r == 2u && fl == 60u && ln == 0u) { serial = 500u; }
                g_cyc += FW_LINE_COST[cls];
                serial++;
                smp_bar_boundary(serial, ln == 311u);
            }
            if (r == 1u && fl == 39u) {
                g_nout = 0u; g_out[0] = '\0';
                smp_bar_status_field();
                memcpy(status, g_out, (g_nout < sizeof status - 1u) ? g_nout : sizeof status - 1u);
                status[(g_nout < sizeof status - 1u) ? g_nout : sizeof status - 1u] = '\0';
            }
        }
        for (c = 0u; c < 4u; c++) {
            fprintf(f, "T7 %s cls=%u nf=%llu sumf=%llu suml=%llu nbv=%llu xsv=%llu lag=%llu to=%llu ms=%llu rd=%llu\n", names[r], c,
                    (unsigned long long)g_bar.nf[c], (unsigned long long)g_bar.sumf[c], (unsigned long long)g_bar.suml[c],
                    (unsigned long long)g_bar.nbv[c], (unsigned long long)g_bar.xsv[c], (unsigned long long)g_bar.lag[c],
                    (unsigned long long)g_bar.to[c], (unsigned long long)g_bar.ms[c], (unsigned long long)g_bar.rd[c]);
        }
        fprintf(f, "T7 %s nls=%llu nlr=%llu dead=0x%X fields=%llu pub=%lu/%lu/%lu\n", names[r], (unsigned long long)g_bar.nls,
                (unsigned long long)g_bar.nlr, g_bar.dead, (unsigned long long)g_bar.fields, g_pub[1], g_pub[2], g_pub[3]);
        if (r == 1u) { fprintf(f, "T7 %s status=%s\n", names[r], status); }
        CHECK(g_o8_viol == 0u, "T12: T7 run %s: %lu of %lu publishes held an acknowledgement below s - 2", names[r], g_o8_viol, g_o8_pubs);
        printf("  T12 run=t7-%s publishes=%lu violations=%lu\n", names[r], g_o8_pubs, g_o8_viol);
    }
    fclose(f);
}

/* ---- T8 smp_bar_status_field ------------------------------------------------------------------------------------------------------ */
static void t8(const char *dir)
{
    FILE *f = cap(dir, "t8.txt");
    FILE *s1 = cap(dir, "status1.txt");
    unsigned c, i;

    reset_world();
    bar_window_reset();
    g_bar.b_on = 1;
    for (c = 0u; c < BAR_NCLS; c++) { g_bar.nf[c] = 62u; g_bar.suml[c] = 19344u; g_bar.sumf[c] = 19344u * (115000u + 10u * c); }
    g_bar.nbv[2] = g_bar.nbv[3] = 19344u; g_bar.xsv[2] = 19344u * 400u; g_bar.xsv[3] = 19344u * 1200u;
    g_bar.lag[2] = 1u; g_bar.lag[3] = 2u; g_bar.ms[2] = 3u; g_bar.ms[3] = 4u; g_bar.rd[2] = 19300u; g_bar.rd[3] = 58000u;
    for (i = 0u; i < 1000u; i++) {
        hist_add(&g_bar_x[0], 400u + i % 17u); hist_add(&g_bar_x[1], 1200u + i % 33u);
        hist_add(&g_bar_xd, 3u + i % 4u); hist_add(&g_bar_wt, 40u + i % 9u);
    }
    hist_add(&g_bar_x[1], 9000u);
    g_bar.nls = 100000u; g_bar.nlr = 9000u; g_bar.dead = 0u;
    g_nout = 0u; smp_bar_status_field(); fprintf(f, "%s\n", g_out); fprintf(s1, "%s\n", g_out);
    CHECK(g_bar.taint == BAR_TAINT && g_bar.nf[0] == 0u && g_bar.nls == 0u && g_bar_x[0].n == 0u, "T8: the window is not reset after the print");
    g_nout = 0u; smp_bar_status_field(); fprintf(f, "%s\n", g_out);
    g_bar.b_on = 0;
    g_nout = 0u; smp_bar_status_field(); fprintf(f, "%s\n", g_out);
    fclose(f); fclose(s1);
}

int main(int argc, char **argv)
{
    const char *dir = (argc > 1) ? argv[1] : ".";

    printf("=== R0536 host unit test T1-T8, T12 (smp_bar.c through its seams) ===\n");
    t1(); t2(); t3(); t4(dir); t5(dir); t6(dir); t7(dir); t8(dir);
    printf("  %u checks, %u failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
