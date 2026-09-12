/*
 * test_pwm_dma_chain.c - R0454 (ADR-0056) host acceptance unit, written
 * with the implementation (Manifest 5.1, 5.5). It compiles the SHIPPED
 * translation unit src/hal/rpi4/am_pwm_dma_rpi4.c (#include, the pattern of
 * R0442's test_colour_lut) and drives its part 1 - the chain logic -
 * through an am_pwm_dma_port_t that is an ADVERSARIAL SIMULATION:
 *
 *   THE MEMORY. The chain's stores land in the CPU's view (the real
 *   am_pwm_dma_store_t). The engine reads a separate simulated DRAM. A line
 *   becomes engine-visible only when it is cleaned (at a random point
 *   between the clean and the next barrier, which flushes everything) or
 *   when a random eviction takes it EARLIER (ADR-0056 D4: "a Normal-WB store
 *   can reach DRAM by eviction ahead of its clean").
 *
 *   THE ENGINE. One 32-bit word per time unit (one PWM word period: a lap of
 *   16 pairs is 32 units). It fetches every CB from the simulated DRAM at the
 *   start of every transfer - a self-linked hold included (the premise D4
 *   rests on) - and reads every source word from DRAM when it transfers it.
 *   It advances by a random number of words at EVERY port call (a control
 *   point), with occasional large jumps, so every interleaving of the
 *   producer's reads, stores, cleans and barriers with the engine's fetches
 *   is exercised - including a fetch of C_tail between the producer's
 *   CONBLK_AD read and the link's clean, and a fetch racing a hold's re-link
 *   (both are counted, and the campaign asserts each happened).
 *
 *   THE ORACLE. Every pair the engine outputs is checked: a segment CB may
 *   only output the next fresh pair (so every fresh segment plays exactly
 *   once and in order); a hold may only output the last delivered pair
 *   (D5, ADR-0046 R1); after a hold's re-link becomes visible in DRAM the
 *   engine may play at most 32 more pairs of it (D4's two-lap bound,
 *   0.58 ms). At every control point and at every visibility event, no line
 *   the engine can still reach may differ from DRAM except a tail CB's
 *   NEXTCONBK being linked to a fully published segment ("the reachability
 *   check on every store").
 *
 * Granularity, stated (7.2): the simulation interleaves at the port calls
 * and inside the source's fill, not between two adjacent plain C stores; an
 * eviction therefore exposes a line's state as of the last control point.
 * Every visibility-ordering property the protocol relies on (publish before
 * link, link after the barrier) is a relation between port calls, so this
 * granularity observes all of them; the negative controls below show the
 * checker firing on each kind of violation it guards.
 *
 * Needs an AArch64 host, as test_colour_lut does: the shipped TU's part 2
 * carries the A72's cache and timer instructions (compiled, never called).
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>

#include "am_pwm_dma_rpi4.c"

/* ------------------------------------------------------------------ */
static int g_fail;
static unsigned long g_checks;

#define CHECK(cond, ...)                                   \
    do {                                                   \
        g_checks++;                                        \
        if (!(cond)) {                                     \
            g_fail++;                                      \
            printf("  [FAIL] ");                           \
            printf(__VA_ARGS__);                           \
            printf("\n");                                  \
        }                                                  \
    } while (0)

static uint64_t g_rng = 0x9E3779B97F4A7C15ull;
static uint32_t rnd(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 7;
    g_rng ^= g_rng << 17;
    return (uint32_t)(g_rng >> 32);
}
static uint32_t rnd_below(uint32_t n)
{
    return (n == 0u) ? 0u : rnd() % n;
}

/* ---- the simulated memory ---------------------------------------- */
#define LINE     64u
#define NLINES   ((uint32_t)(sizeof(am_pwm_dma_store_t) / LINE))
#define NCBLINES AM_PWM_DMA_NCB   /* each CB is exactly one line */

static am_pwm_dma_store_t g_st;                                   /* the CPU's view */
static unsigned char g_dram[sizeof(am_pwm_dma_store_t)] __attribute__((aligned(64)));
static unsigned char g_pending[NLINES];
static uint32_t g_plist[NLINES];
static uint32_t g_npend;
static unsigned char g_reach[NLINES];
static uint32_t g_base_bus;
#define CPU ((unsigned char *)&g_st)

/* ---- the simulated engine and the configuration ------------------ */
typedef struct {
    uint32_t cp_max;       /* words advanced at a control point: 0..cp_max */
    uint32_t big_every;    /* 1-in-N chance of an extra jump (0 = never)   */
    uint32_t big_max;
    uint32_t evict_tries;  /* random lines probed for eviction per control point */
    uint32_t flush_every;  /* 1-in-N chance a pending clean completes at a control point */
    int      scan_stores;  /* the reachability check of every dirty line at every control point */
} simcfg_t;

typedef struct {
    int      active;
    int      error;
    int      loaded;
    uint32_t conblk;
    uint32_t cur_idx;
    uint32_t src, len, next;
    uint32_t buf_off, buf_end;     /* the current transfer's whole buffer (store offsets) */
    int      half;
    uint32_t half_word;
    /* no_refetch fault: the registers of the last fetch, reused */
    uint32_t last_fetch_conblk, lf_src, lf_len, lf_next;
    int      have_last;
} eng_t;

typedef struct {
    int frozen;       /* the engine does not advance (a stall) */
    int no_refetch;   /* a self-linked CB is NOT fetched again (the silicon surprise) */
    int no_dreq;      /* the CB is loaded but the DREQ never comes: no word moves */
    uint32_t load_delay;   /* words between ACTIVE and the first CB load (start latency) */
} fault_t;
static uint32_t g_load_wait;

static simcfg_t C;
static am_pwm_dma_chain_t g_ch;   /* the chain under test */
static eng_t    E;
static fault_t  F;
static uint64_t g_now;
static int      g_viol;
static unsigned long g_stale_cfetch;   /* a C CB fetched while its CPU link was not yet visible */
static unsigned long g_stale_hfetch;   /* a hold fetched while its CPU re-link was not yet visible */
static unsigned long g_arms, g_quiesces;

/* ---- the oracle ---------------------------------------------------- */
#define ENC_R(p) (0x40000000u | ((uint32_t)(p) & 0x0FFFFFFFu))
#define ENC_L(p) (0x80000000u | ((uint32_t)(p) & 0x0FFFFFFFu))
#define HINIT_R  0x11111111u
#define HINIT_L  0x22222222u

typedef struct {
    uint32_t exp;                              /* the next fresh pair */
    uint32_t last_r, last_l;
    unsigned long fresh, holds;
    int      vis_set[1u + AM_PWM_DMA_NSEG];    /* the hold's re-link is visible */
    uint32_t vis_pairs[1u + AM_PWM_DMA_NSEG];  /* its pairs played since */
    uint32_t max_vis_pairs;
    uint64_t link_time[64];                    /* visibility times of link events */
    uint32_t nlinks;
    uint64_t vis_time[1u + AM_PWM_DMA_NSEG];   /* when each hold's last re-link became visible */
    uint64_t entry_time[1u + AM_PWM_DMA_NSEG]; /* when the engine last ENTERED each hold */
} oracle_t;
static oracle_t O;
static uint32_t g_global_max_vis;

static int g_quiet;   /* expected violations (negative controls): counted, not printed */

static void viol(const char *what, uint32_t a, uint32_t b, uint32_t c)
{
    if (g_viol < 4 && !g_quiet) {
        printf("  [VIOLATION t=%llu] %s (0x%08X 0x%08X 0x%08X)\n",
               (unsigned long long)g_now, what, (unsigned)a, (unsigned)b, (unsigned)c);
    }
    g_viol++;
}

static int cb_idx_of_bus(uint32_t bus)
{
    uint32_t off;

    if (bus < g_base_bus) {
        return -1;
    }
    off = bus - g_base_bus;
    if (off >= NCBLINES * LINE || (off % LINE) != 0u) {
        return -1;
    }
    return (int)(off / LINE);
}
static int is_hold_idx(uint32_t idx)
{
    return idx == 0u || (idx >= 2u && (idx % 2u) == 0u);
}
static uint32_t hold_no(uint32_t idx)
{
    return idx / 2u;   /* H_init (0) -> 0; H_i (2+2i) -> 1+i */
}
static const am_pwm_dma_cb_t *dcb(uint32_t idx)
{
    return (const am_pwm_dma_cb_t *)(void *)(g_dram + idx * LINE);
}
static const am_pwm_dma_cb_t *ccb(uint32_t idx)
{
    return &g_st.cb[idx];
}

static void oracle_pair(uint32_t r, uint32_t l, uint32_t idx)
{
    if (!is_hold_idx(idx)) {
        if (r == ENC_R(O.exp) && l == ENC_L(O.exp)) {
            O.exp++;
            O.last_r = r;
            O.last_l = l;
            O.fresh++;
        } else {
            viol("a segment CB output a pair other than the next fresh one (skip/repeat/stale)",
                 r, l, ENC_R(O.exp));
        }
    } else {
        uint32_t hn = hold_no(idx);

        if (r == O.last_r && l == O.last_l) {
            O.holds++;
            if (O.vis_set[hn]) {
                O.vis_pairs[hn]++;
                if (O.vis_pairs[hn] > O.max_vis_pairs) {
                    O.max_vis_pairs = O.vis_pairs[hn];
                }
                if (O.vis_pairs[hn] > 2u * AM_PWM_DMA_HOLD_PAIRS) {
                    viol("D4 bound: more than two laps of a hold after its re-link became visible",
                         idx, O.vis_pairs[hn], 0u);
                }
            }
        } else {
            viol("a hold output a pair other than the last delivered one (R1 broken)",
                 r, l, O.last_r);
        }
    }
}

