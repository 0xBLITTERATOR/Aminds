/*
 * smp_flip_cells.h - R0546 (ADR-0084 D4, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b";
 * specs/flip_core.md 3.1-3.3): THE FLIP CORE'S CELLS AND ITS BUFFER PROTOCOL, header-only, no board code. The same text is compiled by the
 * board (core 0's side in am_fb_rpi4.c / main.c, core 2's in smp_flip_worker_main.c) and by the host tests of this release
 * (releases/R0546_Flip_Core/tests/host/: the stateful explorer, the threads test), which define FC_YIELD as a switch point between two
 * shared-memory accesses; on the board FC_YIELD is ((void)0).
 *
 *   pub  : writer core 0, reader core 2. head (publications so far, release-stored) and a ring of FC_Q slots {idx, stamp}.
 *   back : writer core 2, reader core 0. ONE 64-bit word (tail << 32) | busy_mask: the two halves are read and written together. Its
 *          initial value is written ONCE by core 0 before the release-store of ctl.start and never after (ADR-0084 D3.2, Amends row 3b).
 *   ctl  : writer core 0 (the configuration before start; then start and stop, release-stored), reader core 2.
 *   stat : writer core 2, reader core 0: a seqlock (ADR-0081 D9's K cell) whose sequence word is incremented by a plain load and a plain
 *          store (ADR-0081 D4 rule 7 forbids the read-modify-write of seq++ on an _Atomic); several 64-byte lines, 128-byte aligned, a multiple
 *          of 128 bytes, one (writer, reader) pair, no other object on its lines (ADR-0084 D4.2, Amends row 3a, extending ADR-0075 D5).
 *
 * The hold (ADR-0084 D4.5, A-Q6 (b)): a buffer that leaves the screen stays busy until t_reply + 2P + m, anchored at the reply and released
 * at expiry; the caller computes `until` and the header releases every due hold in ONE store of `back`. FC_MAXBUF is 6, the largest count of
 * ADR-0084 D4.1's set {5, 6}. No read-modify-write anywhere: loads, stores, acquire and release only (no exclusive pair, no LSE). `tail` is
 * carried in 32 bits of `back` and core 0 forms the reserved range from the DIFFERENCE head - tail modulo 2^32, never from the raw tail.
 *
 * The protocol functions below (fc_pack ... fc2_next_due) are the text of the Gate 1 prototype's fc_cells.h
 * (releases/R0546_Flip_Core/docs/prototype/fc_cells.h, the header the explorer's committed figures were measured on), with three edits only:
 * core 0's drop counter is named cdrop (it was fdrop; ADR-0084 D7.1 names a cut with no free buffer `cdrop`); the mutant MUT_ACQ_RELAXED
 * (SPEC 3.5's T-MUT list: the head load relaxed) is added; the comments name this file (and one is reworded so that
 * tests/check_no_dynamic_allocation.sh's pattern, which reads comments too, does not read it as an allocator call). The explorer hashes compiled registers and live
 * stack bytes, so its state counts are those of this code: tests/host/run_flip_cells_tests.sh compares them with the prototype's.
 * The mutants MUT_* exist for releases/R0546_Flip_Core/tests/host/mutate_flip_cells.sh and are never defined in a board build.
 *
 * R0582 (ADR-0084 Amendment A-4, RATIFIED by Francesco 2026-12-07, "a: ratifico (Recommended)"; the late-field rule "L1: parte appena pulito
 * (Recommended)"; releases/R0582_Clean_Core2/specs/clean_core2.md revision 3): THE PICTURE'S CLEAN MOVES TO CORE 2, AT PUBLICATION. ctl gains the clean's
 * three words (fb_base, clean_len, clean_stride: 96 of 128 bytes), filled by core 0 through the pure helper fc_ctl_fill_clean before start (CC-7.1,
 * CC-7.4); stat gains FS_CLN_LATE and FS_CLN_MAX (the span full, 384 of 384, CC-7.2); FS_STATE gains the sticky value FC_STATE_SPAN_FAULT (CC-7.3). Core
 * 2's take/mark logic is written HERE, below the R0546 text, so that the host explorer tests the shipped code (CC-6.4): fc2k_t (core 2's private clean
 * state: the mark clean_seq = the head value whose newest slot was cleaned, the late count, the window's longest clean, the sticky span fault),
 * fc2_clean_span (the span of a buffer, refusing an index outside the grant), fc2_clean_next (the spin's head check), fc2_clean_mark, the window
 * accounting (fc2_clean_time, fc2_clean_win_reset, fc2_clean_after), and fc2_take_read_l1 (L1's take: fc2_take_read's rule with the span checked
 * BEFORE the busy mark, CC-7.3 N-5 (a)). fc2_take_read and every R0546 function above are NOT changed (CC-8.2 [r3, N-4]: R0546's explorer, threads
 * test and mutate_flip_cells.sh run them unchanged as the regression). The new MUT_* (MUT_CLN_TAKE, MUT_MARK_BY_INDEX, MUT_CLN_OLDEST,
 * MUT_REFUSED_POST, MUT_REFUSED_MARK, MUT_CLN_ACQ_RELAXED) exist for releases/R0582_Clean_Core2/tests/host/ and are never defined in a board build.
 */
