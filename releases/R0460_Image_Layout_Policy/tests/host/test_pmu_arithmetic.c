/*
 * test_pmu_arithmetic.c — R0460, ADR-0057 D2: the PMU reading's arithmetic,
 * host-checked.
 *
 * WHY IT EXISTS. On 2026-09-04 this project printed six counters that
 * looked plausible and were residues modulo 2^32, and it cost a research
 * session (research/RealTime_Fidelity_Recovery/attribution.md 7.4). The
 * repair is wrap counting, and the wrap arithmetic is the one part of the
 * instrument that can be checked without a board — so it is factored into
 * pure inline functions in am_pmu_rpi4.h, and this test checks them,
 * including at the magnitudes the sitting will actually see.
 */
#include <stdio.h>
#include <stdint.h>

#include "am_pmu_rpi4.h"

static int g_checks;
static int g_failures;

static void eq(uint64_t got, uint64_t want, const char *what)
{
    g_checks++;
    if (got != want) {
        g_failures++;
        printf("  [FAIL] %s: got %llu, want %llu\n", what,
               (unsigned long long)got, (unsigned long long)want);
    }
}

int main(void)
{
    const uint64_t k_cycles = 16600000000ull;   /* ~11.1 s at 1.5 GHz */
    uint64_t inst;

    printf("=== R0460 / ADR-0057: the PMU reading's arithmetic ===\n");

    /* 1. The wrap total. */
    eq(am_pmu_total(0u, 0u), 0u, "an empty counter");
    eq(am_pmu_total(1234u, 0u), 1234u, "no wrap is the register itself");
    eq(am_pmu_total(0u, 1u), 4294967296ull, "one wrap is 2^32");
    eq(am_pmu_total(0xFFFFFFFFu, 7u), 0xFFFFFFFFull + (7ull << 32),
       "the register plus seven wraps");

    /* 2. The sitting's own magnitude: INST_RETIRED at IPC 2.16 over an
     *    11.1 s run is ~3.6e10, which is eight wraps. This is exactly the
     *    case the 2026-09-04 reading got wrong. */
    inst = am_pmu_total(0x5D2F1400u, 8u);
    eq(inst, 0x5D2F1400ull + (8ull << 32), "eight wraps of INST_RETIRED");
    g_checks++;
    if (inst < 34000000000ull || inst > 36000000000ull) {
        g_failures++;
        printf("  [FAIL] the eight-wrap total is not of the expected order\n");
    }

    /* 3. The rates the pre-declared rule reads. */
    eq(am_pmu_ipc_x100(inst, k_cycles), (inst * 100u) / k_cycles,
       "IPC in hundredths");
    g_checks++;
    if (am_pmu_ipc_x100(inst, k_cycles) < 150u
            || am_pmu_ipc_x100(inst, k_cycles) > 300u) {
        g_failures++;
        printf("  [FAIL] IPC out of the plausible 1.5-3.0 band\n");
    }
    eq(am_pmu_per_1k_x100(245u, inst), (245ull * 100000u) / inst,
       "L1I misses per 1,000 instructions, in hundredths");
    eq(am_pmu_pct_x100(83ull, 10000ull), 83ull,
       "0.83 % expressed in hundredths of a percent");

    /* 4. A lost wrap is exactly what the IPC check must catch: the same
     *    run read WITHOUT its eight wraps gives an implausible IPC. */
    g_checks++;
    if (am_pmu_ipc_x100(am_pmu_total(0x5D2F1400u, 0u), k_cycles) >= 50u) {
        g_failures++;
        printf("  [FAIL] a lost wrap would not be caught by the IPC check\n");
    }

    /* 5. Empty denominators never divide by zero. */
    eq(am_pmu_ipc_x100(1000u, 0u), 0u, "no cycles");
    eq(am_pmu_per_1k_x100(1000u, 0u), 0u, "no instructions");
    eq(am_pmu_pct_x100(1000u, 0u), 0u, "no branches predicted");

    printf("checks=%d failures=%d\n", g_checks, g_failures);
    if (g_failures != 0) {
        printf("FAIL\n");
        return 1;
    }
    printf("PASS\n");
    return 0;
}
