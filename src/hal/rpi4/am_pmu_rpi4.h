/*
 * am_pmu_rpi4.h - the Cortex-A72's performance counters, as Aminds' own
 * measurement apparatus (ADR-0057 D2, RATIFIED 2026-09-12; the normative
 * sequence is releases/R0460_Image_Layout_Policy/specs/pmu_instrument.md).
 *
 * TWO THINGS LIVE HERE, and they ship differently:
 *  - the MEASUREMENT API below (begin/poll/end), which is compiled into
 *    EVERY image, because R0460's whole subject is the image's layout and
 *    a measurement image whose layout differs from the shipped one would
 *    measure the wrong thing (ADR-0057 D6.1 and alternative (F));
 *  - the per-engine profile's cycle source (am_engine_prof_now), which
 *    stays behind AM_ENGINE_PROFILE and does NOT ship.
 *
 * Core-specific (ARMv8 PMUv3 on the BCM2711's A72) and confined to
 * src/hal/rpi4 per ADR-0008: every mrs/msr of the PMU is in this file and
 * in boot.S, and a source-level check asserts it.
 *
 * WHY THE WRAP COUNTING. The event counters are 32-bit ("RW 32-bit
 * Performance Monitors Event Count Registers", Cortex-A72 TRM r0p3), and
 * at this board's measured IPC of 2.16 at ~1.5 GHz INST_RETIRED reaches
 * 2^32 in about 1.33 s. On 2026-09-04 this project printed six counters
 * that looked plausible and were residues modulo 2^32, and it cost a
 * research session (research/RealTime_Fidelity_Recovery/attribution.md
 * 7.4). Every wrap is therefore counted through PMOVSCLR_EL0 and printed
 * beside its counter; a counter printed without its wrap count is
 * unreadable.
 */
#ifndef AMINDS_HAL_RPI4_AM_PMU_RPI4_H
#define AMINDS_HAL_RPI4_AM_PMU_RPI4_H

#include <stddef.h>
#include <stdint.h>

/* The six events, in counter order (ADR-0057 D2.3): two measured pairs and
 * two singletons, so that the rule reads RATES and not raw counts. */
#define AM_PMU_RPI4_COUNTERS   6u
#define AM_PMU_EV_INST_RETIRED      0x08u   /* counter 0: the denominator */
#define AM_PMU_EV_L1I_CACHE_REFILL  0x01u   /* counter 1 */
#define AM_PMU_EV_L1I_CACHE         0x14u   /* counter 2: its denominator */
#define AM_PMU_EV_BR_MIS_PRED       0x10u   /* counter 3 */
#define AM_PMU_EV_BR_PRED           0x12u   /* counter 4: its denominator */
#define AM_PMU_EV_L1D_CACHE_REFILL  0x03u   /* counter 5 */
#ifdef AM_CORES_K_PROBE
/* [R0558, ADR-0085 Amendment A3 (S1), RATIFIED by Francesco 2026-11-14, "R0558: L1 c0, L2 5, A3 a"]: in the S1 research image ONLY, counter 1 counts
 * L2D_CACHE_REFILL (0x17: Arm Cortex-A72 TRM r0p3 Table 11-24; Arm ARM DDI 0487 M.d D14.1) instead of L1I_CACHE_REFILL. Counter 2 stays L1I_CACHE and
 * the probe of am_pmu_rpi4_begin is unchanged (ADR-0057 D2.4: cycles, counters 0, 2 and 4 must advance; counter 1 is not a condition). */
#define AM_PMU_EV_L2D_CACHE_REFILL  0x17u   /* counter 1 under AM_CORES_K_PROBE */
#endif

typedef struct am_pmu_rpi4_reading {
    int      valid;          /* 0 = the probe failed: the reading is VOID */
    uint64_t cycles;         /* the raw 64-bit PMCCNTR_EL0 read */
    uint32_t cycle_flag;     /* PMOVSCLR bit 31 count: a DIAGNOSTIC. With
                              * LC = 1 it must read 0; if it does not, the
                              * reading is void. It is NEVER added to
                              * `cycles` (Gate 2 attempt 3, C-8). */
    uint64_t event[AM_PMU_RPI4_COUNTERS];   /* counter + (wraps << 32) */
    uint32_t wraps[AM_PMU_RPI4_COUNTERS];
    uint32_t n;              /* PMCR_EL0.N - at NS-EL1 this reads back
                              * MDCR_EL2.HPMN, so it is also the HPMN
                              * check, performed rather than assumed */
    uint32_t pmceid0;
    uint32_t pmceid1;
    uint64_t midr;           /* the core's revision, recorded not assumed */
    uint64_t cntfrq;
    uint32_t temp_mC;        /* from the board's health query */
    uint32_t throttled;
    int      health_ok;      /* 0 = the mailbox did not reply: VOID */
} am_pmu_rpi4_reading_t;

