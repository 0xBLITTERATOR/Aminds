/*
 * am_engine_profile.h - Research instrument (Roadmap Sec 6): per-engine,
 * per-CCK-class cycle profiling of am_chipset_tick.
 *
 * WHY IT EXISTS. RTF-3's pre-declared re-measure rule fired on 2026-09-06
 * (busy + physical output 1.16x < 1.25x with the shippable framebuffer
 * fill), which OPENED E1's evaluation (next-event scheduling). E1's own
 * rule says its ADR is quantified from a per-engine profile measured on
 * the target, never from projection. This is that instrument: it
 * attributes the per-colour-clock cost of am_chipset_tick to its engines,
 * ONE ENGINE PER RUN, so each datum is that engine's own cycles and
 * nothing else. See research/Platform_Output_Cost/pmu_profile.md.
 *
 * SESSION 2 ADDS THE CLASS DIMENSION. The first profile (2026-09-06)
 * gave each engine's TOTAL cost (Denise 94 ns/CCK = ~42% of the busy
 * run) but not its IDLE share, and E1's recovery from an engine is at
 * most (cost on idle colour clocks). So every measured call is now also
 * tagged with a small CLASS computed at the call site from the machine
 * state BEFORE the call (outside the measured interval), from the same
 * expressions the engine itself gates on: Denise vertical-closed /
 * border / in-window, audio by active-channel count, the fetch engine
 * idle / gate-open-outside-DDF / in-DDF, the Copper DMA-off / WAIT-not-
 * met / active, the CIA E-tick or not. Counts per class ARE the idle
 * fractions (deterministic properties of the frozen busy guest) and
 * cycles per class ARE the per-class costs, from ONE boot.
 *
 * OFF BY DEFAULT, BYTE-IDENTICAL WHEN OFF. Unless AM_ENGINE_PROFILE is
 * defined, every macro below expands to nothing and no symbol declared
 * here is referenced: the frozen model hot path compiles exactly as it
 * did before this header existed, in every host build and in the shipped
 * kernel (the proof is the shipped build-rpi4/kernel8.img sha256, which
 * the instrumented am_chipset.c leaves unchanged - recorded in
 * pmu_profile.md). Only the dedicated research build (build-rpi4-pmu,
 * -DAMINDS_ENGINE_PROFILE=ON) carries the counters. It is NOT a release
 * mechanism and introduces no machine behaviour: nothing here is
 * reachable from the model's own state (Manifest Sec 7.2).
 *
 * HOW IT MEASURES. One engine is ACTIVE per run (am_engine_prof_active);
 * only that engine's BEGIN/END pair reads the cycle source, so every
 * other engine runs unwrapped and the measured interval holds one
 * engine's work plus a FIXED instrument overhead (the tail of the BEGIN
 * read, the head of the END read). The AM_ENGINE_PROF_CAL slot wraps an
 * EMPTY interval and so measures exactly that overhead (9.000 cycles on
 * the A72, deterministic), which the reporter subtracts per call. Calls
 * are counted, and since every wrapped site executes once per colour
 * clock, cycles/call IS cycles/CCK. No isb around the reads: an isb
 * drains the pipeline and would charge each engine for its neighbours'
 * in-flight work; over ~1.3e8 calls the out-of-order skew averages out,
 * and the result is a PROFILE (relative attribution) - never a
 * cycle-exact claim about any single call.
 *
 * THE CYCLE SOURCE IS THE PLATFORM'S (ADR-0008). This header declares
 * am_engine_prof_now(); src/machine never reads a hardware counter. The
 * Pi 4 provides it from the Cortex-A72 PMU cycle counter (PMCCNTR_EL0,
 * one count per core cycle at the force_turbo-locked 1.5 GHz) in
 * src/hal/rpi4/am_pmu_rpi4.c - the same "model declares, platform
 * provides" shape as the HAL display and audio sinks.
 */
#ifndef AMINDS_AM_ENGINE_PROFILE_H
#define AMINDS_AM_ENGINE_PROFILE_H

#include <stdint.h>

/*
 * The engines of am_chipset_tick, in the order the tick calls them, plus
 * the calibration slot. CIA is the E-clock block (the two am_cia_e_tick
 * calls, gated to every AM_TIMING_E_PERIOD_CCK colour clocks); the
 * per-line and per-frame TOD ticks sit outside it, at 1/227 and
 * 1/71,000 of its rate - not worth a slot of their own.
 */
