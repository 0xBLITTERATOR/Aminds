/*
 * am_pmu_rpi4.c - see am_pmu_rpi4.h. Two parts: the SHIPPED measurement
 * API (ADR-0057 D2), and the research-only engine-profile cycle source
 * that was here before it.
 *
 * Register facts (ARMv8-A PMUv3, as implemented on the A72, TRM r0p3):
 *   PMEVTYPERn_EL0 event selector; P (bit 31) and U (bit 30) must be 0 or
 *                  the counter excludes the level the machine runs at.
 *                  Written directly - PMSELR_EL0 selects for
 *                  PMXEVTYPER_EL0 and is not needed.
 *   PMCNTENSET_EL0 bits 0-5 enable the event counters, bit 31 the cycle
 *                  counter.
 *   PMOVSCLR_EL0   "RW 32-bit Performance Monitors Overflow Flag Status
 *                  Register": one bit per counter, write-1-to-clear.
 *   PMCCFILTR_EL0  cycle-counter filter; 0 = count at EL1.
 *   PMCR_EL0       E (0) enable, P (1) reset the event counters, C (2)
 *                  reset the cycle counter, LC (6) "Long cycle count
 *                  enable. Selects which PMCCNTR_EL0 bit generates an
 *                  overflow recorded in PMOVSR[31]" - with LC = 1 that is
 *                  bit 63. Whether the counter COUNTS past 2^32 with
 *                  LC = 0 is an architectural question for DDI 0487,
 *                  which R0460 did not consult: LC is set, and bit 31 is
 *                  watched as a diagnostic that VOIDS rather than
 *                  corrects (ADR-0057 D2.2; Gate 2 attempt 3, C-7/C-8).
 *   PMCR_EL0.N     the implemented counter count; at Non-secure EL1 it
 *                  reads back MDCR_EL2.HPMN, so printing it discharges
 *                  the HPMN assumption on the board.
 * Accessible from EL1 unless EL2 traps them (MDCR_EL2.TPM/TPMCR); boot.S
 * clears those two bits in EVERY build, because this API ships
 * (ADR-0057 D2.5, amending ADR-0008).
 */
#include "am_pmu_rpi4.h"
#include "aminds/am_engine_profile.h"

/* ---------------------------------------------------------------- */
/* The shipped measurement API.                                      */
/* ---------------------------------------------------------------- */

static const uint32_t k_pmu_events[AM_PMU_RPI4_COUNTERS] = {
    AM_PMU_EV_INST_RETIRED,
    AM_PMU_EV_L1I_CACHE_REFILL,
    AM_PMU_EV_L1I_CACHE,
    AM_PMU_EV_BR_MIS_PRED,
    AM_PMU_EV_BR_PRED,
    AM_PMU_EV_L1D_CACHE_REFILL
};

static uint32_t g_wraps[AM_PMU_RPI4_COUNTERS];
static uint32_t g_cycle_flag;
static int      g_begun;

static inline uint64_t pmu_cycles(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, pmccntr_el0" : "=r"(v) : : "memory");
    return v;
}

static uint64_t pmu_read_ctr(unsigned n)
{
    uint64_t v = 0u;

    switch (n) {
    case 0u: __asm__ volatile("mrs %0, pmevcntr0_el0" : "=r"(v)); break;
    case 1u: __asm__ volatile("mrs %0, pmevcntr1_el0" : "=r"(v)); break;
    case 2u: __asm__ volatile("mrs %0, pmevcntr2_el0" : "=r"(v)); break;
    case 3u: __asm__ volatile("mrs %0, pmevcntr3_el0" : "=r"(v)); break;
    case 4u: __asm__ volatile("mrs %0, pmevcntr4_el0" : "=r"(v)); break;
    case 5u: __asm__ volatile("mrs %0, pmevcntr5_el0" : "=r"(v)); break;
    default: break;
    }
    return v & 0xFFFFFFFFu;
}