/*
 * THE ARITHMETIC, PURE. These are the only calculations the reading
 * involves, and they are here - header-inline, no register access - so
 * that the host test can check them (R0460's Gate 3; the register access
 * is target-only, the arithmetic is not).
 */

/* A counter's true total: the 32-bit register plus one 2^32 per wrap. */
static inline uint64_t am_pmu_total(uint32_t counter, uint32_t wraps)
{
    return (uint64_t)counter + ((uint64_t)wraps << 32);
}

/* Instructions per cycle, in hundredths. 0 when the reading is empty. */
static inline uint64_t am_pmu_ipc_x100(uint64_t inst, uint64_t cycles)
{
    return (cycles != 0u) ? (inst * 100u) / cycles : 0u;
}

/* Misses per 1,000 instructions, in hundredths. */
static inline uint64_t am_pmu_per_1k_x100(uint64_t events, uint64_t inst)
{
    return (inst != 0u) ? (events * 100000u) / inst : 0u;
}

/* A share of a denominator, in hundredths of a percent (mispredicts). */
static inline uint64_t am_pmu_pct_x100(uint64_t part, uint64_t whole)
{
    return (whole != 0u) ? (part * 10000u) / whole : 0u;
}

/*
 * Programme the six counters and the cycle counter, reset, enable, probe,
 * re-zero, and read the identification registers. Returns 1 when the
 * counters that MUST advance did - PMCCNTR_EL0, INST_RETIRED, L1I_CACHE,
 * BR_PRED - and 0 otherwise. A zero on L1I_CACHE_REFILL, BR_MIS_PRED or
 * L1D_CACHE_REFILL over the probe's short spin is a legitimate reading on
 * a healthy board and is NOT a failure. A 0 VOIDS the reading, and the
 * caller prints it as void rather than printing numbers.
 */
int am_pmu_rpi4_begin(void);

/*
 * Poll PMOVSCLR_EL0, accumulate one wrap per counter that overflowed, and
 * clear the flags. Called at the timed guest's line boundaries - about
 * 0.63 s apart at the slowest image, against a 1.33 s wrap period, a 2.1x
 * margin - and never inside am_machine_step or src/machine.
 *
 * R0532 (ADR-0072 A2.D2, amending ADR-0057 D2.2): the Kickstart stage ALSO
 * polls at every line boundary of its own step loop (guest.c, inside
 * `if (b & AM_LINE_WATCH_LINE)`), so that the gap between two polls is one
 * line plus the longest step - 12.8 ms of machine time at the 45,210-CCK
 * step seen on the board - against the 1.33 s wrap period. The R0375 stage's
 * twenty boundaries are unchanged.
 */
void am_pmu_rpi4_poll(void);

/*
 * R0532 A2.D2 (a): a NON-STOPPING reading for the Kickstart status line.
 * Polls the wraps, reads the cycle counter and the six event counters, and
 * re-reads PMOVSCLR_EL0: if a counter wrapped between the poll and the read
 * it counts the wrap and reads again, so the pair (counter, wraps) is
 * consistent. Returns 0 (the reading is VOID) when am_pmu_rpi4_begin() did
 * not succeed or the cycle counter's bit-31 flag count is non-zero (R0460's
 * rule). The totals are 64-bit: counter + (wraps << 32).
 */
int am_pmu_rpi4_snapshot(uint64_t *cycles, uint64_t event[AM_PMU_RPI4_COUNTERS]);

/* R0532 A2.D2: the wraps counted so far for event counter `i` (0..5), so that the status line prints
 * each counter beside its wrap count as ADR-0057 D2.2 requires; 0 for an out-of-range index. */
uint32_t am_pmu_rpi4_wraps(unsigned i);

/* Stop counting and latch the totals into `out`. */
void am_pmu_rpi4_end(am_pmu_rpi4_reading_t *out);
#ifdef AMINDS_SMP_BARRIER

/* R0536 (ADR-0075 D9): isb; mrs pmccntr_el0; isb - the barrier instrument's per-sample read. Compiled only under
 * AMINDS_SMP_BARRIER; its one caller is smp_bar.c. Declared here, beside its definition's unit, so the two are tied (m2). */
uint64_t am_pmu_rpi4_cycles_sync(void);
#endif

