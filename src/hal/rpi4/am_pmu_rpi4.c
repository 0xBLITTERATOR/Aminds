/*
 * am_pmu_rpi4.c - Cortex-A72 PMU cycle counter for the per-engine profile
 * research instrument. See am_pmu_rpi4.h and aminds/am_engine_profile.h.
 *
 * Register facts (ARMv8-A PMUv3, as implemented on the A72):
 *   PMCCFILTR_EL0  cycle-counter filter; 0 = count at EL1 (P=0), not
 *                  excluded anywhere the machine runs.
 *   PMCNTENSET_EL0 bit 31 (C) enables the cycle counter.
 *   PMCR_EL0       E (bit 0) enables counting; P (bit 1) resets the event
 *                  counters; C (bit 2) resets the cycle counter; LC (bit 6)
 *                  makes the cycle counter overflow at 64 bits - required:
 *                  a 30 s run at 1.5 GHz is 4.5e10 cycles, past 2^32.
 *   PMCCNTR_EL0    the counter.
 * Accessible from EL1 unless EL2 traps them (MDCR_EL2.TPM/TPMCR); boot.S
 * clears those two bits in this build before dropping to EL1.
 */
#include "am_pmu_rpi4.h"
#include "aminds/am_engine_profile.h"

#ifdef AM_ENGINE_PROFILE

static inline uint64_t read_pmccntr(void)
{
    uint64_t v;

    /* "memory" makes each read a compiler barrier, so the engine call a
     * BEGIN/END pair brackets cannot be scheduled across either read. */
    __asm__ volatile("mrs %0, pmccntr_el0" : "=r"(v) : : "memory");
    return v;
}

uint64_t am_pmu_rpi4_cycles(void)
{
    return read_pmccntr();
}

/* The model's cycle source. A real function at the source level so that
 * src/machine never contains the mrs (ADR-0008); whatever the link-time
 * optimiser does with it, the CAL slot measures the resulting fixed cost
 * and the reporter subtracts it. */
uint64_t am_engine_prof_now(void)
{
    return read_pmccntr();
}

int am_pmu_rpi4_enable(void)
{
    uint64_t v;
    uint64_t a;
    uint64_t b;
    volatile unsigned spin;

    __asm__ volatile("msr pmccfiltr_el0, xzr" : : : "memory");
    v = 1ull << 31;
    __asm__ volatile("msr pmcntenset_el0, %0" : : "r"(v) : "memory");
    __asm__ volatile("mrs %0, pmcr_el0" : "=r"(v));
    v |= (1ull << 0) | (1ull << 1) | (1ull << 2) | (1ull << 6);
    __asm__ volatile("msr pmcr_el0, %0" : : "r"(v) : "memory");
    __asm__ volatile("isb" : : : "memory");

    /* Probe: it must advance across a spin the compiler cannot remove. */
    a = read_pmccntr();
    for (spin = 0u; spin < 10000u; spin++) {
    }
    b = read_pmccntr();
    return (b > a) ? 1 : 0;
}

#endif /* AM_ENGINE_PROFILE */
