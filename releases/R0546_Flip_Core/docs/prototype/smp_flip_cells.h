/*
 * smp_flip_cells.h - R0546 Gate 1 revision 4 PROTOTYPE (the board copy of fc_cells.h plus the shared block) (non-normative; the Gate 3 header is not this file).
 * The single-writer publication cell and the buffer-ownership protocol of ADR-0084 D4, as ONE header used unchanged by the host explorer
 * (FC_YIELD = a switch point between two shared-memory accesses), the host threads test and, with FC_YIELD empty, the board prototype.
 *   pub  : writer core 0, reader core 2.  head (publications so far, release) and a ring of FC_Q slots {idx, stamp}.
 *   back : writer core 2, reader core 0.  ONE 64-bit word: (tail << 32) | busy_mask  -- the two halves are read and written together.
 * Revision 2: the hold list is part of the header (rev 1 kept it in the callers, where the explorer and the worker had different rules);
 * a hold has ONE definition: a buffer that leaves the screen is released at a time chosen by the caller (D4.5), and the header releases every
 * hold that is due in ONE store of `back`.  FC_MAXBUF is 6, the largest count in ADR-0084 rev 3 D4.1's set {5, 6}.
 * No read-modify-write anywhere: loads, stores, acquire/release only (so no exclusive pair, no LSE: W9 rule 7's whole-image clause is untouched).
 * `tail` is stored in 32 bits of `back` and compared modulo 2^32 (Gate 2 N8): head and tail are 64-bit counters in the cells, but the
 * word carries tail's low 32 bits and core 0 forms the reserved range from the DIFFERENCE head - tail (modulo 2^32), never from the raw tail.
 */
#ifndef FC_CELLS_H
#define FC_CELLS_H
#include <stdint.h>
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
typedef struct { uint64_t head; uint32_t d; uint32_t closing[FC_MAXBUF]; uint32_t nclosing; uint32_t nbuf; uint64_t fdrop, fcut; } fc0_t;
/* core 2's private state; held[]/held_until[] are the buffers that left the screen and are not yet released */
typedef struct { uint64_t tail; uint32_t busy; uint32_t nbuf; uint32_t nheld; uint32_t held_idx[FC_MAXBUF]; uint64_t held_until[FC_MAXBUF];
                 uint64_t fl, fdrop, frep; } fc2_t;

static inline uint64_t fc_pack(uint64_t tail, uint32_t busy) { return (tail << 32) | busy; }

/* core 0, at the marker (the cut): choose the next draw buffer. Returns 1 if the finished buffer is now 'closing' and d is a new buffer,
 * 0 if no buffer is free (the finished field is dropped: d stays, the next field overwrites it; nothing waits). */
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
    c->fdrop++;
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
    h = atomic_load_explicit(&P->head, memory_order_acquire);
    if (h == s->tail) { s->frep++; return FC_NONE; }
    FC_YIELD();
    idx = P->slot_idx[(h - 1) % FC_Q];
    s->fdrop += h - 1 - s->tail;
    s->tail = h;
#ifndef MUT_NO_BUSY
    s->busy |= 1u << idx;
#endif                                                                  /* MUTANT MUT_NO_BUSY (Gate 2 attempt 2's probe): the taken buffer is never marked busy */
    return idx;
}
static inline uint32_t fc2_take(fc2_t *s, fc_pub_t *P, fc_back_t *B)
{
    uint32_t idx = fc2_take_read(s, P);
    if (idx != FC_NONE) fc2_commit(s, B);                              /* reservation BEFORE the request is posted */
    return idx;
}

/* core 2: a buffer leaves the busy set at once (hold rule H0, or the unit tests) */
static inline void fc2_release(fc2_t *s, fc_back_t *B, uint32_t idx)
{
    s->busy &= ~(1u << idx);
    fc2_commit(s, B);
}
/* core 2: a buffer has left the screen; it stays busy until `until` (ADR-0084 D4.5; the unit of `until` is the caller's: ticks on the host) */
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
#endif

/* ---- the shared block (prototype, revision 4): one descriptor word locates it; each cell is its own 128-byte-aligned multiple of 128 bytes, one writer each ---- */
typedef struct fc_ctl {            /* writer: core 0 (config before start; start/stop release-stored); reader: core 2 */
    _Atomic uint64_t start, stop;
    uint32_t nbuf, height, hold_margin_us, phase_us, mode, health_ms, reanchor0, h_guard_us, l_late_us, win_ms;
    uint32_t shown;               /* revision 4 (Gate 2 attempt 3, N2): the buffer on the screen at start, from the driver; written by core 0 before the release-store of start, never after */
    uint64_t pitch_bytes;
} fc_ctl_t;
#define FC_MODE_PRODUCT 0u
#define FC_MODE_CAL     1u
/* stat: writer core 2, reader core 0, a seqlock (ADR-0081 D9's K cell): the writer's sequence word is incremented by a plain load and a plain store; v[] is named by FS_* */
enum { FS_STATE, FS_FL, FS_FDROP, FS_FREP, FS_FSKIP, FS_FSYNC, FS_FMIS, FS_LATE, FS_EARLY, FS_WIN, FS_STEP,
       FS_FAGE_MEAN, FS_FAGE_MAX, FS_PH5, FS_PH50, FS_PH95, FS_SK_MIN, FS_SK_P50, FS_SK_P99, FS_SK_MAX, FS_RT_MIN, FS_RT_P50, FS_RT_P99, FS_RT_MAX,
       FS_HRT_MIN, FS_HRT_MAX, FS_FANC_MAX, FS_FL_US, FS_TEMP, FS_THR, FS_TREAD, FS_SP_MED, FS_SP_MAX, FS_PERIOD_US, FS_R12,
       FS_HFAIL, FS_FANCBAD, FS_NV };   /* revision 4: FS_HFAIL health queries that failed (C4); FS_FANCBAD re-anchors not used (C1) */
typedef struct fc_stat {
    _Atomic uint64_t seq;
    _Atomic uint64_t ack;
    uint64_t v[FS_NV];
} fc_stat_t;
typedef struct fc_shared {
    _Alignas(128) fc_pub_t  pub;
    _Alignas(128) fc_back_t back;
    _Alignas(128) fc_ctl_t  ctl;
    _Alignas(128) fc_stat_t stat;
} fc_shared_t;
