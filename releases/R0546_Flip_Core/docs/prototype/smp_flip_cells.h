/*
 * fc_cells.h - R0546 Gate 1 PROTOTYPE (non-normative; the Gate 3 header is not this file).
 * The single-writer publication cell and the buffer-ownership protocol of ADR-0084 D3, as ONE header used unchanged by the host
 * explorer (FC_YIELD = a switch point between two shared-memory accesses) and, with FC_YIELD empty, by the board prototype.
 *   pub  : writer core 0, reader core 2.  head (publications so far, release) and a ring of FC_Q slots {idx, stamp}.
 *   back : writer core 2, reader core 0.  ONE 64-bit word: (tail << 32) | busy_mask  -- the two halves are read and written together.
 * No read-modify-write anywhere: loads, stores, acquire/release only (so no exclusive pair, no LSE: W9 rule 7's whole-image clause is untouched).
 */
#ifndef FC_CELLS_H
#define FC_CELLS_H
#include <stdint.h>
#include <stdatomic.h>
#ifndef FC_YIELD
#define FC_YIELD() ((void)0)
#endif
#define FC_Q       8u
#define FC_MAXBUF  4u
#define FC_NONE    0xFFu

typedef struct { _Atomic uint64_t head; uint32_t slot_idx[FC_Q]; uint64_t slot_t[FC_Q]; } fc_pub_t;   /* core 0 writes */
#ifdef MUT_SPLIT_WORD
typedef struct { _Atomic uint32_t tail, busy; } fc_back_t;                                            /* MUTANT: two words, not one */
#else
typedef struct { _Atomic uint64_t back; } fc_back_t;                                                  /* core 2 writes */
#endif

/* core 0's private state */
typedef struct { uint64_t head; uint32_t d; uint32_t closing[FC_MAXBUF]; uint32_t nclosing; uint32_t nbuf; uint64_t fdrop, fcut; } fc0_t;
/* core 2's private state */
typedef struct { uint64_t tail; uint32_t busy; uint32_t nbuf; uint64_t fl, fdrop, frep; } fc2_t;

static inline uint64_t fc_pack(uint64_t tail, uint32_t busy) { return (tail << 32) | busy; }

/* core 0, at the marker (the cut): choose the next draw buffer. Returns 1 if the finished buffer is now 'closing' and d is a new buffer,
 * 0 if no buffer is free (the finished field is dropped: d stays, the next field overwrites it; nothing waits). */
static inline int fc0_cut(fc0_t *c, fc_pub_t *P, fc_back_t *B)
{
    uint64_t bv; uint32_t tail, busy, res, b, i; uint64_t h;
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
    for (h = tail; h < c->head; h++) res |= 1u << P->slot_idx[h % FC_Q];      /* published, not yet taken by core 2: reserved */
#else
    (void)h;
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

/* core 2, at its target: take the newest publication, if any. Returns the buffer index or FC_NONE (a repeat). The commit (the store that
 * reserves the buffer for core 2) is a separate step so that the mutant "reserve after the request" can reorder it. */
static inline void fc2_commit(fc2_t *s, fc_back_t *B)
{
    FC_YIELD();
#ifdef MUT_SPLIT_WORD
    atomic_store_explicit(&B->tail, (uint32_t)s->tail, memory_order_release);   /* MUTANT: tail first ... */
    FC_YIELD();
    atomic_store_explicit(&B->busy, s->busy, memory_order_release);             /* ... busy second */
#else
    atomic_store_explicit(&B->back, fc_pack(s->tail, s->busy), memory_order_release);
#endif
}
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
    s->busy |= 1u << idx;
    return idx;
}
static inline uint32_t fc2_take(fc2_t *s, fc_pub_t *P, fc_back_t *B)
{
    uint32_t idx = fc2_take_read(s, P);
    if (idx != FC_NONE) fc2_commit(s, B);                              /* reservation BEFORE the request is posted */
    return idx;
}

/* core 2: a buffer leaves the busy set (the hold has elapsed and the reply is in) */
static inline void fc2_release(fc2_t *s, fc_back_t *B, uint32_t idx)
{
    s->busy &= ~(1u << idx);
    fc2_commit(s, B);
}
#endif

/* ---- the shared block (prototype): one descriptor word locates it; each cell is its own 128-byte-aligned line pair, one writer each ---- */
typedef struct fc_ctl {            /* writer: core 0 (config before start; start/stop release-stored); reader: core 2 */
    _Atomic uint64_t start, stop;
    uint32_t nbuf, height, hold_us, phase_us;
    uint64_t pitch_bytes;
} fc_ctl_t;
typedef struct fc_stat {           /* writer: core 2; reader: core 0 (a seqlock in Gate 3) */
    _Atomic uint64_t ack, fl, fdrop, frep, frt_max, fskew_max;
} fc_stat_t;
typedef struct fc_shared {
    _Alignas(128) fc_pub_t  pub;
    _Alignas(128) fc_back_t back;
    _Alignas(128) fc_ctl_t  ctl;
    _Alignas(128) fc_stat_t stat;
} fc_shared_t;
