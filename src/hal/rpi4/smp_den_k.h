/*
 * smp_den_k.h - R0542 (ADR-0081 D9, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; SPEC 6.3): THE K
 * CELL, core 1's counters published to core 0, in the tripwire image only (it is included by the K wrapper smp_den_worker_main_k.c,
 * core 1's writer, and by board_cores.c under AM_CORES_SWITCH, core 0's reader). A HAL object, NOT a member of am_machine_t (D9.1: the
 * machine's layout and ADR-0080 D3.1's table of cells are unchanged). It declares no UART, PMU, MMU, framebuffer, audio or storage symbol
 * and includes only the C library's freestanding headers (W9 rule 9, tests/check_den_worker.sh).
 *
 * THREE OBJECTS, EACH OWNING ITS CACHE LINES (ADR-0079 D2.3, ADR-0075 D5.3: a cross-core cell has its own 128-byte-aligned lines, belonging
 * to one (writer, reader) pair). The alignment is carried by the TYPE (N3), so sizeof rounds up to a multiple of 128 and nothing can share
 * an object's last line - each _Static_assert'ed below:
 *   g_k_cell  (k_cell_t)  one writer, core 1, in k_publish; one reader, core 0, at the status print (board_cores.c, at most 8 attempts);
 *   g_k_ee    (k_ee_t)    the empty-entry counter, one 64-bit word in lines of its own: written by core 1 alone (k_ee_inc, a plain load and
 *                         store: no read-modify-write instruction, W9 rule 7), read by core 0 with a relaxed load at every field end;
 *   g_k_priv  (k_priv_t)  core 1's private accumulators, written outside the bracket, never touched by core 0.
 * The three are defined once, in the K wrapper unit (core 1's).
 *
 * THE SEQUENCE WORD (D9.2, Gate 2's C1, as observed in PROTO P5 with the board's toolchain and flags): the writer is single, so a plain
 * load and a plain store are enough - s = load(seq, relaxed); store(seq, s + 1, relaxed) (odd); atomic_thread_fence(release) (dmb ish);
 * the fields, each a relaxed store; store(seq, s + 2, release) (even; stlr). NOT `seq++` on an _Atomic, which compiles to an exclusive pair
 * (ldxr/stlxr) and is killed by W9 rule 7. The reader (board_cores.c): s1 = load(seq, acquire); odd -> retry; the fields, relaxed; fence
 * acquire; s2 = load(seq, relaxed); s1 != s2 -> retry.
 *
 * THE CONTENTS (D9.3): the replay count, busy ticks, busy cycles and the six write-side events (sums, 64-bit; cycles and events only from
 * replays whose bracket was valid - the probe passed), the worst replay since boot in ticks and in cycles, the histogram of replay ticks
 * (50-tick bins below 5,000, 1,000-tick bins from 5,000 to 54,000, one overflow bin at and above 54,000: 150 bins), the probe result
 * (K_PROBE_PENDING until the first replay, then K_PROBE_OK or K_PROBE_VOID) and core 1's PMCEID0.
 *
 * Every function here is static inline __attribute__((always_inline)) (W9 rule 9; D3.1, C6): none is ever a call target.
 */
#ifndef AMINDS_HAL_RPI4_SMP_DEN_K_H
#define AMINDS_HAL_RPI4_SMP_DEN_K_H

#include <stdint.h>
#include <stddef.h>
#include <stdatomic.h>

#define K_EVENTS        6u
#define K_HIST_BINS     150u          /* 100 x 50 ticks [0, 5,000); 49 x 1,000 ticks [5,000, 54,000); 1 overflow [54,000, inf) */
#define K_HIST_FINE     100u
#define K_HIST_FINE_W   50u
#define K_HIST_COARSE0  5000u
#define K_HIST_COARSE_W 1000u
#define K_HIST_TOP      54000u        /* Delta / 100 = 1 ms of the 54 MHz counter (ADR-0081 D12) */
#define K_PROBE_PENDING 0u
#define K_PROBE_OK      1u
#define K_PROBE_VOID    2u

typedef struct k_cell {
    _Alignas(128) _Atomic uint64_t seq;
    _Atomic uint64_t replays, bticks, bcycles;
    _Atomic uint64_t ev[K_EVENTS];
    _Atomic uint64_t worst_ticks, worst_cycles;
    _Atomic uint32_t probe, pmceid0;
    _Atomic uint32_t hist[K_HIST_BINS];
} k_cell_t;

