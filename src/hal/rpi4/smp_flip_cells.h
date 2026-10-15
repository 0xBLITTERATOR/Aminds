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

typedef struct fc_ctl {            /* writer: core 0 (configuration before start; start/stop release-stored); reader: core 2 */
    _Atomic uint64_t start, stop;
    uint32_t nbuf, height, hold_margin_us, phase_us, mode, health_ms, reanchor0, h_guard_us, l_late_us, win_ms;
    uint32_t shown;                /* the buffer on the screen at start, from the driver's accessor; written before start, never after */
    uint64_t pitch_bytes;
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
#endif