/* ---- reachability -------------------------------------------------- */
static void mark_buf(uint32_t src_bus, uint32_t len)
{
    uint32_t off;
    uint32_t a;

    if (src_bus < g_base_bus) {
        return;
    }
    off = src_bus - g_base_bus;
    for (a = off / LINE; a < NLINES && a * LINE < off + len; a++) {
        g_reach[a] = 1u;
    }
}

static void compute_reach(void)
{
    uint32_t start;
    uint32_t visited = 0u;

    memset(g_reach, 0, sizeof g_reach);
    if (!E.active) {
        return;
    }
    if (E.loaded) {
        uint32_t a;

        for (a = E.buf_off / LINE; a * LINE < E.buf_end; a++) {
            g_reach[a] = 1u;
        }
        start = E.next;
    } else {
        start = E.conblk;
    }
    while (start != 0u) {
        int idx = cb_idx_of_bus(start);

        if (idx < 0 || (visited & (1u << idx)) != 0u) {
            break;
        }
        visited |= 1u << idx;
        g_reach[idx] = 1u;
        mark_buf(dcb((uint32_t)idx)->source_ad, dcb((uint32_t)idx)->txfr_len);
        start = dcb((uint32_t)idx)->nextconbk;
    }
}

/* Are CB idx, its buffer, its next CB (its hold) and that hold's buffer all
 * identical in DRAM and in the CPU's view - published? */
static int published(uint32_t idx)
{
    uint32_t k;

    for (k = 0u; k < 2u; k++) {
        const am_pwm_dma_cb_t *c = ccb(idx);
        uint32_t off = c->source_ad - g_base_bus;
        int nx;

        if (memcmp(CPU + idx * LINE, g_dram + idx * LINE, LINE) != 0) {
            return 0;
        }
        if (off + c->txfr_len > sizeof g_st
                || memcmp(CPU + off, g_dram + off, c->txfr_len) != 0) {
            return 0;
        }
        nx = cb_idx_of_bus(c->nextconbk);
        if (nx < 0 || (uint32_t)nx == idx) {
            break;
        }
        idx = (uint32_t)nx;
    }
    return 1;
}

/* A difference between the CPU's line and DRAM's that the engine may
 * observe: allowed only on an unreachable line, or as a tail CB's NEXTCONBK
 * linked to a fully published segment CB. */
static void judge_line(uint32_t line, const char *when)
{
    const unsigned char *c = CPU + line * LINE;
    const unsigned char *d = g_dram + line * LINE;

    if (!g_reach[line] || memcmp(c, d, LINE) == 0) {
        return;
    }
    if (line < NCBLINES) {
        const am_pwm_dma_cb_t *nc = ccb(line);
        const am_pwm_dma_cb_t *oc = dcb(line);
        int t = cb_idx_of_bus(nc->nextconbk);

        if (nc->ti != oc->ti || nc->source_ad != oc->source_ad
                || nc->dest_ad != oc->dest_ad || nc->txfr_len != oc->txfr_len
                || nc->word4 != oc->word4 || nc->word6 != oc->word6
                || nc->word7 != oc->word7
                || memcmp(c + 32, d + 32, 32) != 0) {
            viol(when, line, 1u, 0u);
            return;
        }
        if (t < 0 || is_hold_idx((uint32_t)t) || !published((uint32_t)t)) {
            viol(when, line, 2u, nc->nextconbk);
        }
    } else {
        viol(when, line, 3u, 0u);
    }
}

static void make_visible(uint32_t line)
{
    unsigned char *c = CPU + line * LINE;
    unsigned char *d = g_dram + line * LINE;

    g_pending[line] = 0u;
    if (memcmp(c, d, LINE) == 0) {
        return;
    }
    compute_reach();
    judge_line(line, "a line the engine can reach became visible changed (not a publish-complete link)");
    if (line < NCBLINES) {
        const am_pwm_dma_cb_t *nc = ccb(line);
        const am_pwm_dma_cb_t *oc = dcb(line);

        if (nc->nextconbk != oc->nextconbk) {
            int t = cb_idx_of_bus(nc->nextconbk);

            if (t >= 0 && !is_hold_idx((uint32_t)t)) {
                /* A LINK event: the target must already be published. */
                if (!published((uint32_t)t)) {
                    viol("a link became visible before its segment was published",
                         line, (uint32_t)t, 0u);
                }
                if (O.nlinks < 64u) {
                    O.link_time[O.nlinks++] = g_now;
                }
                if (is_hold_idx(line)) {
                    O.vis_set[hold_no(line)] = 1;
                    O.vis_pairs[hold_no(line)] = 0u;
                    O.vis_time[hold_no(line)] = g_now;
                }
            } else if (is_hold_idx(line)) {
                O.vis_set[hold_no(line)] = 0;   /* the hold is self-linked again (refilled) */
            }
        }
    }
    memcpy(d, c, LINE);
}

static void flush_all(void)
{
    uint32_t i;

    for (i = 0u; i < g_npend; i++) {
        if (g_pending[g_plist[i]]) {
            make_visible(g_plist[i]);
        }
    }
    g_npend = 0u;
}

/* ---- the engine ---------------------------------------------------- */
static void eng_fetch(void)
{
    int idx;

    if (E.conblk == 0u) {
        E.active = 0;
        E.loaded = 0;
        return;
    }
    idx = cb_idx_of_bus(E.conblk);
    if (idx < 0) {
        viol("the engine fetched a CB address outside the chain", E.conblk, 0u, 0u);
        E.active = 0;
        return;
    }
    if (F.no_refetch && E.have_last && E.last_fetch_conblk == E.conblk
            && E.lf_next == E.conblk) {
        E.src = E.lf_src;           /* the premise broken: registers reused */
        E.len = E.lf_len;
        E.next = E.lf_next;
    } else {
        const am_pwm_dma_cb_t *c = dcb((uint32_t)idx);

        if (c->nextconbk != ccb((uint32_t)idx)->nextconbk) {
            if (is_hold_idx((uint32_t)idx)) {
                g_stale_hfetch++;
            } else {
                g_stale_cfetch++;
            }
        }
        if (c->ti != AM_PWM_DMA_TI || c->dest_ad != AM_PWM_DMA_FIF1_BUS
                || c->txfr_len == 0u || (c->txfr_len % 8u) != 0u
                || c->source_ad < g_base_bus
                || c->source_ad - g_base_bus + c->txfr_len > sizeof g_st
                || c->word4 != 0u || c->word6 != 0u || c->word7 != 0u
                || (c->nextconbk != 0u && cb_idx_of_bus(c->nextconbk) < 0)) {
            viol("the engine fetched a malformed CB", (uint32_t)idx, c->ti, c->txfr_len);
            E.active = 0;
            return;
        }
        E.src = c->source_ad;
        E.len = c->txfr_len;
        E.next = c->nextconbk;
    }
    if (is_hold_idx((uint32_t)idx) && !(E.have_last && E.cur_idx == (uint32_t)idx)) {
        O.entry_time[hold_no((uint32_t)idx)] = g_now;   /* entered from another CB */
    }
    E.cur_idx = (uint32_t)idx;
    E.loaded = 1;
    E.buf_off = E.src - g_base_bus;
    E.buf_end = E.buf_off + E.len;
    E.last_fetch_conblk = E.conblk;
    E.lf_src = E.src;
    E.lf_len = E.len;
    E.lf_next = E.next;
    E.have_last = 1;
}

static void eng_word(void)
{
    uint32_t w;

    if (!E.active || E.error || F.frozen) {
        return;
    }
    if (!E.loaded) {
        if (g_load_wait < F.load_delay) {
            g_load_wait++;   /* TXFR_LEN still reads its reset value 0 */
            return;
        }
        eng_fetch();
        if (!E.active) {
            return;
        }
    }
    if (F.no_dreq) {
        return;   /* loaded (TXFR_LEN reads the CB's length) and waiting, for ever */
    }
    memcpy(&w, g_dram + (E.src - g_base_bus), 4u);
    E.src += 4u;
    E.len -= 4u;
    if (!E.half) {
        E.half = 1;
        E.half_word = w;
    } else {
        E.half = 0;
        oracle_pair(E.half_word, w, E.cur_idx);
    }
    if (E.len == 0u) {
        E.conblk = E.next;
        E.loaded = 0;
        if (E.conblk == 0u) {
            E.active = 0;
            return;
        }
        eng_fetch();   /* every CB is fetched at the start of its transfer */
    }
}

static void advance(uint32_t words)
{
    while (words-- > 0u) {
        g_now++;
        eng_word();
    }
}

/* A control point: the engine runs, pending cleans complete at random,
 * random lines are evicted, and every dirty reachable line is judged. */
static void cp(void)
{
    uint32_t n = rnd_below(C.cp_max + 1u);
    uint32_t i;

    if (C.big_every != 0u && rnd_below(C.big_every) == 0u) {
        n += rnd_below(C.big_max + 1u);
    }
    advance(n);
    if (C.flush_every != 0u) {
        for (i = 0u; i < g_npend; i++) {
            uint32_t l = g_plist[i];

            if (g_pending[l] && rnd_below(C.flush_every) == 0u) {
                make_visible(l);
            }
        }
    }
    for (i = 0u; i < C.evict_tries; i++) {
        uint32_t l = rnd_below(NLINES);

        if (memcmp(CPU + l * LINE, g_dram + l * LINE, LINE) != 0) {
            make_visible(l);
        }
    }
    /* D4 step 2, "link in BOTH places the engine may load from": in the CPU's
     * view, a segment's hold is never linked onward unless its segment CB
     * carries the same link (the two stores are adjacent, so no control point
     * can fall between them). A producer that linked only H_tail would put a
     * full hold lap between every two segments: R1-correct, and audible. */
    for (i = 0u; i < g_ch.nseg; i++) {
        const am_pwm_dma_cb_t *hc = ccb(AM_PWM_DMA_CB_H(i));
        uint32_t self = AM_PWM_DMA_BUS(&g_st.cb[AM_PWM_DMA_CB_H(i)]);

        if (g_ch.seq[i] != 0u && hc->nextconbk != self
                && ccb(AM_PWM_DMA_CB_C(i))->nextconbk != hc->nextconbk) {
            viol("a hold linked onward while its segment CB is not (D4: both places)", i,
                 hc->nextconbk, ccb(AM_PWM_DMA_CB_C(i))->nextconbk);
        }
    }
    if (C.scan_stores) {
        compute_reach();
        for (i = 0u; i < NLINES; i++) {
            if (g_reach[i]) {
                judge_line(i, "a store to a line the engine can reach (before any clean)");
            }
        }
    }
}