enum am_engine_prof_id {
    AM_ENGINE_PROF_CAL = 0,  /* empty interval: the instrument's own overhead */
    AM_ENGINE_PROF_CIA,
    AM_ENGINE_PROF_AUD,
    AM_ENGINE_PROF_DSK,
    AM_ENGINE_PROF_SER,
    AM_ENGINE_PROF_BPL,
    AM_ENGINE_PROF_COP,
    AM_ENGINE_PROF_SPR,
    AM_ENGINE_PROF_DEN,
    AM_ENGINE_PROF_BLT,
    /*
     * SESSION 3 (2026-09-07) - the ~40% of the busy run OUTSIDE the nine
     * engines, unprofiled until now. Four sites, one run each:
     *   CPU  = am_cpu_execute_instruction, per INSTRUCTION (its calls are
     *          instructions, not colour clocks), INCLUDING the colour
     *          clocks the instruction's bus cycles consume through the
     *          grant loop - the interpreter's own cost is CPU minus the
     *          CCK slot's grant-loop class;
     *   CCK  = enter_one_cck, the whole colour clock, classed by CALL
     *          SITE: 0 = am_bus_elapse (a stopped CPU, an explicit
     *          elapse), 1 = the grant loop inside an instruction's bus
     *          cycle, 2 = settle_debt (the catch-up at a boundary);
     *   TIM  = am_timing_tick;
     *   CHIP = am_chipset_tick whole - minus the nine engines (session 2,
     *          same model) = the tick's own glue.
     * Bus glue = CCK - TIM - CHIP; step glue = the run - CPU - CCK[0,2].
     */
    AM_ENGINE_PROF_CPU,
    AM_ENGINE_PROF_CCK,
    AM_ENGINE_PROF_TIM,
    AM_ENGINE_PROF_CHIP,
    /*
     * R0442 research (2026-09-08): den_collide ALONE, wrapped at its call
     * site inside den_tick, so DENCOL/DEN gives collision detection's share
     * of Denise on the target A72 - the host gprof profile found den_collide
     * is ~50% of the whole model (research/Host_Function_Profile), and this
     * confirms that split on the real core. Appended last so every prior
     * enum value is unchanged; byte-identical when AM_ENGINE_PROFILE is off.
     */
    AM_ENGINE_PROF_DENCOL,
    AM_ENGINE_PROF_COUNT
};

/* Per-engine call classes (the meaning of each index is the call
 * site's; the reporter names them). Index 0 is always "the engine's
 * cheapest / idle case" where the engine has one. */
#define AM_ENGINE_PROF_CLASSES 4u

#ifdef AM_ENGINE_PROFILE

/* Which engine this run measures. Any value outside [0, COUNT) measures
 * nothing (every pair is skipped). The harness sets it between runs. */
extern int am_engine_prof_active;

/* Accumulated cycles and BEGIN/END pair count, per engine and class. */
extern uint64_t am_engine_prof_cycles[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];
extern uint64_t am_engine_prof_calls[AM_ENGINE_PROF_COUNT][AM_ENGINE_PROF_CLASSES];

/*
 * R0446 (ADR-0054 D6): the colour clocks the DEN class 3 (quiet/RUN)
 * calls COVER. Class 3 is one BEGIN/END pair PER RUN, so its own
 * %ofCCK and net_cyc/CCK columns count RUNS and not clocks; this counter
 * is the figure to read beside them. Reset per run by
 * am_engine_prof_reset, like every accumulator above, so it is directly
 * comparable with the run's total_cck.
 */
extern uint64_t am_engine_prof_quiet_clocks;

/* The platform's monotonic core-cycle counter. Provided by the HAL. */
uint64_t am_engine_prof_now(void);

/* Zero every accumulator. */
void am_engine_prof_reset(void);

/*
 * The BEGIN declares the start stamp and evaluates the class expression
 * BEFORE the first read, so the class costs nothing inside the measured
 * interval. It and its END must share a block. No trailing semicolon at
 * the use site: the pair expands to whitespace when the instrument is
 * off, and an empty statement is not "nothing". The class is masked to
 * the table, never trusted to be in range.
 */
#define AM_ENGINE_PROF_BEGIN(id, cls_expr) \
    uint64_t am_ep_t0_##id = 0u; \
    unsigned am_ep_cls_##id = 0u; \
    if (am_engine_prof_active == (int)(AM_ENGINE_PROF_##id)) { \
        am_ep_cls_##id = ((unsigned)(cls_expr)) & (AM_ENGINE_PROF_CLASSES - 1u); \
        am_ep_t0_##id = am_engine_prof_now(); \
    }

#define AM_ENGINE_PROF_END(id) \
    if (am_engine_prof_active == (int)(AM_ENGINE_PROF_##id)) { \
        am_engine_prof_cycles[AM_ENGINE_PROF_##id][am_ep_cls_##id] += \
            am_engine_prof_now() - am_ep_t0_##id; \
        am_engine_prof_calls[AM_ENGINE_PROF_##id][am_ep_cls_##id] += 1u; \
    }

#else

#define AM_ENGINE_PROF_BEGIN(id, cls_expr)
#define AM_ENGINE_PROF_END(id)

#endif /* AM_ENGINE_PROFILE */

#endif /* AMINDS_AM_ENGINE_PROFILE_H */
