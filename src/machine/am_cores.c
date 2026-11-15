/*
 * am_cores.c - R0541 (ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the worker's one C function
 * (D4.4), the collision lock's functions (D5.2) and the wait names (D9). R0542 (ADR-0081 D1, amending ADR-0080 D4.4): the worker's
 * function is am_cores_worker_step (one record), and am_cores_worker_run is its loop. EMPTY unless AM_CORES is defined (D2.1); it is compiled only
 * into the cores libraries (the root CMakeLists.txt), never into the default library or a board image.
 *
 * It includes am_denise.h and NOT am_bus.h: the worker reads no am_bus_t field (D3.1; tests/check_cores_structure.sh CS3). The lock word
 * is stored only here (CS2); a compare-and-swap appears only here (CS4).
 */
#include "aminds/am_cores.h"

#ifdef AM_CORES
#include "aminds/am_denise.h"
#ifdef AM_CORES_CHECK
#include <stdio.h>
#include <stdlib.h>

_Thread_local unsigned am_cores_chk_waits;
_Thread_local unsigned am_cores_chk_locked;

void am_cores_check_fail(const char *what)
{
    fprintf(stderr, "AM_CORES_CHECK FAILED: %s\n", what);
    fflush(stderr);
    abort();
}
#endif

/* D4.4 (R0542, ADR-0081 D1, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."): replay ONE record -
 * the serial replayed_serial + 1 - and return 1; return 0 when none is pending (replayed_serial >= pub). Never waits. The slot of serial s
 * is pool[(s - 1) mod pool_n] (am_bus.c's round robin from serial 1 at slot 0), so serial r + 1 is pool[r mod pool_n]. pub's acquire
 * orders the record's bytes (written by core 0 before its release store; the digests are included only while a line is attached, R0562 ADR-0066 A2 - `closed` carries the order) before this read; the slot is not reused
 * before replayed_serial passes it (D4.5). The cursor is replayed_serial itself, loaded at every call (D3.2 a; mutant 12). */
unsigned am_cores_worker_step(am_cores_t *c)
{
    struct am_denise *den = c->den;
    uint64_t r = atomic_load_explicit(&den->replayed_serial, memory_order_acquire);
    uint64_t p = atomic_load_explicit(&c->P.pub, memory_order_acquire);
    const am_den_record_t *rec;

    if (r >= p) {
        return 0u;
    }
    rec = &c->pool[r % c->pool_n];
#ifdef AM_CORES_CHECK
    if (rec->serial != r + 1u || !rec->closed) {
        am_cores_check_fail("D4.4: the slot of serial replayed_serial + 1 does not hold that closed record");
    }
#endif
    den->lock_me = 2u;   /* the holder the collision lock names while this core replays (D5.2); Denise's private image */
    if (rec->reset_only) {
        am_denise_process_reset_only(den, rec);
    } else {
        (void)am_denise_replay(den, rec);
    }
    return 1u;
}

/* D4.4: replay serials replayed_serial + 1 .. pub, then return the number replayed - the loop of am_cores_worker_step (R0542, ADR-0081
 * D1.2: the same loads, in the same order, at every iteration). */
unsigned am_cores_worker_run(am_cores_t *c)
{
    unsigned n = 0u;

    while (am_cores_worker_step(c) != 0u) {
        n++;
    }
    return n;
}

void am_lock_take(_Atomic uint32_t *lock, uint32_t me)
{
#ifdef AM_CORES_CHECK
    if (am_cores_chk_waits != 0u) {
        am_cores_check_fail("P2: the collision lock is taken inside a wait");
    }
#endif
    for (;;) {
        uint32_t z = 0u;
        if (atomic_compare_exchange_strong_explicit(lock, &z, me, memory_order_acquire, memory_order_relaxed)) {
            break;
        }
    }
#ifdef AM_CORES_CHECK
    am_cores_chk_locked = me;
#endif
}

int am_lock_try(_Atomic uint32_t *lock, uint32_t me, uint32_t *seen)
{
    uint32_t z = 0u;
#ifdef AM_CORES_CHECK
    if (am_cores_chk_waits != 0u && am_cores_chk_waits != 1u) {
        am_cores_check_fail("P2: the collision lock is tried inside a wait other than the lock's own");
    }
#endif
    if (atomic_compare_exchange_strong_explicit(lock, &z, me, memory_order_acquire, memory_order_relaxed)) {
#ifdef AM_CORES_CHECK
        am_cores_chk_locked = me;
#endif
        return 1;
    }
    *seen = z;
    return 0;
}

void am_lock_drop(_Atomic uint32_t *lock)
{
#ifdef AM_CORES_CHECK
    if (am_cores_chk_waits != 0u) {
        am_cores_check_fail("P2: the collision lock is dropped inside a wait (it was held across one)");
    }
    am_cores_chk_locked = 0u;
#endif
    atomic_store_explicit(lock, 0u, memory_order_release);
}

const char *am_cores_wait_name(unsigned name)
{
    static const char *const names[AM_CORES_W_N] = {
        "none", "fq", "merge", "wrap", "drain-reset", "drain-sink", "drain-switch", "quiesce", "lock"
    };
    return name < AM_CORES_W_N ? names[name] : "?";
}
#endif /* AM_CORES */