typedef struct k_priv {
    _Alignas(128) uint64_t replays;
    uint64_t bticks, bcycles;
    uint64_t ev[K_EVENTS];
    uint64_t worst_ticks, worst_cycles;
    uint32_t probe, pmceid0;
    uint32_t hist[K_HIST_BINS];
} k_priv_t;

typedef struct k_ee {
    _Alignas(128) _Atomic uint64_t ee;
} k_ee_t;

_Static_assert(sizeof(k_cell_t) % 128u == 0u, "the K cell must own its cache lines (ADR-0081 D9.1)");
_Static_assert(sizeof(k_priv_t) % 128u == 0u, "core 1's private accumulators must own their cache lines (ADR-0081 D9.2, N3)");
_Static_assert(sizeof(k_ee_t) % 128u == 0u, "the ee cell must own its cache lines (ADR-0081 D9.3, N3)");

extern k_cell_t g_k_cell;
extern k_ee_t   g_k_ee;
extern k_priv_t g_k_priv;

/* the replay histogram's bin of a replay of t ticks (D9.3) */
static inline __attribute__((always_inline)) unsigned k_hist_bin(uint64_t t)
{
    if (t < K_HIST_COARSE0) {
        return (unsigned)(t / K_HIST_FINE_W);
    }
    if (t < K_HIST_TOP) {
        return K_HIST_FINE + (unsigned)((t - K_HIST_COARSE0) / K_HIST_COARSE_W);
    }
    return K_HIST_BINS - 1u;
}

/* core 1, after each replay's bracket (outside it): the delta into the private accumulators. ok: the pair's read returned 1 (the probe
 * passed), so cycles and the six events are readings; ticks always are. */
static inline __attribute__((always_inline)) void k_accumulate(int ok, uint64_t ticks, uint64_t cycles, const uint32_t ev[K_EVENTS],
                                                                uint32_t pmceid0)
{
    k_priv_t *p = &g_k_priv;
    unsigned i;

    p->replays++;
    p->bticks += ticks;
    p->hist[k_hist_bin(ticks)]++;
    if (ticks > p->worst_ticks) {
        p->worst_ticks = ticks;
    }
    p->probe = ok ? K_PROBE_OK : K_PROBE_VOID;
    p->pmceid0 = pmceid0;
    if (ok) {
        p->bcycles += cycles;
        if (cycles > p->worst_cycles) {
            p->worst_cycles = cycles;
        }
        for (i = 0u; i < K_EVENTS; i++) {
            p->ev[i] += ev[i];
        }
    }
}

/* core 1, once per run, when its loop exits after at least one replay: the private accumulators into the K cell, under the sequence word */
static inline __attribute__((always_inline)) void k_publish(void)
{
    const k_priv_t *p = &g_k_priv;
    k_cell_t *c = &g_k_cell;
    const uint64_t s = atomic_load_explicit(&c->seq, memory_order_relaxed);
    unsigned i;

    atomic_store_explicit(&c->seq, s + 1u, memory_order_relaxed);         /* odd: a write is in progress */
    atomic_thread_fence(memory_order_release);                             /* dmb ish: the odd word before any field */
    atomic_store_explicit(&c->replays, p->replays, memory_order_relaxed);
    atomic_store_explicit(&c->bticks, p->bticks, memory_order_relaxed);
    atomic_store_explicit(&c->bcycles, p->bcycles, memory_order_relaxed);
    for (i = 0u; i < K_EVENTS; i++) {
        atomic_store_explicit(&c->ev[i], p->ev[i], memory_order_relaxed);
    }
    atomic_store_explicit(&c->worst_ticks, p->worst_ticks, memory_order_relaxed);
    atomic_store_explicit(&c->worst_cycles, p->worst_cycles, memory_order_relaxed);
    atomic_store_explicit(&c->probe, p->probe, memory_order_relaxed);
    atomic_store_explicit(&c->pmceid0, p->pmceid0, memory_order_relaxed);
    for (i = 0u; i < K_HIST_BINS; i++) {
        atomic_store_explicit(&c->hist[i], p->hist[i], memory_order_relaxed);
    }
    atomic_store_explicit(&c->seq, s + 2u, memory_order_release);         /* even: stlr, every field before it */
}

/* core 1: an entry of the K wrapper whose first step call found nothing to replay (D9.5: 0 with b.hi in a correct image) */
static inline __attribute__((always_inline)) void k_ee_inc(void)
{
    atomic_store_explicit(&g_k_ee.ee, atomic_load_explicit(&g_k_ee.ee, memory_order_relaxed) + 1u, memory_order_relaxed);
}

#endif /* AMINDS_HAL_RPI4_SMP_DEN_K_H */
