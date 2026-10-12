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
 * W4's include set; W9 rule 9: every function here but smp_den_worker_main is static inline always_inline (never a call target), and the one
 * system register named is cntpct_el0 (W9 rule 1). The LFSR's state is core 1's own static.
 */
#include <stdint.h>
#include <stddef.h>
#include "aminds/am_cores.h"

#define FW_LFSR_SEED  0x0000ACE1u   /* ADR-0081 D13.3 */
#define FW_LFSR_MASK  0x80200003u   /* x^32 + x^22 + x^2 + x + 1, right-shift Galois form */
#define FW_DELAY_MOD  4697u         /* ceil(2^17 cycles / 27.91 cycles a tick) */

static uint32_t g_fw_lfsr = FW_LFSR_SEED;

static inline __attribute__((always_inline)) uint32_t lfsr_next(void)
{
    uint32_t x = g_fw_lfsr;

    x = (x >> 1) ^ ((0u - (x & 1u)) & FW_LFSR_MASK);
    g_fw_lfsr = x;
    return x;
}

static inline __attribute__((always_inline)) uint64_t cntpct(void)
{
    uint64_t v;

    __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(v) :: "memory");
    return v;
}

void smp_den_worker_main(am_cores_t *c)
{
    for (;;) {
        const uint64_t d = (uint64_t)(lfsr_next() % FW_DELAY_MOD);
        const uint64_t t = cntpct();

        while (cntpct() - t < d) {
        }
        if (am_cores_worker_step(c) == 0u) {
            break;
        }
    }
}