#ifndef AMINDS_HAL_RPI4_SMP_FLIP_CELLS_H
#define AMINDS_HAL_RPI4_SMP_FLIP_CELLS_H
#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>
#ifndef FC_YIELD
#define FC_YIELD() ((void)0)
#endif
#define FC_Q       8u
#define FC_MAXBUF  6u
#define FC_NONE    0xFFu

typedef struct { _Atomic uint64_t head; uint32_t slot_idx[FC_Q]; uint64_t slot_t[FC_Q]; } fc_pub_t;   /* core 0 writes */
#ifdef MUT_SPLIT_WORD
typedef struct { _Atomic uint32_t tail, busy; } fc_back_t;                                            /* MUTANT: two words, not one */
#else
typedef struct { _Atomic uint64_t back; } fc_back_t;                                                  /* core 2 writes */
#endif

/* core 0's private state */
typedef struct { uint64_t head; uint32_t d; uint32_t closing[FC_MAXBUF]; uint32_t nclosing; uint32_t nbuf; uint64_t cdrop, fcut; } fc0_t;
/* core 2's private state; held[]/held_until[] are the buffers that left the screen and are not yet released */
typedef struct { uint64_t tail; uint32_t busy; uint32_t nbuf; uint32_t nheld; uint32_t held_idx[FC_MAXBUF]; uint64_t held_until[FC_MAXBUF];
                 uint64_t fl, fdrop, frep; } fc2_t;

static inline uint64_t fc_pack(uint64_t tail, uint32_t busy) { return (tail << 32) | busy; }

/* core 0, at the cut: choose the next draw buffer. Returns 1 if the finished buffer is now 'closing' and d is a new buffer,
 * 0 if no buffer is free: the finished field is dropped (d stays, the next field overwrites it; nothing waits). */
static inline int fc0_cut(fc0_t *c, fc_pub_t *P, fc_back_t *B)
{
    uint64_t bv; uint32_t tail, busy, res, b, i, n;
    FC_YIELD();
#ifdef MUT_SPLIT_WORD
    busy = atomic_load_explicit(&B->busy, memory_order_acquire);   /* MUTANT: busy read first ... */
    FC_YIELD();
    tail = atomic_load_explicit(&B->tail, memory_order_acquire);   /* ... tail second */
    (void)bv;
#else
    bv = atomic_load_explicit(&B->back, memory_order_acquire);
    tail = (uint32_t)(bv >> 32); busy = (uint32_t)bv;
#endif
    res = busy | (1u << c->d);
    for (i = 0; i < c->nclosing; i++) res |= 1u << c->closing[i];
#ifndef MUT_NO_UNCONSUMED
    n = (uint32_t)c->head - tail;                                       /* published, not yet taken by core 2: reserved (modulo 2^32) */
    for (i = 0; i < n; i++) res |= 1u << P->slot_idx[(tail + i) % FC_Q];
#else
    (void)n;
#endif
    for (b = 0; b < c->nbuf; b++) {
        if (!((res >> b) & 1u)) {
            c->closing[c->nclosing++] = c->d; c->d = b; c->fcut++;
            return 1;
        }
    }
    c->cdrop++;
    return 0;
}

