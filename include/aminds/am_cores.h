/*
 * am_cores.h - R0541 (ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the cores schedule's
 * shared object - cell P (the publication, D3.1, D4.2), the worker's one C function (D4.4), the collision lock's functions (D5.2), the
 * deadline hook (D10.2), the stall record (D10.4) and the names of the core-0 waits (D9).
 *
 * EVERYTHING HERE IS UNDER AM_CORES (D2.1): with it undefined this header preprocesses to nothing, and no translation unit of the default
 * images includes it (am_denise.h includes it only under AM_CORES).
 *
 * Ordering is C11 acquire/release only (ADR-0079 D2.11, D4.2): no ARM barrier, no `volatile` and no assembly in src/machine, so the
 * host pthread proof runs the code the board runs (D11 (6)). The idle wait of the worker (the monitor protocol, D12) is the HAL's, never
 * this code's: am_cores_worker_run never waits, and neither does am_cores_worker_step (R0542, ADR-0081 D1: one record per call; the
 * board's K and forced-wait wrappers call it in their own loop).
 */
#ifndef AMINDS_AM_CORES_H
#define AMINDS_AM_CORES_H

#ifdef AM_CORES
#include <stdint.h>
#include <stdatomic.h>

/* D4.1: the record queue's depth (ADR-0079 A-Q1 (xxii), ratified: 256); the pool is the machine's, embedded (D3.2 b) */
#define AM_DEN_POOL 256u
/* R0542 A1 (ADR-0081 Amendment A1 D18, RATIFIED by Francesco 2026-10-12, "R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."): the record queue's WORKING depth -
 * the number of the pool's records the queue uses (am_machine_init's n_recs, am_bus_cores_start's equality). AM_DEN_POOL unless the build
 * defines it: only image W does, as 32u on every unit of the image (src/hal/rpi4/CMakeLists.txt), and the host library
 * aminds_machine_cores_d32. The array stays AM_DEN_POOL records. The range guard: am_bus_den_start checks only n_recs < 2u, and a depth above
 * the array would round-robin past den_rec[AM_DEN_POOL] (No Magic, D18.1); it also makes ADR-0080 D4.6's ring bound follow a fortiori. */
#ifndef AM_DEN_DEPTH
#define AM_DEN_DEPTH AM_DEN_POOL
#endif
_Static_assert(AM_DEN_DEPTH >= 2u && AM_DEN_DEPTH <= AM_DEN_POOL, "AM_DEN_DEPTH: the working depth must be in [2, AM_DEN_POOL] (ADR-0081 A1 D18)");

struct am_denise;
struct am_den_record;

/* D10.2: the deadline hook. `now` returns ticks (the board: CNTPCT_EL0, 54 MHz; the host: the worker thread's CPU time in ns, D10.6);
 * a wait calls it at its entry (when it has to wait) and every 64 spins. delta and delta_lock are in ticks; 0 means never (T-LIVE).
 * `now` NULL: no deadline and no tick counts (the waits still spin and count). Given to am_machine_cores_start, copied into am_cores_t. */
typedef struct am_cores_clock {
    uint64_t (*now)(void *ctx);
    void *ctx;
    uint64_t delta, delta_lock;
} am_cores_clock_t;

/* D9: the core-0 waits, by name; the FATAL line's `wait=` token (D10.4) is am_cores_wait_name(name) */
enum {
    AM_CORES_W_NONE = 0u,
    AM_CORES_W_FQ = 1u,            /* D6: the full-queue wait, bus_den_open, before the clock's chipset tick */
    AM_CORES_W_MERGE = 2u,         /* D8.3: the boundary merge's wait, to S+k-2 */
    AM_CORES_W_WRAP = 3u,          /* D7.4: the wrapping step's wait, to the step's last close */
    AM_CORES_W_DRAIN_RESET = 4u,   /* D8.4 site 3 */
    AM_CORES_W_DRAIN_SINK = 5u,    /* D8.4 site 5 (F-C) */
    AM_CORES_W_DRAIN_SWITCH = 6u,  /* D8.4 site 1 (AM_CORES_SWITCH) */
    AM_CORES_W_QUIESCE = 7u,       /* D8.4 site 9 */
    AM_CORES_W_LOCK = 8u,          /* D5.2: core 0's acquisition of the collision lock, deadline delta_lock */
    AM_CORES_W_N = 9u
};

