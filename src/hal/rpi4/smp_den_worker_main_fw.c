/*
 * smp_den_worker_main_fw.c - R0542 (ADR-0081 D3.1, D13, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a;
 * A-Q3 c."; Francesco's Q5 (a)): THE FORCED-WAIT WRAPPER, the one C function core 1's assembly loop calls in image W (sitting (b) boots
 * 3-4). Before EACH am_cores_worker_step call it spins on CNTPCT_EL0 for d = lfsr % 4,697 ticks: 2^17 cycles is 4,696.2 ticks of the
 * 54 MHz counter (1 tick = 27.91 cycles), so the delay spans 0 to 131,065 cycles, mean 43.5 us, 1.36 times a measured replay - core 1 is the
 * slower side and core 0's full-queue and wrap waits must run (ADR-0080 D14; the pair is valid only if fqw > 0 and wws > 0, A-Q3 (c)).
 * One more delay precedes the terminating call of each run: the delay count is the number of step calls.
 *
 * The LFSR is fixed (D13.3): 32-bit Galois, right shift, feedback mask 0x80200003 (x^32 + x^22 + x^2 + x + 1), seed 0x0000ACE1, one step
 * per draw, d = state % 4,697 after the step; period 2^32 - 1; the first eight delays 2093 4494 2247 4569 1033 3962 3082 2640. The SEQUENCE
 * is fixed, the stream is not claimed to be (the number of calls depends on the schedule).
 *
 * [Amended by ADR-0081 Amendment A1 (R0542), RATIFIED by Francesco 2026-10-12 ("R0542 A1: A1-Q1 sì a tutti i gruppi; A1-Q2 a; A1-Q4 a."),
 * D19, D18; Amends A1-2, A1-8, A1-15 to A1-18.] THE HOLD, before the delay (which is kept unchanged): at the top of each iteration fw_hold
 * reads pub and replayed_serial (acquire loads of am_cores_t cells, writing nothing: A1-15, A1-16) and, only if pub has moved since the
 * previous iteration and the lag pub - replayed_serial is at least FW_HOLD_TRIG (4), holds core 1 until the first of: (a) the queue is full
 * (lag >= pool_n: core 0 is in, or entering, the full-queue wait of bus_den_open; at the image's working depth AM_DEN_DEPTH = 32), (b) pub has
 * been still for FW_HOLD_QUIET ticks (200 us: core 0 waits for core 1 elsewhere), (c) FW_HOLD_MAX ticks (5 ms) since the hold began. For
 * core-0 waits other than the full queue only (b) frees core 1: a timer-bounded wait accepted for the W test image only (A1-Q4 (a);
 * R-FW-HOLD). replayed_serial is not re-read inside the hold: core 1 alone advances it in W and it replays nothing while holding. The
 * constants are plain defines - no override knob, no statistics counter in the image (D19.8); a host test that needs another value or a
 * count compiles a configure-time copy and says so. The hold's state and the LFSR's are one 64-byte block of core 1's own (D19.7, N12).
 *
 * W4's include set; W9 rule 9: every function here but smp_den_worker_main is static inline always_inline (never a call target), and the one
 * system register named is cntpct_el0 (W9 rule 1).
 */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"
#include "aminds/am_denise.h"

#define FW_LFSR_SEED  0x0000ACE1u   /* ADR-0081 D13.3 */
#define FW_LFSR_MASK  0x80200003u   /* x^32 + x^22 + x^2 + x + 1, right-shift Galois form */
#define FW_DELAY_MOD  4697u         /* ceil(2^17 cycles / 27.91 cycles a tick) */
#define FW_HOLD_TRIG  4u            /* A1 D19.2: the lag (published, not yet replayed) that starts a hold; a 2-line step cannot reach it */
#define FW_HOLD_QUIET 10800u        /* A1 D19.2: ticks without a new publication that end a hold (200 us, about 4 core-0 lines) */
#define FW_HOLD_MAX   270000u       /* A1 D19.2: ticks, the bound of one hold (5 ms = Delta / 20; 28 lines to fill at 100 us is 2.8 ms) */

/* core 1's own state, alone in a 64-byte line (A1 D19.7, N12; ADR-0081 D9.2's rule for the K image's equivalents): the LFSR and pub as the
 * previous iteration saw it. The alignment is on the TYPE (the attribute after the closing brace), so the object's size is rounded to 64 and
 * nothing else shares the line; on the declarator it would align the object only (sizeof 16). */
static struct { uint32_t lfsr; uint64_t pprev; } __attribute__((aligned(64))) g_fw = { FW_LFSR_SEED, 0u };
_Static_assert(sizeof g_fw == 64u, "A1 D19.7: the forced-wait wrapper's state is one 64-byte block");

static inline __attribute__((always_inline)) uint32_t lfsr_next(void)
{
    uint32_t x = g_fw.lfsr;

    x = (x >> 1) ^ ((0u - (x & 1u)) & FW_LFSR_MASK);
    g_fw.lfsr = x;
    return x;
}

static inline __attribute__((always_inline)) uint64_t cntpct(void)
{
    uint64_t v;

    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory");
    return v;
}

/* A1 D19.1: while the queue is building, hold core 1 back until it is full (core 0 then waits in bus_den_open), core 0 stops publishing,
 * or the bound */
static inline __attribute__((always_inline)) void fw_hold(am_cores_t *c)
{
    uint64_t p = atomic_load_explicit(&c->P.pub, memory_order_acquire);
    const uint64_t r = atomic_load_explicit(&c->den->replayed_serial, memory_order_acquire);
    const int moved = p != g_fw.pprev;
    uint64_t t0, tq, plast;

    g_fw.pprev = p;
    if (!moved || p <= r || p - r < FW_HOLD_TRIG) {
        return;
    }
    t0 = cntpct();
    tq = t0;
    plast = p;
    for (;;) {
        const uint64_t now = cntpct();

        p = atomic_load_explicit(&c->P.pub, memory_order_acquire);
        if (p - r >= (uint64_t)c->pool_n) {
            break;   /* exit (a): the queue is full */
        }
        if (p != plast) {
            plast = p;
            tq = now;
        } else if (now - tq >= FW_HOLD_QUIET) {
            break;   /* exit (b): pub still for the quiet time */
        }
        if (now - t0 >= FW_HOLD_MAX) {
            break;   /* exit (c): the bound */
        }
    }
}

void smp_den_worker_main(am_cores_t *c)
{
    for (;;) {
        fw_hold(c);
        const uint64_t d = (uint64_t)(lfsr_next() % FW_DELAY_MOD);
        const uint64_t t = cntpct();

        while (cntpct() - t < d) {
        }
        if (am_cores_worker_step(c) == 0u) {
            break;
        }
    }
}