/* core 0, after the drain and the clean: publish every closing buffer in order */
static inline void fc0_publish(fc0_t *c, fc_pub_t *P, uint64_t stamp)
{
    uint32_t i;
    for (i = 0; i < c->nclosing; i++) {
        P->slot_idx[c->head % FC_Q] = c->closing[i]; P->slot_t[c->head % FC_Q] = stamp;
        c->head++;
        FC_YIELD();
        atomic_store_explicit(&P->head, c->head, memory_order_release);
    }
    c->nclosing = 0;
}

/* core 2: the store that reserves (or releases) buffers for core 2 */
static inline void fc2_commit(fc2_t *s, fc_back_t *B)
{
    FC_YIELD();
#ifdef MUT_SPLIT_WORD
    atomic_store_explicit(&B->tail, (uint32_t)s->tail, memory_order_release);   /* MUTANT: tail first ... */
    FC_YIELD();
    atomic_store_explicit(&B->busy, s->busy, memory_order_release);             /* ... busy second */
#else
    atomic_store_explicit(&B->back, fc_pack((uint32_t)s->tail, s->busy), memory_order_release);
#endif
}
/* core 2, at its target: take the newest publication, if any. Returns the buffer index or FC_NONE (a repeat). The commit is a separate step
 * so that the mutant "reserve after the request" can reorder it. */
static inline uint32_t fc2_take_read(fc2_t *s, fc_pub_t *P)
{
    uint64_t h; uint32_t idx;
    FC_YIELD();
#ifdef MUT_ACQ_RELAXED
    h = atomic_load_explicit(&P->head, memory_order_relaxed);         /* MUTANT (SPEC 3.5 T-MUT): the head load relaxed, not acquire */
#else
    h = atomic_load_explicit(&P->head, memory_order_acquire);
#endif
    if (h == s->tail) { s->frep++; return FC_NONE; }
    FC_YIELD();
    idx = P->slot_idx[(h - 1) % FC_Q];
    s->fdrop += h - 1 - s->tail;
    s->tail = h;
#ifndef MUT_NO_BUSY
    s->busy |= 1u << idx;
#endif                                                                  /* MUTANT MUT_NO_BUSY: the taken buffer is never marked busy */
    return idx;
}
static inline uint32_t fc2_take(fc2_t *s, fc_pub_t *P, fc_back_t *B)
{
    uint32_t idx = fc2_take_read(s, P);
    if (idx != FC_NONE) fc2_commit(s, B);                              /* reservation BEFORE the request is posted */
    return idx;
}