/* D10.4: the stall record, core 0 only (a member of am_bus_t); name 0 = no stall. elapsed is in the hook's ticks; lock and holder are
 * the lock word and its holder (1 core 0, 2 core 1) as core 0 last read them (meaningful for name = lock). */
typedef struct am_cores_stall {
    uint8_t  name;
    uint64_t awaited, replayed, pub, bus_serial, paula_serial, elapsed;
    uint32_t pending, lock, holder;
} am_cores_stall_t;

/* D3.1 cell P and D4.2: `pub` alone in its 128 bytes (the pad keeps den, pool and pool_n off pub's 64-byte line, N6); then the pointers
 * written once by core 0 before the first pub store (published by it), the hook, and `started`, a PLAIN flag written and read by core 0
 * only (set by am_bus_cores_start, cleared by am_machine_cores_stop; C-E (2): not a shared cell, so not an _Atomic). */
typedef struct am_cores {
    _Alignas(128) struct { _Atomic uint64_t pub; uint8_t pad[120]; } P;
    struct am_denise *den;
    struct am_den_record *pool;
    unsigned pool_n;
    uint8_t started;
    am_cores_clock_t clock;
} am_cores_t;

/* D4.4: the worker's one function - replays serials replayed_serial + 1 .. pub in order, each record's last store the release of
 * replayed_serial; returns the number replayed when replayed_serial == pub. NEVER WAITS but for the lock inside a fold or a reset's
 * clear (D9). The cursor is replayed_serial itself, read at every iteration (D3.2 a; mutant 12). */
unsigned am_cores_worker_run(am_cores_t *c);

/* R0542 (ADR-0081 D1, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; amends ADR-0080 D4.4): one
 * iteration of that loop - replays the serial replayed_serial + 1 and returns 1, or returns 0 when none is pending; never waits.
 * am_cores_worker_run is `n = 0; while (am_cores_worker_step(c)) n++; return n;`. */
unsigned am_cores_worker_step(am_cores_t *c);

/* D5.2: the collision lock - 0 free, 1 held by core 0, 2 held by core 1 (the FATAL names the holder). The worker's side spins without
 * a deadline (bounded by core 0's critical section, which contains no wait); core 0 never calls am_lock_take on a cores machine: it
 * acquires through am_lock_try under its deadline delta_lock (the bus's `lock` wait). */
void am_lock_take(_Atomic uint32_t *lock, uint32_t me);
int  am_lock_try(_Atomic uint32_t *lock, uint32_t me, uint32_t *seen);   /* 1 acquired; else 0 and *seen = the word read */
void am_lock_drop(_Atomic uint32_t *lock);

const char *am_cores_wait_name(unsigned name);   /* "fq" "merge" "wrap" "drain-reset" "drain-sink" "drain-switch" "quiesce" "lock" */

#ifdef AM_CORES_CHECK
/* D9, SPEC 11.3 (the shape Gate 3 refines): the TEST-ONLY predicate checks. P1 (awaited <= pub) is asserted by the bus at every wait
 * entry and poll; P2 through two per-thread words: the waits this thread is inside, asserted zero when the lock is taken or dropped;
 * the lock this thread holds, asserted zero at every wait entry and poll. A violation prints its name and aborts (the test fails). */
extern _Thread_local unsigned am_cores_chk_waits;
extern _Thread_local unsigned am_cores_chk_locked;
void am_cores_check_fail(const char *what);
#endif

#endif /* AM_CORES */
#endif /* AMINDS_AM_CORES_H */