static void pmu_set_type(unsigned n, uint32_t ev)
{
    uint64_t v = (uint64_t)ev;   /* P = U = 0 by construction */

    switch (n) {
    case 0u: __asm__ volatile("msr pmevtyper0_el0, %0" : : "r"(v) : "memory"); break;
    case 1u: __asm__ volatile("msr pmevtyper1_el0, %0" : : "r"(v) : "memory"); break;
    case 2u: __asm__ volatile("msr pmevtyper2_el0, %0" : : "r"(v) : "memory"); break;
    case 3u: __asm__ volatile("msr pmevtyper3_el0, %0" : : "r"(v) : "memory"); break;
    case 4u: __asm__ volatile("msr pmevtyper4_el0, %0" : : "r"(v) : "memory"); break;
    case 5u: __asm__ volatile("msr pmevtyper5_el0, %0" : : "r"(v) : "memory"); break;
    default: break;
    }
}

static void pmu_reset_counters(void)
{
    uint64_t v;

    __asm__ volatile("mrs %0, pmcr_el0" : "=r"(v));
    v |= (1ull << 1) | (1ull << 2);        /* P | C */
    __asm__ volatile("msr pmcr_el0, %0" : : "r"(v) : "memory");
    __asm__ volatile("isb" : : : "memory");
}

#ifdef AMINDS_SMP_BARRIER
/* R0536 (ADR-0075 D9): one reading of the cycle counter for a per-sample bracket - ISB on each side, so that no earlier instruction is
 * still in flight when it is read and no later one is issued before. Compiled only under AMINDS_SMP_BARRIER; every PMU access stays here. */
uint64_t am_pmu_rpi4_cycles_sync(void)
{
    uint64_t v;

    __asm__ volatile("isb\n\tmrs %0, pmccntr_el0\n\tisb" : "=r"(v) : : "memory");
    return v;
}

#endif
int am_pmu_rpi4_begin(void)
{
    uint64_t v;
    unsigned i;
    uint64_t c0;
    uint64_t before[AM_PMU_RPI4_COUNTERS];
    volatile unsigned spin;
    int ok = 1;

    for (i = 0u; i < AM_PMU_RPI4_COUNTERS; i++) {
        g_wraps[i] = 0u;
    }
    g_cycle_flag = 0u;

    /* Stop, programme, clear stale flags, enable. */
    __asm__ volatile("mrs %0, pmcr_el0" : "=r"(v));
    v &= ~(uint64_t)1u;                    /* E = 0 */
    __asm__ volatile("msr pmcr_el0, %0" : : "r"(v) : "memory");
    for (i = 0u; i < AM_PMU_RPI4_COUNTERS; i++) {
        pmu_set_type(i, k_pmu_events[i]);
    }
    __asm__ volatile("msr pmccfiltr_el0, xzr" : : : "memory");
    v = 0xFFFFFFFFull;
    __asm__ volatile("msr pmovsclr_el0, %0" : : "r"(v) : "memory");
    v = 0x8000003Full;                     /* six counters + the cycle counter */
    __asm__ volatile("msr pmcntenset_el0, %0" : : "r"(v) : "memory");
    __asm__ volatile("mrs %0, pmcr_el0" : "=r"(v));
    v |= (1ull << 0) | (1ull << 1) | (1ull << 2) | (1ull << 6);   /* E|P|C|LC */
    __asm__ volatile("msr pmcr_el0, %0" : : "r"(v) : "memory");
    __asm__ volatile("isb" : : : "memory");

    /* The probe: the counters that MUST advance are the cycle counter and
     * the three that count something on any instruction stream. A zero on
     * a refill or a mispredict counter over this spin is a reading, not a
     * failure (ADR-0057 D2.4; Gate 2 attempt 2, N-3). */
    c0 = pmu_cycles();
    for (i = 0u; i < AM_PMU_RPI4_COUNTERS; i++) {
        before[i] = pmu_read_ctr(i);
    }
    for (spin = 0u; spin < 10000u; spin++) {
    }
    if (pmu_cycles() <= c0) {
        ok = 0;
    }
    if (pmu_read_ctr(0u) <= before[0]) {   /* INST_RETIRED */
        ok = 0;
    }
    if (pmu_read_ctr(2u) <= before[2]) {   /* L1I_CACHE */
        ok = 0;
    }
    if (pmu_read_ctr(4u) <= before[4]) {   /* BR_PRED */
        ok = 0;
    }

    /* Re-zero, so the probe's own spin is not inside the run's totals. */
    pmu_reset_counters();
    v = 0xFFFFFFFFull;
    __asm__ volatile("msr pmovsclr_el0, %0" : : "r"(v) : "memory");
    g_begun = ok;
    return ok;
}