/* ---- the port ------------------------------------------------------ */
static unsigned long g_conblk_reads;
static uint32_t sp_conblk(void *ctx) { (void)ctx; cp(); g_conblk_reads++; return E.conblk; }
static uint32_t sp_txfr(void *ctx) { (void)ctx; cp(); return E.loaded ? E.len : 0u; }
static uint32_t sp_cs(void *ctx)
{
    (void)ctx;
    cp();
    return (E.active ? AM_PWM_DMA_CS_ACTIVE : 0u) | (E.error ? AM_PWM_DMA_CS_ERROR : 0u);
}
static uint64_t sp_now(void *ctx) { (void)ctx; cp(); return g_now; }
static void sp_clean(void *ctx, const void *p, uint32_t bytes)
{
    uint32_t off = (uint32_t)((const unsigned char *)p - CPU);
    uint32_t a;

    (void)ctx;
    cp();
    for (a = off / LINE; a * LINE < off + bytes && a < NLINES; a++) {
        if (!g_pending[a]) {
            g_pending[a] = 1u;
            g_plist[g_npend++] = a;
        }
    }
}
static void sp_barrier(void *ctx) { (void)ctx; cp(); flush_all(); }
static void sp_arm(void *ctx, uint32_t cb)
{
    (void)ctx;
    cp();
    memset(&E, 0, sizeof E);
    E.conblk = cb;
    E.active = 1;
    g_load_wait = 0u;
    g_arms++;
}
static int g_rearm_on_quiesce;   /* T11 arm-alone: the oracle restarts where the engine stops */
static void oracle_rearm(void);
static void sp_quiesce(void *ctx)
{
    (void)ctx;
    cp();
    E.active = 0;
    E.loaded = 0;
    E.conblk = 0u;
    E.half = 0;
    g_quiesces++;
    if (g_rearm_on_quiesce) {
        g_rearm_on_quiesce = 0;
        oracle_rearm();
    }
}
static const am_pwm_dma_port_t g_port = {
    sp_conblk, sp_txfr, sp_cs, sp_now, sp_clean, sp_barrier, sp_arm, sp_quiesce, NULL
};

/* ---- the source ---------------------------------------------------- */
typedef struct {
    uint32_t next_pair;
    uint32_t avail;
    int      prefill;
    uint32_t fill_advance;   /* T5c: words the engine runs inside one fill (deterministic) */
} tsrc_t;
static tsrc_t TS;

static int ts_prefill_ready(void *ctx) { (void)ctx; return TS.prefill; }
static int ts_can_fill(void *ctx, uint32_t n) { (void)ctx; return TS.avail >= n; }
static void ts_fill(void *ctx, uint32_t *w, uint32_t n)
{
    uint32_t i;

    (void)ctx;
    for (i = 0u; i < n; i++) {
        w[2u * i] = ENC_R(TS.next_pair);
        w[2u * i + 1u] = ENC_L(TS.next_pair);
        TS.next_pair++;
        if (i == n / 2u) {
            cp();   /* the resampler takes time: the engine runs meanwhile */
        }
    }
    TS.avail -= n;
    advance(TS.fill_advance);
    cp();
}
static const am_pwm_dma_source_t g_src = { ts_prefill_ready, ts_can_fill, ts_fill, NULL };

/* ---- the harness --------------------------------------------------- */
#define LAP_TICKS 32u    /* 16 pairs = 32 words */
#define MS_TICKS  111u   /* 110,883 words/s at 55,441.5 pairs/s */

static void setup(uint32_t nseg, uint32_t spairs, const simcfg_t *cfg)
{
    memset(&g_st, 0, sizeof g_st);
    memset(g_dram, 0, sizeof g_dram);
    memset(g_pending, 0, sizeof g_pending);
    g_npend = 0u;
    memset(&E, 0, sizeof E);
    memset(&F, 0, sizeof F);
    memset(&O, 0, sizeof O);
    O.last_r = HINIT_R;
    O.last_l = HINIT_L;
    memset(&TS, 0, sizeof TS);
    g_now = 0u;
    C = *cfg;
    g_viol = 0;
    g_arms = 0u;
    g_quiesces = 0u;
    am_pwm_dma_chain_bind(&g_ch, &g_st, &g_port, nseg, spairs,
                          LAP_TICKS, MS_TICKS, HINIT_R, HINIT_L);
}

static void produce_call(void)
{
    uint64_t now = sp_now(NULL);   /* the producer's one timer read */

    am_pwm_dma_service(&g_ch, &g_src, now);
}

/* After a re-arm the oracle restarts: H_init's pair, and the fresh stream
 * resumes at the source's next pair (the unplayed queue is discarded). */
static void oracle_rearm(void)
{
    memset(O.vis_set, 0, sizeof O.vis_set);
    O.last_r = HINIT_R;
    O.last_l = HINIT_L;
    O.exp = TS.next_pair;
}

static const simcfg_t CFG_CALM   = { 1u, 0u, 0u, 1u, 3u, 1 };
static const simcfg_t CFG_WILD   = { 6u, 40u, 200u, 3u, 4u, 1 };