#ifdef AM_CORES_SWITCH
/*
 * R0542 (ADR-0081 D5, D10.5, RATIFIED by Francesco 2026-10-12, "R0542: A-Q1 sì a tutti i gruppi; A-Q2 a; A-Q3 c."; ADR-0079 W6; SPEC 6.2):
 * THE TRIPWIRE IMAGE'S PMU PIECES, compiled only into the K image (AMINDS_CORES_K defines AM_CORES_SWITCH). Every register access stays in
 * am_pmu_rpi4.c (ADR-0057 D2; tests/check_pmu_confinement.sh unchanged).
 *
 * am_pmu_rpi4_cycles_sync - core 0's field-end read of the cycle counter (isb; mrs pmccntr_el0; isb), R0536's read (ADR-0075 D9), the same
 * function the barrier image has under AMINDS_SMP_BARRIER; the two options are refused together (refusal (2)), so an image has one.
 *
 * THE WORKER PAIR - core 1's per-replay bracket, called by the K wrapper (smp_den_worker_main_k.c) around each am_cores_worker_step call.
 * Both are noinline so that they stay two named functions under -flto and W9 rule 1 can restrict the PMU registers to them; their helpers
 * are always_inline (W9 rule 4: no other function is reached). begin, on its FIRST call on the core, programs THAT core's PMU (the sequence
 * of am_pmu_rpi4_begin, with the six events 0x03 0x15 0x16 0x17 0x18 0x19 in counters 0-5) and runs the probe (a 64 KiB static buffer
 * streamed with loads; PMCCNTR_EL0, counter 0 (0x03) and counter 2 (0x16) must advance; a zero on the other four is a reading); then,
 * every call, it opens a bracket: isb; mrs CNTPCT_EL0, PMCCNTR_EL0 and the six counters; isb. read closes it the same way and returns the
 * differences (32-bit modular for the events: a replay is far below 2^32 of any). read returns 1 when the probe passed, 0 when it failed
 * - then `cycles` and `ev` are zero and only `ticks` is a reading (ADR-0081 D5.5: a failed probe voids core 1's PMU readings, never a
 * window). Core 1's PMU has never been programmed before this release (G0 F-K, R-PMU-CORE1): the probe's outcome is a sitting fact.
 *
 * `pmceid0` is an addition to SPEC 6.2's delta (R0542 Gate 3 part B, recorded): ADR-0081 D7.3 and D9.3 put core 1's PMCEID0 in the K cell
 * and on the [CK] 1 line, and the K wrapper names no register (W9 rule 9), so the pair hands it over in the delta (read once, at the
 * probe).
 */
#define AM_PMU_WORKER_EVENTS          6u
#define AM_PMU_WEV_L1D_CACHE_REFILL   0x03u   /* counter 0 - must advance in the probe */
#define AM_PMU_WEV_L1D_CACHE_WB       0x15u   /* counter 1 */
#define AM_PMU_WEV_L2D_CACHE          0x16u   /* counter 2 - must advance in the probe */
#define AM_PMU_WEV_L2D_CACHE_REFILL   0x17u   /* counter 3 */
#define AM_PMU_WEV_L2D_CACHE_WB       0x18u   /* counter 4 */
#define AM_PMU_WEV_BUS_ACCESS         0x19u   /* counter 5 */
/* the names-to-numbers pairing is by order in the TRM's table extraction: [inferred], as R0540 recorded (ADR-0081 D5.3) */
typedef struct am_pmu_worker_delta {
    uint64_t ticks;                          /* CNTPCT_EL0 (54 MHz) across the bracket: always a reading */
    uint64_t cycles;                         /* PMCCNTR_EL0 across the bracket; 0 when the probe failed */
    uint32_t ev[AM_PMU_WORKER_EVENTS];       /* the six events across the bracket; 0 when the probe failed */
    uint32_t pmceid0;                        /* this core's PMCEID0_EL0, read at the probe */
} am_pmu_worker_delta_t;
uint64_t am_pmu_rpi4_cycles_sync(void);
__attribute__((noinline)) void am_pmu_rpi4_worker_begin(void);
__attribute__((noinline)) int  am_pmu_rpi4_worker_read(am_pmu_worker_delta_t *d);

#endif
#ifdef AM_CORES_C0P
/* R0562 (specs/core0_probe.md section 4): the core-0 probe's one read, `isb; mrs pmccntr_el0`. Compiled only under AM_CORES_C0P; its one caller is core0_probe.h. */
uint64_t am_pmu_rpi4_c0p_now(void);
#endif
#ifdef AM_ENGINE_PROFILE
/* The per-engine profile's own cycle source. Research build only; it does
 * not ship with the measurement API above. */
int      am_pmu_rpi4_enable(void);
uint64_t am_pmu_rpi4_cycles(void);
#endif

#endif /* AMINDS_HAL_RPI4_AM_PMU_RPI4_H */