/* core 2: a buffer leaves the busy set at once (the buffer taken for an offset the firmware did not take, ADR-0084 D3.4; the unit tests) */
static inline void fc2_release(fc2_t *s, fc_back_t *B, uint32_t idx)
{
    s->busy &= ~(1u << idx);
    fc2_commit(s, B);
}
/* core 2: a buffer has left the screen; it stays busy until `until` (ADR-0084 D4.5; the unit of `until` is the caller's: ticks) */
static inline void fc2_hold(fc2_t *s, uint32_t idx, uint64_t until)
{
    s->held_idx[s->nheld] = idx; s->held_until[s->nheld] = until; s->nheld++;
}
/* core 2: release every hold whose time has come, in ONE store. Returns the number released. */
static inline uint32_t fc2_release_due(fc2_t *s, fc_back_t *B, uint64_t now)
{
    uint32_t i = 0, n = 0;
    while (i < s->nheld) {
#ifdef MUT_REL_ALL
        if (1) {                                                        /* MUTANT: every hold released whenever core 2 looks, due or not */
#else
#ifdef MUT_REL_EARLY
        if (s->held_until[i] <= now + 1) {                              /* MUTANT: released one unit early */
#else
        if (s->held_until[i] <= now) {
#endif
#endif
            s->busy &= ~(1u << s->held_idx[i]);
            s->nheld--; s->held_idx[i] = s->held_idx[s->nheld]; s->held_until[i] = s->held_until[s->nheld]; n++;
        } else i++;
    }
    if (n) fc2_commit(s, B);
    return n;
}
/* core 2: the earliest hold expiry (UINT64_MAX if none) */
static inline uint64_t fc2_next_due(const fc2_t *s)
{
    uint64_t m = UINT64_MAX; uint32_t i;
    for (i = 0; i < s->nheld; i++) if (s->held_until[i] < m) m = s->held_until[i];
    return m;
}

/* ---- the shared block (SPEC 3.2): one descriptor word locates it; each cell its own 128-byte-aligned multiple of 128 bytes, one writer ---- */
#define FC_MODE_PRODUCT 0u
#define FC_MODE_CAL     1u
#define FC_STATE_NONE       0u     /* the anchor is not done yet */
#define FC_STATE_ANCHORED   1u     /* the 12-call anchor passed its gate */
#define FC_STATE_UNANCHORED 2u     /* a call was refused or P0 fell outside [19.5, 20.5] ms: the configured period from r12 (ADR-0084 D3.8) */
#define FC_STATE_SPAN_FAULT 3u     /* R0582 (A-4, CC-7.3): sticky - a published index outside the grant was refused (no clean, no post); core 0 says
                                      "WARNING flip-span" once. A new value of this existing word; it replaces the anchor state in FS_STATE from then on. */

typedef struct fc_ctl {            /* writer: core 0 (configuration before start; start/stop release-stored); reader: core 2 */
    _Atomic uint64_t start, stop;
    uint32_t nbuf, height, hold_margin_us, phase_us, mode, health_ms, reanchor0, h_guard_us, l_late_us, win_ms;
    uint32_t shown;                /* the buffer on the screen at start, from the driver's accessor; written before start, never after */
    uint64_t pitch_bytes;
    uint64_t fb_base;              /* R0582 (A-4, CC-7.1): the framebuffer's base (g_fb.base); buffer idx starts at fb_base + idx x height x pitch_bytes */
    uint64_t clean_len;            /* R0582: the clean's length from a buffer's start, am_fb_rpi4_clean_rows(fb) x pitch (R0581's range, carried unchanged) */
    uint32_t clean_stride;         /* R0582: the clean's line, CTR_EL0.DminLine's (am_fb_rpi4_clean_stride); core 2 reads no new system register */
    uint32_t clean_pad;            /* R0582: padding to 96 bytes; written 0 by nobody, read by nobody */
} fc_ctl_t;

/* stat's values, named (cumulative since start unless marked "window": the 5 s window in the product, the step in the calibration) */
enum {
    FS_STATE, FS_FL, FS_FDROP, FS_FREP, FS_FSKIP, FS_FSYNC, FS_FMIS, FS_LATE, FS_EARLY, FS_WIN, FS_STEP,
    FS_FAGE_MEAN, FS_FAGE_MAX, FS_PH5, FS_PH50, FS_PH95,                         /* window */
    FS_SK_MIN, FS_SK_P50, FS_SK_P99, FS_SK_MAX, FS_RT_MIN, FS_RT_P50, FS_RT_P99, FS_RT_MAX,   /* window; fskew signed (two's complement) */
    FS_HRT_MIN, FS_HRT_MAX, FS_FANC_MAX, FS_FL_US,                                 /* window */
    FS_TEMP, FS_THR, FS_TREAD,                                                     /* the last successful health reading; t_read 0 = none yet */
    FS_SP_MED, FS_SP_MAX,                                                          /* window, calibration only: the spacing of the two posts */
    FS_PERIOD_US, FS_R12, FS_HFAIL, FS_FANCBAD,
    FS_ECHO0, FS_ECHO1, FS_ECHO2, FS_ECHO3, FS_ECHO4, FS_ECHO5, FS_S0_ROUND,       /* calibration step 0: the echoed y of each offset (0xFFFFFFFF: failed) */
    FS_CLN_LATE, FS_CLN_MAX,       /* R0582 (A-4, CC-11.1): takes whose clean was not done at the target (cumulative); the window's longest clean, us */
    FS_NV
};
typedef struct fc_stat {           /* writer: core 2; reader: core 0 */
    _Atomic uint64_t seq;
    _Atomic uint64_t ack;
    uint64_t v[FS_NV];
} fc_stat_t;
#define FC_STAT_SPAN 384u          /* stat's lines: three 128-byte cells' worth, the block's last member (SPEC 3.2: "384 bytes in the prototype") */
typedef struct fc_shared {
    _Alignas(128) fc_pub_t pub;    /* @0   */
    _Alignas(128) fc_back_t back;  /* @128 */
    _Alignas(128) fc_ctl_t ctl;    /* @256 */
    _Alignas(128) fc_stat_t stat;  /* @384 */
} fc_shared_t;
_Static_assert(offsetof(fc_shared_t, back) == 128u, "R0546 SPEC 3.2: back @128");
_Static_assert(offsetof(fc_shared_t, ctl) == 256u, "R0546 SPEC 3.2: ctl @256 (smp_flip_worker.S's FW_CTL_OFF; smp_flip_ctx.c ties it)");
_Static_assert(offsetof(fc_shared_t, stat) == 384u, "R0546 SPEC 3.2: stat @384");
_Static_assert(sizeof(fc_pub_t) <= 128u && sizeof(fc_ctl_t) <= 128u, "R0546: pub and ctl each fit one 128-byte cell");
_Static_assert(sizeof(fc_stat_t) <= FC_STAT_SPAN, "R0546: stat fits its span");
_Static_assert(sizeof(fc_shared_t) - offsetof(fc_shared_t, stat) == FC_STAT_SPAN, "R0546 SPEC 3.2: stat's span is a multiple of 128 bytes, alone on its lines");
_Static_assert(sizeof(fc_shared_t) % 128u == 0u, "R0546: the block is whole 128-byte cells");
_Static_assert(sizeof(fc_ctl_t) == 96u, "R0582 CC-7.1: ctl is 96 of 128 bytes (fb_base, clean_len, clean_stride and 4 bytes of padding added)");
_Static_assert(sizeof(fc_stat_t) == FC_STAT_SPAN, "R0582 CC-7.2: stat is 16 + 46 x 8 = 384, its span full: a third value needs the span changed");

/* ---- R0582 (ADR-0084 Amendment A-4; specs/clean_core2.md CC-4, CC-6, CC-7, CC-11, CC-15.14): THE CLEAN ON CORE 2, its pure helpers ---- */
#define FC_REFUSED 0xFEu           /* fc2_take_read_l1: the newest publication's span was refused (CC-7.3); neither FC_NONE nor a buffer index */

/* core 2's private clean state: never shared, never part of `back` (CC-2.1) */
typedef struct {
    uint64_t clean_seq;            /* the head value whose newest slot was cleaned (0 at start = head = tail): the publication's sequence, not its index (CC-6.1) */
    uint64_t late;                 /* takes whose publication still needed its clean, or that a clean in progress delayed (FS_CLN_LATE, cumulative) */
    uint64_t max_us;               /* the window's longest clean, us (FS_CLN_MAX; reset with the window) */
    uint32_t span_fault;           /* sticky: a span was refused (FC_STATE_SPAN_FAULT) */
    uint32_t tgt_in_clean;         /* the target fell inside the last clean: the take that follows is late (CC-4.5) */
#ifdef MUT_MARK_BY_INDEX
    uint32_t mmask, nidx;          /* MUTANT M-IDX only: the mark keyed by the buffer index (a set of "clean" indexes, never invalidated by a re-publication) */
#endif
} fc2k_t;

static inline void fc2k_init(fc2k_t *k)
{
    k->clean_seq = 0u; k->late = 0u; k->max_us = 0u; k->span_fault = 0u; k->tgt_in_clean = 0u;   /* field by field: no memset (F4) */
#ifdef MUT_MARK_BY_INDEX
    k->mmask = 0u; k->nidx = 0u;
#endif
}

/* core 0, before start (CC-7.1, CC-7.4): write the clean's three words, or refuse (return 0, write nothing) unless the base, a buffer (height x pitch) and the
 * clean's length are whole lines of the stride, the length fits the buffer, the stride is not 0 and nbuf does not exceed FC_MAXBUF (so the span's idx < nbuf
 * keeps every 1u << idx defined). Pure: the host test runs it on every geometry (T-RANGE). */
static inline int fc_ctl_fill_clean(fc_ctl_t *c, uint64_t base, uint64_t clean_len, uint32_t stride, uint32_t height, uint64_t pitch, uint32_t nbuf)
{
    uint64_t buf = (uint64_t)height * pitch;
#ifndef MUT_NO_ALIGN
    if (stride == 0u || nbuf > FC_MAXBUF || base % stride != 0u || buf % stride != 0u || clean_len % stride != 0u || clean_len > buf) {
        return 0;
    }
#endif
    c->fb_base = base;
    c->clean_len = clean_len;
    c->clean_stride = stride;
    return 1;
}

/* core 2: the span of buffer idx from ctl (CC-7.3): 1 with [*addr, *addr + *len), or 0 (nothing written) for an index outside the grant or a ctl whose
 * words are not whole lines (the latter excluded at boot by fc_ctl_fill_clean) */
static inline int fc2_clean_span(const fc_ctl_t *c, uint32_t idx, uint64_t *addr, uint64_t *len)
{
    uint64_t buf = (uint64_t)c->height * c->pitch_bytes, a;
    if (idx >= c->nbuf || c->clean_stride == 0u || c->clean_len > buf) {
        return 0;
    }
    a = c->fb_base + (uint64_t)idx * buf;
    if (a % c->clean_stride != 0u || c->clean_len % c->clean_stride != 0u) {
        return 0;
    }
    *addr = a;
    *len = c->clean_len;
    return 1;
}

/* core 2, in the spin (CC-4.1): the head check. The acquire load of head (always reported in *h); if it equals the mark, 0; else the NEWEST slot's span
 * (CC-6.2: an older slot of a batch is never cleaned) and 1, or - the span refused - the sticky fault and 0, the mark NOT advanced (CC-6.3). The clean
 * itself (fw_clean: dsb sy, dc cvac per line, dsb sy) is the caller's; then fc2_clean_mark. */
static inline int fc2_clean_next(fc2k_t *k, fc_pub_t *P, const fc_ctl_t *c, uint64_t *h, uint64_t *addr, uint64_t *len)
{
    uint64_t hh; uint32_t idx;
    FC_YIELD();
#ifdef MUT_CLN_ACQ_RELAXED
    hh = atomic_load_explicit(&P->head, memory_order_relaxed);        /* MUTANT M-ACQ: the spin's head load relaxed */
#else
    hh = atomic_load_explicit(&P->head, memory_order_acquire);
#endif
    *h = hh;
#ifdef MUT_MARK_BY_INDEX
    if (hh == 0u) return 0;
    FC_YIELD();
    idx = P->slot_idx[(hh - 1u) % FC_Q];
    if (idx < 32u && ((k->mmask >> idx) & 1u)) return 0;               /* MUTANT M-IDX: "already clean" by the buffer index */
    k->nidx = idx;
#else
    if (hh == k->clean_seq) {
        return 0;
    }
    FC_YIELD();
#ifdef MUT_CLN_OLDEST
    idx = P->slot_idx[k->clean_seq % FC_Q];                             /* MUTANT M-OLD: the oldest unmarked slot cleaned, the newest marked */
#else
    idx = P->slot_idx[(hh - 1u) % FC_Q];
#endif
#endif
    if (!fc2_clean_span(c, idx, addr, len)) {
        k->span_fault = 1u;
#ifdef MUT_REFUSED_MARK
        k->clean_seq = hh;                                              /* MUTANT M-REFUSED (mark half): a refused span marks */
#endif
        return 0;
    }
    return 1;
}
/* core 2, after its clean's trailing barrier: the publication hh is clean */
static inline void fc2_clean_mark(fc2k_t *k, uint64_t hh)
{
    k->clean_seq = hh;
#ifdef MUT_MARK_BY_INDEX
    if (k->nidx < 32u) k->mmask |= 1u << k->nidx;
#endif
}
/* the window accounting (CC-11.1, CC-15.14 (a)): a clean's duration, the window's reset, whether the target fell inside the clean that ended at t_end */
static inline void fc2_clean_time(fc2k_t *k, uint64_t us)
{
#ifndef MUT_FCMAX0
    if (us > k->max_us) {
        k->max_us = us;
    }
#else
    (void)us;
#endif
}
static inline void fc2_clean_win_reset(fc2k_t *k) { k->max_us = 0u; }
static inline void fc2_clean_after(fc2k_t *k, uint64_t t_end, uint64_t next)
{
    if ((int64_t)(t_end - next) >= 0) {
        k->tgt_in_clean = 1u;
    }
}

/* core 2, at its target, rule L1 (CC-4.5, CC-8.2): fc2_take_read's take (the acquire load of head, the NEWEST publication, the older ones fdrop, tail =
 * head), with the span checked BEFORE the busy mark (CC-7.3 [r3, N-5 (a)]): a refused span returns FC_REFUSED, marks nothing busy, drops every
 * unconsumed publication (fdrop), counts a repeat (frep) and moves tail (the caller's commit releases the reservation; nothing is posted). A take counts
 * late when its publication still needs its clean (fc2_needs_clean: cleaned now, posted at its end) or when the target fell inside the clean in progress.
 * *h_out: the head taken (the caller's mark after a take-time clean). */
static inline uint32_t fc2_take_read_l1(fc2_t *s, fc2k_t *k, fc_pub_t *P, const fc_ctl_t *c, uint64_t *h_out)
{
    uint64_t h, a, l; uint32_t idx, in = k->tgt_in_clean;
    k->tgt_in_clean = 0u;
    FC_YIELD();
    h = atomic_load_explicit(&P->head, memory_order_acquire);
    *h_out = h;
    if (h == s->tail) { s->frep++; return FC_NONE; }
    FC_YIELD();
    idx = P->slot_idx[(h - 1u) % FC_Q];
#ifndef MUT_REFUSED_POST
    if (!fc2_clean_span(c, idx, &a, &l)) {
        k->span_fault = 1u;
        s->fdrop += h - s->tail;
        s->tail = h;
        s->frep++;
        return FC_REFUSED;
    }
#else
    (void)c; (void)a; (void)l;                                          /* MUTANT M-REFUSED (post half): the span not checked at the take */
#endif
#ifdef MUT_MARK_BY_INDEX
    k->nidx = idx;
    if (!((k->mmask >> idx) & 1u) || in) k->late++;
#else
#ifndef MUT_CLN_TAKE
    if (h != k->clean_seq || in) {
        k->late++;
    }
#else
    if (in) k->late++;
#endif
#endif
    s->fdrop += h - 1u - s->tail;
    s->tail = h;
    s->busy |= 1u << idx;
    return idx;
}
/* core 2, after fc2_take_read_l1: the publication h still needs its clean (L1: clean now, then commit and post) */
static inline int fc2_needs_clean(const fc2k_t *k, uint64_t h)
{
#if defined(MUT_CLN_TAKE)
    (void)k; (void)h;
    return 0;                                                           /* MUTANT M-TAKE: a taken publication never needs its clean */
#elif defined(MUT_MARK_BY_INDEX)
    (void)h;
    return !((k->mmask >> k->nidx) & 1u);
#else
    return h != k->clean_seq;
#endif
}
#endif