/* ---- T1: the static layout and D1's TI ----------------------------- */
static void t_static(void)
{
    uint32_t i;

    printf("T1 static: TI, CB layout, alignment, H_init self-linked at arming\n");
    CHECK(AM_PWM_DMA_TI == 0x00010148u, "TI = 0x%08X, want 0x00010148", (unsigned)AM_PWM_DMA_TI);
    CHECK((AM_PWM_DMA_TI & AM_PWM_DMA_TI_LITE_RESERVED) == 0u,
          "TI sets a Lite-reserved bit (Table 47)");
    CHECK(sizeof(am_pwm_dma_cb_t) == 64u, "a CB is %u bytes, want 64 (one line)",
          (unsigned)sizeof(am_pwm_dma_cb_t));
    CHECK(offsetof(am_pwm_dma_cb_t, nextconbk) == 20u, "NEXTCONBK is not word 5");
    CHECK(((uintptr_t)&g_st % 64u) == 0u, "the store is not 64-byte aligned");
    for (i = 0u; i < AM_PWM_DMA_NSEG; i++) {
        CHECK(((uintptr_t)g_st.seg[i] % 64u) == 0u, "segment %u not 64-aligned", (unsigned)i);
    }
    for (i = 0u; i < 1u + AM_PWM_DMA_NSEG; i++) {
        CHECK(((uintptr_t)g_st.hold[i] % 64u) == 0u, "hold %u not 64-aligned", (unsigned)i);
    }
    CHECK(sizeof(am_pwm_dma_store_t) < 20u * 1024u, "the store is %u bytes (D2: about 18 KiB)",
          (unsigned)sizeof(am_pwm_dma_store_t));

    setup(AM_PWM_DMA_NSEG, AM_PWM_DMA_SEG_PAIRS, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm failed (reason %d)", g_ch.reason);
    {
        const am_pwm_dma_cb_t *h = dcb(AM_PWM_DMA_CB_HINIT);
        uint32_t self = AM_PWM_DMA_BUS(&g_st.cb[AM_PWM_DMA_CB_HINIT]);

        CHECK(h->nextconbk == self && ccb(0)->nextconbk == self,
              "H_init is not self-linked at arming (DRAM 0x%08X, CPU 0x%08X, self 0x%08X)",
              (unsigned)h->nextconbk, (unsigned)ccb(0)->nextconbk, (unsigned)self);
        CHECK(h->txfr_len == 128u && h->dest_ad == 0x7E20C818u && h->ti == AM_PWM_DMA_TI
              && h->word4 == 0u && h->word6 == 0u && h->word7 == 0u,
              "H_init's words are not D1's");
        for (i = 0u; i < AM_PWM_DMA_NSEG; i++) {
            const am_pwm_dma_cb_t *c = dcb(AM_PWM_DMA_CB_C(i));
            const am_pwm_dma_cb_t *hh = dcb(AM_PWM_DMA_CB_H(i));

            CHECK(c->nextconbk == AM_PWM_DMA_BUS(&g_st.cb[AM_PWM_DMA_CB_H(i)])
                  && hh->nextconbk == AM_PWM_DMA_BUS(&g_st.cb[AM_PWM_DMA_CB_H(i)])
                  && c->txfr_len == 2048u && hh->txfr_len == 128u,
                  "C_%u/H_%u are not C->H, H->H with 2048/128 bytes", (unsigned)i, (unsigned)i);
        }
        CHECK(g_st.hold[0][0] == HINIT_R && g_st.hold[0][31] == HINIT_L,
              "h_init does not hold the arming pair");
    }
    CHECK(g_ch.pacing == 1 && g_ch.state == AM_PWM_DMA_PREFILL,
          "after arming: pacing=%d state=%d", g_ch.pacing, g_ch.state);
}

/* ---- T2: the prefill ------------------------------------------------ */
static void t_prefill(void)
{
    uint32_t i;
    uint32_t appends_before;

    printf("T2 the prefill: no link before TARGET_FILL, then N-1 at once, re-fetch self-test\n");
    setup(AM_PWM_DMA_NSEG, AM_PWM_DMA_SEG_PAIRS, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 100000u;   /* plenty in the ring, but not yet at the threshold */
    for (i = 0u; i < 400u; i++) {
        advance(rnd_below(12u));
        produce_call();
    }
    CHECK(g_ch.cnt.appends == 0u && g_ch.state == AM_PWM_DMA_PREFILL,
          "a link was made before prefill_ready (appends %u)", (unsigned)g_ch.cnt.appends);
    CHECK(O.fresh == 0u && O.holds > 100u, "before the prefill the engine must play H_init only");
    CHECK(g_ch.cnt.hold_episodes == 1u, "H_init self-linked is one hold episode (got %u)",
          (unsigned)g_ch.cnt.hold_episodes);
    TS.prefill = 1;
    appends_before = g_ch.cnt.appends;
    produce_call();
    CHECK(g_ch.cnt.appends - appends_before == AM_PWM_DMA_NSEG - 1u,
          "the prefill call appended %u segments, want N-1 = 7",
          (unsigned)(g_ch.cnt.appends - appends_before));
    CHECK(g_ch.refetch == 1 && g_ch.state == AM_PWM_DMA_RUNNING,
          "re-fetch self-test: %d, state %d", g_ch.refetch, g_ch.state);
    CHECK(g_ch.cnt.late_links == 1u, "the first link (from H_init, the engine in it) is late: %u",
          (unsigned)g_ch.cnt.late_links);
    for (i = 0u; i < 3000u; i++) {
        advance(rnd_below(12u));
        TS.avail += 3u;
        produce_call();
    }
    TS.avail = 0u;
    for (i = 0u; i < 400u; i++) {
        advance(50u);
        produce_call();
    }
    CHECK(g_viol == 0, "%d protocol violation(s)", g_viol);
    CHECK(O.exp == TS.next_pair, "played %u of %u appended pairs", (unsigned)O.exp,
          (unsigned)TS.next_pair);
    CHECK(g_ch.state == AM_PWM_DMA_RUNNING && g_ch.cnt.stalls == 0u && g_ch.cnt.errors == 0u,
          "a false trip: state %d reason %s", g_ch.state, am_pwm_dma_reason_name(g_ch.reason));
}

/* Arm, prefill N-1 segments, then let the engine run dry into the tail hold. */
static void start_and_starve(uint32_t nseg, uint32_t spairs)
{
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = (nseg - 1u) * spairs;
    TS.prefill = 1;
    produce_call();
    advance(2u * spairs * nseg + 4u * LAP_TICKS);
    produce_call();   /* observes the starvation hold */
}

/* ---- T3: two appends inside one hold lap ---------------------------- */
static void t_two_in_one_lap(void)
{
    simcfg_t cfg = { 1u, 0u, 0u, 1u, 2u, 1 };
    uint32_t n0;
    uint64_t t0;

    printf("T3 two appends inside one hold lap\n");
    setup(AM_PWM_DMA_NSEG, 4u, &cfg);
    start_and_starve(AM_PWM_DMA_NSEG, 4u);
    CHECK(g_ch.cnt.hold_episodes >= 2u, "no starvation hold seen (episodes %u)",
          (unsigned)g_ch.cnt.hold_episodes);
    n0 = O.nlinks;
    t0 = g_now;
    TS.avail = 2u * 4u;
    produce_call();
    CHECK(O.nlinks - n0 >= 3u, "expected the two appends' links to become visible (%u)",
          (unsigned)(O.nlinks - n0));
    CHECK(g_now - t0 < LAP_TICKS, "the two appends took %llu words, not inside one lap (32)",
          (unsigned long long)(g_now - t0));
    advance(400u);
    produce_call();
    CHECK(g_viol == 0, "%d protocol violation(s)", g_viol);
    CHECK(O.exp == TS.next_pair, "played %u of %u", (unsigned)O.exp, (unsigned)TS.next_pair);
    CHECK(O.max_vis_pairs <= 32u, "D4 bound: %u pairs after a re-link", (unsigned)O.max_vis_pairs);
    CHECK(g_ch.cnt.late_links >= 2u, "the recovery append is a late link (%u)",
          (unsigned)g_ch.cnt.late_links);
}

/* ---- T4: a refill batch longer than one lap -------------------------- */
static void t_long_batch(void)
{
    simcfg_t cfg = { 6u, 0u, 0u, 2u, 3u, 1 };
    uint64_t t0;
    uint32_t a0;

    printf("T4 a refill batch longer than one lap\n");
    setup(AM_PWM_DMA_NSEG, 4u, &cfg);
    start_and_starve(AM_PWM_DMA_NSEG, 4u);
    t0 = g_now;
    a0 = g_ch.cnt.appends;
    TS.avail = (AM_PWM_DMA_NSEG - 1u) * 4u;
    produce_call();
    CHECK(g_ch.cnt.appends - a0 == AM_PWM_DMA_NSEG - 1u, "the batch appended %u",
          (unsigned)(g_ch.cnt.appends - a0));
    CHECK(g_now - t0 > LAP_TICKS, "the batch lasted %llu words, not longer than a lap",
          (unsigned long long)(g_now - t0));
    advance(600u);
    produce_call();
    CHECK(g_viol == 0, "%d protocol violation(s)", g_viol);
    CHECK(O.exp == TS.next_pair, "played %u of %u", (unsigned)O.exp, (unsigned)TS.next_pair);
    CHECK(O.max_vis_pairs <= 32u, "D4 bound: %u", (unsigned)O.max_vis_pairs);
    CHECK(g_ch.state == AM_PWM_DMA_RUNNING, "a false trip: %s", am_pwm_dma_reason_name(g_ch.reason));
}

/* ---- T5/T6: the randomised campaign ----------------------------------- */
static unsigned long g_q_probes, g_q_retry_seen;

/*
 * ADR-0056 A1 (RATIFIED 2026-09-11): watchdog rule 1 is timed from the first
 * sighting of the re-linked hold, not from the link's dsb. Counted from the
 * link, the ratified rule tripped on D4's own legitimate late-entry paths
 * (docs/gate3_notes.md F2: 18 trips in T5, one in T5c with D8 clean). Under
 * A1 NO trip is acceptable on a healthy schedule: every trip in T5, T5b,
 * T5c and T11 is a failure.
 */

static void probe_queue(void)
{
    uint32_t before = TS.next_pair - O.exp;
    unsigned long r0 = g_conblk_reads;
    uint32_t q = am_pwm_dma_queued_pairs(&g_ch);
    uint32_t after = TS.next_pair - O.exp;

    g_q_probes++;
    if (g_conblk_reads - r0 > 2u) {
        g_q_retry_seen++;   /* a boundary crossed between the two CONBLK_AD reads */
    }
    /* The read is taken at some instant between; mid-pair TXFR_LEN/8
     * floors one pair. A crossed boundary counted twice or not at all would
     * be off by a whole segment. */
    if (!(q + 1u >= after && q <= before)) {
        viol("D6: the queue read is outside [truth_after-1, truth_before]", q, after, before);
    }
}

static int random_run(uint32_t nseg, uint32_t spairs, uint32_t calls, const simcfg_t *cfg,
                      int reinit_midway)
{
    uint32_t i;

    setup(nseg, spairs, cfg);
    if (am_pwm_dma_chain_arm(&g_ch) != 0) {
        CHECK(0, "arm failed");
        return 1;
    }
    for (i = 0u; i < calls; i++) {
        uint32_t r = rnd_below(1000u);
        uint32_t gap;

        if (r < 3u) {
            gap = 200u + rnd_below(4200u);    /* up to ~40 ms: beyond the protected interval */
        } else if (r < 30u) {
            gap = 40u + rnd_below(400u);      /* 0.4-4 ms: > rule 2's 2 ms included */
        } else {
            gap = rnd_below(12u);             /* the DRAIN_EVERY cadence (~45 us = 5 words) */
        }
        advance(gap);
        /* production at the output rate, with droughts and bursts */
        if (rnd_below(500u) == 0u) {
            TS.avail += 2u * nseg * spairs;
        } else if (rnd_below(300u) != 0u) {
            TS.avail += (gap + rnd_below(3u)) / 2u;
        }
        if (!TS.prefill && TS.avail >= (nseg - 1u) * spairs) {
            TS.prefill = 1;
        }
        produce_call();
        if (g_ch.state == AM_PWM_DMA_FAILED) {
            CHECK(0, "a false trip in a legitimate run (N=%u S=%u): %s word 0x%08X",
                  (unsigned)nseg, (unsigned)spairs, am_pwm_dma_reason_name(g_ch.reason),
                  (unsigned)g_ch.reason_word);
            return 1;
        }
        if (spairs >= 16u && rnd_below(40u) == 0u) {
            /* The D6 read against the truth. Probed at a calm cadence: in
             * the simulation one port read may advance the engine several
             * words, which for 8-word segments would cross a boundary at
             * nearly every read - an artefact of the slow simulated read,
             * not a behaviour (on the board three reads take under 1 us,
             * against 4.6 ms segments and 0.29 ms laps). */
            simcfg_t keep = C;

            C.cp_max = 1u;
            C.big_every = 0u;
            probe_queue();
            C = keep;
        }
        if (reinit_midway && i == calls / 2u) {
            /* T11: re-init while live - the audio driver's order: stop,
             * (step 4 is the PWM's), arm. reinit_midway == 2: arm alone,
             * whose own first step must stop the live engine. */
            if (reinit_midway == 1) {
                am_pwm_dma_chain_stop(&g_ch);
                CHECK(!E.active, "the engine is still active after the stop");
                oracle_rearm();   /* before the arm: H_init plays during its self-test */
            } else {
                g_rearm_on_quiesce = 1;   /* the arm's own stop re-arms the oracle */
            }
            if (am_pwm_dma_chain_arm(&g_ch) != 0) {
                CHECK(0, "re-arm failed: %s", am_pwm_dma_reason_name(g_ch.reason));
                return 1;
            }
            CHECK(g_rearm_on_quiesce == 0, "arm did not stop the live engine before rewriting");
            g_rearm_on_quiesce = 0;
            TS.prefill = 0;
        }
        if (g_viol != 0) {
            break;
        }
    }
    TS.avail = 0u;
    for (i = 0u; i < 200u && g_viol == 0; i++) {
        advance(2u * spairs + 20u);
        produce_call();
    }
    if (O.max_vis_pairs > g_global_max_vis) {
        g_global_max_vis = O.max_vis_pairs;
    }
    CHECK(g_viol == 0, "N=%u S=%u: %d protocol violation(s)", (unsigned)nseg, (unsigned)spairs, g_viol);
    CHECK(O.exp == TS.next_pair, "N=%u S=%u: played %u of %u appended pairs (exactly once, in order)",
          (unsigned)nseg, (unsigned)spairs, (unsigned)O.exp, (unsigned)TS.next_pair);
    CHECK(O.max_vis_pairs <= 32u, "N=%u S=%u: D4 bound %u pairs", (unsigned)nseg, (unsigned)spairs,
          (unsigned)O.max_vis_pairs);
    return (g_viol != 0 || O.exp != TS.next_pair) ? 1 : 0;
}

static void t_campaign(void)
{
    static const uint32_t ns[] = { 2u, 3u, 8u };
    static const uint32_t ss[] = { 1u, 4u, 16u, 256u };
    uint32_t a;
    uint32_t b;
    uint32_t seed;
    uint32_t runs = 0u;
    uint32_t bad = 0u;
    unsigned long appends = 0u;
    unsigned long late = 0u;
    unsigned long episodes = 0u;
    unsigned long fresh = 0u;

    printf("T5 randomised campaign: N in {2,3,8} x S in {1,4,16,256}, calm and wild interleavings\n");
    g_stale_cfetch = 0u;
    g_stale_hfetch = 0u;
    for (a = 0u; a < 3u; a++) {
        for (b = 0u; b < 4u; b++) {
            uint32_t nseeds = (ss[b] == 256u) ? 6u : 25u;

            for (seed = 0u; seed < nseeds; seed++) {
                g_rng = 0xA5A5A5A5DEADBEEFull ^ ((uint64_t)(a * 97u + b * 13u + seed) << 20);
                bad += (uint32_t)random_run(ns[a], ss[b], (ss[b] == 256u) ? 12000u : 4000u,
                                            (seed & 1u) ? &CFG_WILD : &CFG_CALM, 0);
                runs++;
                appends += g_ch.cnt.appends;
                late += g_ch.cnt.late_links;
                episodes += g_ch.cnt.hold_episodes;
                fresh += O.fresh;
            }
        }
    }
    printf("  %u runs, %u failing; %lu segments appended, %lu fresh pairs played exactly once in order\n",
           (unsigned)runs, (unsigned)bad, appends, fresh);
    printf("  starvation holds %lu, late links %lu; max hold pairs after a visible re-link %u (bound 32)\n",
           episodes, late, (unsigned)g_global_max_vis);
    printf("  races exercised: C_tail fetched with its link not yet visible %lu x; a hold fetched racing its re-link %lu x\n",
           g_stale_cfetch, g_stale_hfetch);
    printf("  D6 queue reads probed: %lu (a boundary crossed mid-read and retried: %lu)\n",
           g_q_probes, g_q_retry_seen);
    CHECK(g_q_probes > 100u && g_q_retry_seen > 0u, "D6's retry path was never exercised");
    CHECK(bad == 0u, "%u failing runs", (unsigned)bad);
    CHECK(g_stale_cfetch > 0u, "the C_tail fetch race was never exercised");
    CHECK(g_stale_hfetch > 0u, "the hold re-link race was never exercised");
    CHECK(late > 0u && episodes > 0u, "no starvation was exercised");
    CHECK(g_global_max_vis <= 32u, "D4 bound exceeded: %u", (unsigned)g_global_max_vis);
}

/*
 * T5b - THE REGIME D8 REQUIRES: every producer call finds at least one fresh
 * segment queued (D8.4, min_fresh_segments >= 1): waits up to 80 % of the
 * protected interval less one segment - (N-2) x S pairs; 22 ms at S = 256,
 * against the 27.7 ms interval - with production keeping up. No
 * starvation hold, and the whole-queue read within one pair of the truth.
 * At queue depth 1 the engine can cross into C_tail between the producer's
 * one CONBLK_AD read and the link's visibility (not a late link by D8's
 * definition), play all of C_tail and enter the re-linked H_tail more than
 * three laps after the link: the ratified rule 1 tripped there (F2). Under
 * ADR-0056 A1 no trip is acceptable: any trip fails.
 */
static void t_compliant(void)
{
    static const uint32_t ss[] = { 64u, 256u };
    uint32_t b;
    uint32_t seed;
    uint32_t bad = 0u;
    unsigned long appends = 0u;
    uint32_t minfresh = 0xFFFFFFFFu;

    printf("T5b the D8 regime (min_fresh >= 1): N=8, S in {64, 256}, waits up to 80%% of (N-2) x S pairs\n");
    for (b = 0u; b < 2u; b++) {
        for (seed = 0u; seed < 12u; seed++) {
            simcfg_t cfg = { 3u, 0u, 0u, 3u, 3u, 1 };
            uint32_t i;
            uint32_t s = ss[b];
            uint64_t t_prev;

            g_rng = 0x7777777711111111ull ^ ((uint64_t)(b * 31u + seed) << 22);
            setup(AM_PWM_DMA_NSEG, s, &cfg);
            CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
            TS.avail = 7u * s;
            TS.prefill = 1;
            produce_call();
            am_pwm_dma_counters_reset(&g_ch);   /* the prime: after the prefill */
            t_prev = g_now;
            for (i = 0u; i < 20000u; i++) {
                uint32_t gmax = ((AM_PWM_DMA_NSEG - 2u) * 2u * s * 4u) / 5u;   /* words */
                uint32_t gap = (rnd_below(400u) == 0u) ? gmax / 4u + rnd_below(gmax - gmax / 4u)
                                                       : rnd_below(12u);
                advance(gap);
                /* The ring keeps ahead of the engine: production follows the
                 * ELAPSED time - the engine also runs during every control
                 * point - plus a small surplus, so the ring is never short. */
                TS.avail += (uint32_t)((g_now - t_prev) / 2u) + 2u;
                t_prev = g_now;
                produce_call();
                if (g_ch.state == AM_PWM_DMA_FAILED || g_viol != 0) {
                    break;
                }
                if (rnd_below(60u) == 0u) {
                    simcfg_t keep = C;

                    C.cp_max = 1u;
                    probe_queue();
                    C = keep;
                }
            }
            appends += g_ch.cnt.appends;
            if (g_ch.cnt.min_fresh < minfresh) {
                minfresh = g_ch.cnt.min_fresh;
            }
            if (g_ch.state != AM_PWM_DMA_RUNNING || g_viol != 0
                    || g_ch.cnt.hold_episodes != 0u || g_ch.cnt.min_fresh < 1u) {
                bad++;
                CHECK(0, "S=%u seed %u: state %d (%s) viol %d late %u episodes %u min_fresh %u",
                      (unsigned)s, (unsigned)seed, g_ch.state, am_pwm_dma_reason_name(g_ch.reason),
                      g_viol, (unsigned)g_ch.cnt.late_links, (unsigned)g_ch.cnt.hold_episodes,
                      (unsigned)g_ch.cnt.min_fresh);
            }
        }
    }
    printf("  24 runs, %lu appends; runs that completed: min_fresh_segments >= %u, no starvation hold\n",
           appends, (unsigned)minfresh);
    CHECK(bad == 0u, "%u failing compliant runs", (unsigned)bad);
}

/*
 * T5c - THE CONFLICT'S SECOND PATH, DETERMINISTIC. N = 8, S = 64. The engine
 * is left in C_5 with four words to go and only C_6 queued (depth 1). One
 * call with one segment in the ring: its CONBLK_AD read sees C_5 (so the
 * append is NOT a late link, and min_fresh is 1), and during the fill the
 * engine crosses into C_6 - fetching it with NEXTCONBK = H_6 - before the
 * link C_6/H_6 -> C_7 is made. The engine then plays all of C_6 (122 words)
 * and enters the re-linked H_6, legitimately (D4's second case). Calls every
 * 8 words. The ratified rule 1 tripped there with D8's counters clean (F2);
 * under ADR-0056 A1 the sighting of H_6 comes more than three laps after its
 * link and the engine leaves within two laps of it: no trip.
 */
static void t_conflict_path2(void)
{
    uint32_t i;
    simcfg_t cfg = { 0u, 0u, 0u, 0u, 0u, 1 };

    printf("T5c the conflict's second path, deterministic (depth 1, not a late link)\n");
    setup(AM_PWM_DMA_NSEG, 64u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 7u * 64u;
    TS.prefill = 1;
    produce_call();
    am_pwm_dma_counters_reset(&g_ch);   /* the prime */
    C = cfg;
    for (i = 0u; i < 5000u && !(E.cur_idx == AM_PWM_DMA_CB_C(5) && E.len == 16u); i++) {
        advance(1u);
    }
    CHECK(E.cur_idx == AM_PWM_DMA_CB_C(5) && E.len == 16u, "could not park the engine in C_5");
    TS.avail = 64u;
    TS.fill_advance = 10u;
    produce_call();
    TS.fill_advance = 0u;
    CHECK(g_ch.cnt.appends == 1u && g_ch.cnt.late_links == 0u && g_ch.cnt.min_fresh == 1u,
          "the scenario: appends %u late %u min_fresh %u", (unsigned)g_ch.cnt.appends,
          (unsigned)g_ch.cnt.late_links, (unsigned)g_ch.cnt.min_fresh);
    CHECK(E.cur_idx == AM_PWM_DMA_CB_C(6) && g_stale_cfetch > 0u,
          "the engine did not cross into C_6 ahead of the link");
    for (i = 0u; i < 40u && g_ch.state == AM_PWM_DMA_RUNNING; i++) {
        advance(8u);
        produce_call();
    }
    CHECK(g_ch.state == AM_PWM_DMA_RUNNING, "a trip on D4's legitimate path (ADR-0056 A1): %s",
          am_pwm_dma_reason_name(g_ch.reason));
    /* The scenario discriminates the origin: H_6 sighted more than three
     * laps after its link (the ratified origin would have tripped here). */
    CHECK(g_ch.seen[hold_index(6)]
          && g_ch.t_seen[hold_index(6)] - g_ch.t_link[hold_index(6)] > 3u * LAP_TICKS,
          "the scenario: H_6 was not sighted more than three laps after its link (seen %d, %llu words)",
          g_ch.seen[hold_index(6)],
          (unsigned long long)(g_ch.t_seen[hold_index(6)] - g_ch.t_link[hold_index(6)]));
    printf("  no trip: the engine played C_6, one lap of the re-linked H_6 (first sighted %llu words after\n"
           "  the link), then C_7\n",
           (unsigned long long)(g_ch.t_seen[hold_index(6)] - g_ch.t_link[hold_index(6)]));
    CHECK(g_viol == 0, "%d violation(s)", g_viol);
}

static void t_n2_wrap(void)
{
    simcfg_t cfg = { 3u, 30u, 60u, 4u, 3u, 1 };
    uint32_t seed;
    uint32_t bad = 0u;
    unsigned long appends = 0u;

    printf("T6 N = 2 wrap-around, the reachability check on every store\n");
    for (seed = 0u; seed < 40u; seed++) {
        g_rng = 0x0123456789ABCDEFull ^ ((uint64_t)seed << 24);
        bad += (uint32_t)random_run(2u, 4u, 6000u, &cfg, 0);
        appends += g_ch.cnt.appends;
    }
    printf("  40 runs, %lu appends through 2 slots\n", appends);
    CHECK(bad == 0u, "%u failing N=2 runs", (unsigned)bad);
}

/* ---- T7: a runtime error --------------------------------------------- */
static void t_runtime_error(void)
{
    uint32_t i;

    printf("T7 a runtime error (CS.ERROR): fallback, counted, quiesced\n");
    setup(AM_PWM_DMA_NSEG, 16u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 1000u;
    TS.prefill = 1;
    for (i = 0u; i < 50u; i++) {
        advance(5u);
        TS.avail += 3u;
        produce_call();
    }
    E.error = 1;
    E.active = 0;   /* section 4.4: the DMA clears its active flag */
    g_quiesces = 0u;
    produce_call();
    CHECK(g_ch.state == AM_PWM_DMA_FAILED && g_ch.reason == AM_PWM_DMA_REASON_CS_ERROR,
          "state %d reason %s", g_ch.state, am_pwm_dma_reason_name(g_ch.reason));
    CHECK(g_ch.cnt.errors == 1u && g_ch.cnt.fallbacks == 1u && g_quiesces == 1u,
          "errors %u fallbacks %u quiesces %lu", (unsigned)g_ch.cnt.errors,
          (unsigned)g_ch.cnt.fallbacks, g_quiesces);
    i = g_ch.cnt.appends;
    produce_call();
    CHECK(g_ch.cnt.appends == i, "a FAILED chain still appended");
    CHECK(am_pwm_dma_chain_arm(&g_ch) == -1 && g_arms == 1u,
          "a fallback must be sticky: re-arm returned 0 or touched the engine");
    CHECK(g_viol == 0, "%d violation(s)", g_viol);
}

/* ---- T8: stalls, and no false trips in legitimate holds --------------- */
static void t_stalls(void)
{
    uint64_t t_freeze;
    uint64_t t_trip = 0u;
    uint32_t i;
    uint32_t hi;

    printf("T8 a stall: rule 2 in a segment, rule 1 in a re-linked hold; none in a self-linked hold\n");

    /* (a) rule 2: frozen inside a long segment. */
    setup(AM_PWM_DMA_NSEG, 256u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 7u * 256u;
    TS.prefill = 1;
    produce_call();
    advance(300u);   /* well inside C_0 */
    produce_call();
    F.frozen = 1;
    t_freeze = g_now;
    for (i = 0u; i < 100u && g_ch.state != AM_PWM_DMA_FAILED; i++) {
        advance(20u);
        produce_call();
        if (g_ch.state == AM_PWM_DMA_FAILED) {
            t_trip = g_now;
        }
    }
    CHECK(g_ch.reason == AM_PWM_DMA_REASON_STALL_SEGMENT && g_ch.cnt.stalls == 1u,
          "rule 2 did not trip: %s", am_pwm_dma_reason_name(g_ch.reason));
    /* Rule 2's origin is the call that first saw the unchanged pair, which
     * may precede the freeze by the few words of the last call's control
     * points if the engine did not move after its read: the window opens
     * one call's worth (12 words) before 2 ms. */
    CHECK(t_trip - t_freeze + 12u > 2u * MS_TICKS && t_trip - t_freeze <= 2u * MS_TICKS + 60u,
          "rule 2 tripped %llu words after the freeze (want about 2 ms = %u)",
          (unsigned long long)(t_trip - t_freeze), 2u * MS_TICKS);

    /* (b) rule 1: frozen in a starving tail hold, then linked. */
    setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
    start_and_starve(AM_PWM_DMA_NSEG, 4u);
    F.frozen = 1;
    TS.avail = 4u;
    produce_call();   /* links the hold the engine is frozen in */
    hi = hold_index(g_ch.tail == 0 ? (int)AM_PWM_DMA_NSEG - 1 : g_ch.tail - 1);
    t_trip = 0u;
    for (i = 0u; i < 100u && g_ch.state != AM_PWM_DMA_FAILED; i++) {
        advance(4u);
        produce_call();
        if (g_ch.state == AM_PWM_DMA_FAILED) {
            t_trip = g_now;
        }
    }
    CHECK(g_ch.reason == AM_PWM_DMA_REASON_STALL_HOLD, "rule 1 did not trip: %s",
          am_pwm_dma_reason_name(g_ch.reason));
    /* ADR-0056 A1: timed from the first sighting (the first call after the
     * link's call), not from the link's dsb. */
    CHECK(g_ch.seen[hi], "rule 1: the re-linked hold was never sighted");
    CHECK(t_trip - g_ch.t_seen[hi] > 3u * LAP_TICKS && t_trip - g_ch.t_seen[hi] <= 3u * LAP_TICKS + 12u,
          "rule 1 tripped %llu words after the first sighting (want just over 3 laps = 96)",
          (unsigned long long)(t_trip - g_ch.t_seen[hi]));
    printf("  (b) rule 1: link -> sighting %llu words, sighting -> trip %llu words\n",
           (unsigned long long)(g_ch.t_seen[hi] - g_ch.t_link[hi]),
           (unsigned long long)(t_trip - g_ch.t_seen[hi]));

    /* (c) no false trip: a self-linked hold sampled every lap - TXFR_LEN
     * identical at every call - for 100 ms, with calls 2.3 ms apart too.
     * (cp_max 0 only AFTER the self-tests: their busy-waits need time to
     * move.) */
    setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
    start_and_starve(AM_PWM_DMA_NSEG, 4u);
    C.cp_max = 0u;
    C.evict_tries = 0u;
    for (i = 0u; i < 350u; i++) {
        advance((i & 1u) ? LAP_TICKS : 8u * LAP_TICKS);
        produce_call();
    }
    CHECK(g_ch.state == AM_PWM_DMA_RUNNING && g_ch.cnt.stalls == 0u,
          "a false trip in a self-linked hold: %s", am_pwm_dma_reason_name(g_ch.reason));
    /* ... and the prefill's H_init, sampled every lap for 50 ms. */
    setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    C.cp_max = 0u;
    for (i = 0u; i < 180u; i++) {
        advance(LAP_TICKS);
        produce_call();
    }
    CHECK(g_ch.state == AM_PWM_DMA_PREFILL, "a false trip in the prefill's H_init: %s",
          am_pwm_dma_reason_name(g_ch.reason));
    CHECK(g_viol == 0, "%d violation(s)", g_viol);
}

/* ---- T8c/T8d: ADR-0056 A1's genuine-stall cases ------------------------ */

/* Park a deterministic engine (N = 8, S = 256, prefilled), then make a LATE
 * link while the engine is `words_in` words into the tail's segment C_6.
 * Returns the tail hold's index. */
static uint32_t a1_late_link(uint32_t words_in)
{
    simcfg_t still = { 0u, 0u, 0u, 0u, 0u, 1 };
    uint32_t i;

    setup(AM_PWM_DMA_NSEG, 256u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 7u * 256u;
    TS.prefill = 1;
    produce_call();
    am_pwm_dma_counters_reset(&g_ch);
    C = still;
    for (i = 0u; i < 20000u
         && !(E.cur_idx == AM_PWM_DMA_CB_C(6) && E.len == 2048u - 4u * words_in); i++) {
        advance(1u);
    }
    CHECK(E.cur_idx == AM_PWM_DMA_CB_C(6), "could not park the engine in C_6");
    TS.avail = 256u;
    produce_call();   /* the late link: the engine is in C_tail */
    CHECK(g_ch.cnt.late_links == 1u && g_ch.linked[hold_index(6)], "the late link was not made");
    return hold_index(6);
}

/*
 * T8c - a genuine stall after a LATE entry (A1.3 item 7). The engine enters
 * the re-linked H_6 about one segment after the link, freezes 5 words in,
 * and no call comes for `gap` words; then calls every 8 words. Rule 1 must
 * trip STALL_HOLD three laps plus at most one call after the first
 * sighting, whatever the gap: detection is delayed, never lost.
 */
static void t_a1_late_entry_stall(void)
{
    static const uint32_t gaps[] = { 0u, 8u, 97u, 500u, 4000u };
    uint32_t g;

    printf("T8c ADR-0056 A1: a genuine stall after a late entry into the re-linked hold\n");
    for (g = 0u; g < 5u; g++) {
        uint32_t hn = a1_late_link(10u);
        uint64_t t_trip = 0u;
        uint32_t i;

        for (i = 0u; i < 20000u && E.cur_idx != AM_PWM_DMA_CB_H(6); i++) {
            advance(1u);
        }
        CHECK(E.cur_idx == AM_PWM_DMA_CB_H(6), "the engine never entered H_6");
        advance(5u);
        F.frozen = 1;
        advance(gaps[g]);
        for (i = 0u; i < 400u && g_ch.state != AM_PWM_DMA_FAILED; i++) {
            produce_call();
            if (g_ch.state == AM_PWM_DMA_FAILED) {
                t_trip = g_now;
                break;
            }
            advance(8u);
        }
        CHECK(g_ch.state == AM_PWM_DMA_FAILED && g_ch.reason == AM_PWM_DMA_REASON_STALL_HOLD,
              "gap %u: rule 1 did not trip (%s)", (unsigned)gaps[g], am_pwm_dma_reason_name(g_ch.reason));
        CHECK(g_ch.seen[hn] && t_trip - g_ch.t_seen[hn] > 3u * LAP_TICKS
              && t_trip - g_ch.t_seen[hn] <= 3u * LAP_TICKS + 8u,
              "gap %u: sighting -> trip %llu words (want (96, 104])", (unsigned)gaps[g],
              (unsigned long long)(t_trip - g_ch.t_seen[hn]));
        printf("  gap %4u words: link -> sighting %llu, sighting -> trip %llu, link -> trip %llu words\n",
               (unsigned)gaps[g], (unsigned long long)(g_ch.t_seen[hn] - g_ch.t_link[hn]),
               (unsigned long long)(t_trip - g_ch.t_seen[hn]),
               (unsigned long long)(t_trip - g_ch.t_link[hn]));
        CHECK(g_viol == 0, "gap %u: %d violation(s)", (unsigned)gaps[g], g_viol);
    }
}

/*
 * T8d - the re-fetch premise failing on a LATER hold (A1.3 item 8). The
 * self-test passes on H_init; then a starving tail hold is re-linked and the
 * engine does not re-fetch it, so it loops there playing R1. Rule 1 must
 * catch it (STALL_HOLD): the silicon surprise D8.9 reads, on a hold other
 * than the one the self-test exercises.
 */
static void t_a1_later_hold_no_refetch(void)
{
    uint32_t i;

    printf("T8d ADR-0056 A1: a later hold not re-fetched after its re-link\n");
    setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
    start_and_starve(AM_PWM_DMA_NSEG, 4u);   /* the self-test passed on H_init */
    CHECK(g_ch.refetch == 1 && g_ch.state == AM_PWM_DMA_RUNNING, "the self-test did not pass");
    F.no_refetch = 1;
    g_quiet = 1;   /* the oracle sees D4's bound broken: that is the fault */
    TS.avail = 4u;
    produce_call();   /* links the hold the engine loops in */
    for (i = 0u; i < 400u && g_ch.state != AM_PWM_DMA_FAILED; i++) {
        advance(5u);
        produce_call();
    }
    g_quiet = 0;
    CHECK(g_ch.state == AM_PWM_DMA_FAILED && g_ch.reason == AM_PWM_DMA_REASON_STALL_HOLD,
          "a later hold that is not re-fetched was not caught (%s)", am_pwm_dma_reason_name(g_ch.reason));
    CHECK(g_viol > 0, "the oracle did not see D4's bound broken by the no-re-fetch engine");
    printf("  caught: %s after %u calls\n", am_pwm_dma_reason_name(g_ch.reason), (unsigned)i);
}

/* ---- T9: an unknown CONBLK_AD ----------------------------------------- */
static void t_unknown(void)
{
    static const uint32_t bogus[3] = { 0u, 0xDEADBEE0u, 0u };
    uint32_t k;

    printf("T9 an unknown CONBLK_AD (0 after a stop, a foreign address, a CB never linked)\n");
    for (k = 0u; k < 3u; k++) {
        setup(AM_PWM_DMA_NSEG, 16u, &CFG_CALM);
        CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
        TS.avail = 7u * 16u;
        TS.prefill = 1;
        produce_call();
        E.conblk = (k == 2u) ? AM_PWM_DMA_BUS(&g_st.cb[AM_PWM_DMA_CB_C(7)]) : bogus[k];
        E.loaded = 0;
        F.frozen = 1;
        produce_call();
        CHECK(g_ch.state == AM_PWM_DMA_FAILED && g_ch.reason == AM_PWM_DMA_REASON_UNKNOWN_CB
              && g_ch.cnt.errors == 1u,
              "case %u: state %d reason %s errors %u", (unsigned)k, g_ch.state,
              am_pwm_dma_reason_name(g_ch.reason), (unsigned)g_ch.cnt.errors);
    }
}

/* ---- T10: the self-test fallbacks -------------------------------------- */
static void t_selftests(void)
{
    uint32_t i;

    printf("T10 the self-tests: pacing (init), re-fetch (first link), sticky\n");
    setup(AM_PWM_DMA_NSEG, 16u, &CFG_CALM);
    F.frozen = 1;   /* DREQ never comes: the engine loads nothing, moves nothing */
    CHECK(am_pwm_dma_chain_arm(&g_ch) == -1 && g_ch.pacing == -1
          && g_ch.reason == AM_PWM_DMA_REASON_PACING && g_quiesces == 1u,
          "a frozen engine passed the pacing self-test (pacing %d reason %s)", g_ch.pacing,
          am_pwm_dma_reason_name(g_ch.reason));
    CHECK(g_now >= 5u * MS_TICKS && g_now <= 5u * MS_TICKS + 20u,
          "the pacing wait ended after %llu words (want 5 ms = %u)",
          (unsigned long long)g_now, 5u * MS_TICKS);

    /* The engine loads H_init but no DREQ ever comes: TXFR_LEN reads 0 (its
     * reset value) until the load and 128 after it - two distinct values
     * that are NOT pacing. The judgement call (0 not counted) must fail it. */
    setup(AM_PWM_DMA_NSEG, 16u, &CFG_CALM);
    F.no_dreq = 1;
    F.load_delay = 8u;   /* several reads of 0 before the load */
    CHECK(am_pwm_dma_chain_arm(&g_ch) == -1 && g_ch.reason == AM_PWM_DMA_REASON_PACING,
          "an engine that loaded H_init but never moved passed the pacing self-test (pacing %d)",
          g_ch.pacing);

    setup(AM_PWM_DMA_NSEG, 16u, &CFG_CALM);
    F.no_refetch = 1;   /* the silicon surprise: a self-linked CB is not re-fetched */
    g_quiet = 1;        /* the oracle WILL see D4's bound broken: that is the fault */
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    for (i = 0u; i < 20u; i++) {
        advance(7u);
        produce_call();
    }
    TS.avail = 7u * 16u;
    TS.prefill = 1;
    produce_call();
    g_quiet = 0;
    CHECK(g_ch.refetch == -1 && g_ch.reason == AM_PWM_DMA_REASON_REFETCH
          && g_ch.state == AM_PWM_DMA_FAILED && g_ch.cnt.fallbacks == 1u,
          "an engine that does not re-fetch passed the re-fetch self-test (refetch %d reason %s)",
          g_ch.refetch, am_pwm_dma_reason_name(g_ch.reason));
    CHECK(g_viol > 0, "the oracle did not see D4's bound broken by the no-re-fetch engine");
    CHECK(am_pwm_dma_chain_arm(&g_ch) == -1, "the fallback is not sticky");

    /* The premise, positively: the same schedule with re-fetch passes. */
    setup(AM_PWM_DMA_NSEG, 16u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    for (i = 0u; i < 20u; i++) {
        advance(7u);
        produce_call();
    }
    TS.avail = 7u * 16u;
    TS.prefill = 1;
    produce_call();
    CHECK(g_ch.refetch == 1 && g_ch.state == AM_PWM_DMA_RUNNING, "re-fetch self-test failed (%s)",
          am_pwm_dma_reason_name(g_ch.reason));
}

/* ---- T11: re-init while live -------------------------------------------- */
static void t_reinit(void)
{
    uint32_t seed;
    uint32_t bad = 0u;

    static const uint32_t ss[] = { 4u, 16u, 64u, 256u };
    uint32_t reinits = 0u;

    printf("T11 re-init while live (stop, rewrite, re-arm, prefill) under random interleavings\n");
    for (seed = 0u; seed < 30u; seed++) {
        /* S up to 256: the S <= 16 restriction existed only for F2's
         * conflict, which ADR-0056 A1 removes. */
        uint32_t s = ss[(seed / 3u) % 4u];

        g_rng = 0x5555AAAA12345678ull ^ ((uint64_t)seed << 28);
        bad += (uint32_t)random_run((seed % 3u == 0u) ? 2u : 8u, s,
                                    (s == 256u) ? 12000u : 4000u,
                                    (seed & 2u) ? &CFG_WILD : &CFG_CALM,
                                    (seed % 5u == 4u) ? 2 : 1);
        CHECK(g_arms == 2u && g_quiesces >= 1u, "seed %u S=%u: arms %lu quiesces %lu",
              (unsigned)seed, (unsigned)s, g_arms, g_quiesces);
        if (g_arms == 2u) {
            reinits++;
        }
    }
    printf("  %u of 30 runs re-initialised live and then played exactly once, in order\n",
           (unsigned)reinits);
    CHECK(bad == 0u, "%u failing re-init runs", (unsigned)bad);
    CHECK(reinits == 30u, "only %u runs reached their re-init", (unsigned)reinits);
}

/* ---- T12: ADR-0056 A2.2(1)'s print budget, on the unit's engine ------ */

/* Park at A2's premise boundary: N = 8, S = 256, prefilled (C_0..C_6),
 * the engine in C_0 with at most `rem_pairs` pairs left - so six fresh
 * segments ahead - and the ring stranded below S (255 pairs). The window
 * opens there. */
static void a2_boundary(uint32_t rem_pairs)
{
    simcfg_t still = { 0u, 0u, 0u, 0u, 0u, 1 };
    uint32_t i;

    setup(AM_PWM_DMA_NSEG, 256u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 7u * 256u;
    TS.prefill = 1;
    produce_call();
    C = still;
    for (i = 0u; i < 40000u
         && !(E.cur_idx == AM_PWM_DMA_CB_C(0) && E.len <= rem_pairs * 8u); i++) {
        advance(1u);
    }
    CHECK(E.cur_idx == AM_PWM_DMA_CB_C(0) && E.len <= rem_pairs * 8u,
          "could not park the engine at the end of C_0");
    TS.avail = 255u;
    produce_call();
    am_pwm_dma_counters_reset(&g_ch);
}

/* A print: `pairs` of wall time with producer calls every 8 words (the UART
 * TX spin calls the producer) and no production; then production resumes. */
static void a2_stall_then_recover(uint32_t pairs)
{
    uint32_t w;

    for (w = 0u; w < 2u * pairs; w += 8u) {
        advance(8u);
        produce_call();
    }
    TS.avail += 7u * 256u;
    for (w = 0u; w < 40u; w++) {
        produce_call();
        advance(8u);
    }
}

static void t_print_budget(void)
{
    printf("T12 ADR-0056 A2.2(1): the print budget (f0 - 1) x S at its boundary, and a stall past the whole queue\n");

    /* (1) From the boundary (f0 = 6): 5 x S less one call's slack is clean ... */
    a2_boundary(2u);
    a2_stall_then_recover(5u * 256u - 8u);
    CHECK(g_ch.cnt.hold_episodes == 0u && g_ch.cnt.late_links == 0u && g_ch.cnt.min_fresh >= 1u
              && g_viol == 0,
          "5 x S - 8 pairs from six ahead: holds %u late %u min_fresh %u (want 0, 0, >= 1)",
          (unsigned)g_ch.cnt.hold_episodes, (unsigned)g_ch.cnt.late_links,
          (unsigned)g_ch.cnt.min_fresh);
    printf("  (1a) 5 x S - 8 pairs: holds %u late %u min_fresh %u\n", (unsigned)g_ch.cnt.hold_episodes,
           (unsigned)g_ch.cnt.late_links, (unsigned)g_ch.cnt.min_fresh);

    /* ... and 5 x S plus one call's slack gives a late link. */
    a2_boundary(2u);
    a2_stall_then_recover(5u * 256u + 8u);
    CHECK(g_ch.cnt.late_links >= 1u && g_viol == 0,
          "5 x S + 8 pairs from six ahead: late %u (want >= 1)", (unsigned)g_ch.cnt.late_links);
    printf("  (1b) 5 x S + 8 pairs: holds %u late %u min_fresh %u\n", (unsigned)g_ch.cnt.hold_episodes,
           (unsigned)g_ch.cnt.late_links, (unsigned)g_ch.cnt.min_fresh);

    /* (2) A stall longer than the whole queue at its start (chain plus
     * ring - the ring IS appended during the stall) gives a hold. */
    {
        simcfg_t still = { 0u, 0u, 0u, 0u, 0u, 1 };

        setup(AM_PWM_DMA_NSEG, 256u, &CFG_CALM);
        CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
        TS.avail = 7u * 256u;
        TS.prefill = 1;
        produce_call();
        C = still;
        TS.avail = 512u;
        am_pwm_dma_counters_reset(&g_ch);
        a2_stall_then_recover(7u * 256u + 512u + 300u);
        CHECK(g_ch.cnt.hold_episodes >= 1u && g_viol == 0,
              "a stall past the whole queue (chain + ring): holds %u (want >= 1)",
              (unsigned)g_ch.cnt.hold_episodes);
        printf("  (2) whole queue + 300 pairs: holds %u late %u min_fresh %u\n",
               (unsigned)g_ch.cnt.hold_episodes, (unsigned)g_ch.cnt.late_links,
               (unsigned)g_ch.cnt.min_fresh);
    }
}

/* ---- negative controls: the checker bites -------------------------------- */
static void t_negative(void)
{
    uint32_t i;
    int v;

    printf("NC negative controls: the oracle and the reachability check fire on real violations\n");
    g_quiet = 1;

    /* NC1: rewrite the hold the engine is starving in (reachable). */
    setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
    start_and_starve(AM_PWM_DMA_NSEG, 4u);
    v = g_viol;
    g_st.hold[1u + (uint32_t)g_ch.tail][0] = 0x12345678u;
    sp_clean(NULL, g_st.hold[1u + (uint32_t)g_ch.tail], 128u);
    sp_barrier(NULL);
    advance(64u);
    CHECK(g_viol > v, "NC1: a reachable hold was rewritten and nothing fired");

    /* NC2: link before publish - write C_k's data, link the tail's hold to
     * it and clean ONLY the link. */
    setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
    start_and_starve(AM_PWM_DMA_NSEG, 4u);
    v = g_viol;
    {
        uint32_t k = (g_ch.next_seq - 1u) % g_ch.nseg;
        am_pwm_dma_cb_t *ht = &g_st.cb[AM_PWM_DMA_CB_H(g_ch.tail)];

        for (i = 0u; i < 8u; i++) {
            g_st.seg[k][i] = 0xCAFE0000u + i;
        }
        ht->nextconbk = AM_PWM_DMA_BUS(&g_st.cb[AM_PWM_DMA_CB_C(k)]);
        sp_clean(NULL, ht, 64u);
        sp_barrier(NULL);
        advance(100u);
    }
    CHECK(g_viol > v, "NC2: a link visible before its segment was published and nothing fired");

    /* NC3: a skipped segment - the oracle's order check. */
    setup(AM_PWM_DMA_NSEG, 4u, &CFG_CALM);
    O.exp = 0u;
    oracle_pair(ENC_R(1u), ENC_L(1u), AM_PWM_DMA_CB_C(0));
    CHECK(g_viol == 1, "NC3: a skipped pair was not caught");
    /* NC4: a hold replaying something other than the last delivered pair. */
    oracle_pair(0x11111111u, 0x33333333u, AM_PWM_DMA_CB_H(0));
    CHECK(g_viol == 2, "NC4: an R1 violation was not caught");
    /* NC5: a store to a reachable segment buffer, never cleaned - the
     * every-store scan. */
    setup(AM_PWM_DMA_NSEG, 64u, &CFG_CALM);
    CHECK(am_pwm_dma_chain_arm(&g_ch) == 0, "arm");
    TS.avail = 7u * 64u;
    TS.prefill = 1;
    produce_call();
    v = g_viol;
    g_st.seg[(uint32_t)g_ch.tail][10] ^= 1u;   /* queued, unplayed: reachable */
    cp();
    CHECK(g_viol > v, "NC5: a store to a reachable buffer was not caught before its clean");
    g_quiet = 0;
    printf("  NC1-NC5: each injected violation was caught\n");
}

int main(void)
{
    printf("R0454 (ADR-0056) - the DMA chain logic against an adversarial simulated engine\n");
    g_base_bus = AM_PWM_DMA_BUS(&g_st);
    if ((((uintptr_t)&g_st) & 0x3FFFFFFFu) + sizeof g_st > 0x40000000u) {
        printf("  [FAIL] the host store straddles a 1 GiB boundary; the bus mapping would alias\n");
        return 1;
    }
    t_static();
    t_prefill();
    t_two_in_one_lap();
    t_long_batch();
    t_campaign();
    t_compliant();
    t_conflict_path2();
    t_n2_wrap();
    t_runtime_error();
    t_stalls();
    t_a1_late_entry_stall();
    t_a1_later_hold_no_refetch();
    t_unknown();
    t_selftests();
    t_reinit();
    t_print_budget();
    t_negative();
    printf("  %lu checks, %d failure(s)\n", g_checks, g_fail);
    if (g_fail == 0) {
        printf("  [PASS] every fresh segment played exactly once and in order; R1 held; D4's bound held; "
               "no watchdog trip on any legitimate schedule (ADR-0056 A1); every genuine stall caught; "
               "every fallback taken and sticky\n");
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: FAILURES ===\n");
    return 1;
}