void am_pmu_rpi4_poll(void)
{
    uint64_t ovs;
    unsigned i;

    if (!g_begun) {
        return;
    }
    __asm__ volatile("mrs %0, pmovsclr_el0" : "=r"(ovs) : : "memory");
    if ((ovs & 0x8000003Full) == 0ull) {
        return;
    }
    for (i = 0u; i < AM_PMU_RPI4_COUNTERS; i++) {
        if ((ovs & (1ull << i)) != 0ull) {
            g_wraps[i]++;
        }
    }
    if ((ovs & (1ull << 31)) != 0ull) {
        g_cycle_flag++;        /* a diagnostic; never added to the total */
    }
    ovs &= 0x8000003Full;
    __asm__ volatile("msr pmovsclr_el0, %0" : : "r"(ovs) : "memory");
}

int am_pmu_rpi4_snapshot(uint64_t *cycles, uint64_t event[AM_PMU_RPI4_COUNTERS])
{
    uint64_t ovs;
    unsigned i;

    if (!g_begun || cycles == NULL || event == NULL) {
        return 0;
    }
    do {
        am_pmu_rpi4_poll();
        *cycles = pmu_cycles();
        for (i = 0u; i < AM_PMU_RPI4_COUNTERS; i++) {
            event[i] = am_pmu_total((uint32_t)pmu_read_ctr(i), g_wraps[i]);
        }
        __asm__ volatile("mrs %0, pmovsclr_el0" : "=r"(ovs) : : "memory");
    } while ((ovs & 0x8000003Full) != 0ull);
    return (g_cycle_flag == 0u) ? 1 : 0;
}

uint32_t am_pmu_rpi4_wraps(unsigned i)
{
    return (i < AM_PMU_RPI4_COUNTERS) ? g_wraps[i] : 0u;
}

void am_pmu_rpi4_end(am_pmu_rpi4_reading_t *out)
{
    uint64_t v;
    unsigned i;

    if (out == NULL) {
        return;
    }
    am_pmu_rpi4_poll();          /* one last look before stopping */
    out->cycles = pmu_cycles();
    __asm__ volatile("mrs %0, pmcr_el0" : "=r"(v));
    out->n = (uint32_t)((v >> 11) & 0x1Fu);
    v &= ~(uint64_t)1u;          /* E = 0: stop */
    __asm__ volatile("msr pmcr_el0, %0" : : "r"(v) : "memory");
    __asm__ volatile("isb" : : : "memory");
    for (i = 0u; i < AM_PMU_RPI4_COUNTERS; i++) {
        out->event[i] = am_pmu_total((uint32_t)pmu_read_ctr(i), g_wraps[i]);
        out->wraps[i] = g_wraps[i];
    }
    out->cycle_flag = g_cycle_flag;
    __asm__ volatile("mrs %0, pmceid0_el0" : "=r"(v));
    out->pmceid0 = (uint32_t)v;
    __asm__ volatile("mrs %0, pmceid1_el0" : "=r"(v));
    out->pmceid1 = (uint32_t)v;
    __asm__ volatile("mrs %0, midr_el1" : "=r"(v));
    out->midr = v;
    __asm__ volatile("mrs %0, cntfrq_el0" : "=r"(v));
    out->cntfrq = v;
    out->valid = g_begun && (g_cycle_flag == 0u);
    out->temp_mC = 0u;
    out->throttled = 0u;
    out->health_ok = 0;
}

/* ---------------------------------------------------------------- */
/* The research-only engine-profile cycle source, unchanged.         */
/* ---------------------------------------------------------------- */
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
