/*
 * am_machine.h
 *
 * The Virtual Amiga Machine: the central architectural entity defined
 * by the Manifest (Sec 15.1), coordinating - but not owning the internals
 * of - its subsystems (Sec 15.6, State Ownership Principle).
 *
 * am_machine_t has no knowledge of any physical platform, HAL, or I/O.
 * This is a deliberate architectural decision (ADR-0003): the absence
 * of any such dependency is what lets a future Release (R0003) wrap
 * this machine with real hardware I/O without restructuring it. See
 * releases/R0002_Machine_Skeleton/specs/machine_skeleton_architecture.md.
 *
 * Per releases/R0001_Project_Foundation/specs/coding_standard.md, no
 * dynamic allocation is used: the caller owns am_machine_t's storage
 * (stack or static), and passes a pointer to every function here.
 */
#ifndef AMINDS_AM_MACHINE_H
#define AMINDS_AM_MACHINE_H

#include "aminds/am_status.h"
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"

/*
 * The video standard this machine runs at. A provisional machine-profile
 * choice (Manifest Sec 15.2): "timing characteristics" belong to a
 * machine profile, and the profile mechanism does not exist yet, so the
 * choice lives here as one named constant instead of being hidden inside
 * the clock (ADR-0013, Decision 4 and alternative D2 - am_timing_t
 * implements and tests BOTH standards; only this line picks one).
 * PAL confirmed by Francesco on 2026-08-22 as the reference
 * configuration for the Amiga 500 baseline; to be absorbed by machine
 * profiles when they arrive.
 */
#define AM_MACHINE_VIDEO_STANDARD AM_TIMING_STANDARD_PAL

typedef struct am_machine {
    am_cpu_t cpu;
    am_memory_t memory;
    am_timing_t timing;
    am_chipset_t chipset;
    int initialized;
} am_machine_t;

/*
 * Initializes machine and all of its subsystems to a deterministic
 * default state. Must be called exactly once before any other
 * am_machine_* function.
 *
 * PRECONDITION: the memory pointed to by machine must be zero-filled
 * before this call (e.g. a `static am_machine_t machine;` or a global,
 * both zero-filled automatically by C; or an explicit
 * `am_machine_t machine = {0};` / memset for a stack-local instance).
 * am_machine_init cannot distinguish "genuinely already initialized"
 * from "stack-allocated and never zeroed" - it can only trust the
 * `initialized` field if the caller guaranteed it started at zero. This
 * is why releases/R0001_Project_Foundation/specs/coding_standard.md
 * favors static allocation for machine-modeling code: it makes this
 * precondition automatic instead of something the caller must remember.
 * Returns AM_ERROR_ALREADY_INITIALIZED if called twice without an
 * intervening reset.
 */
am_status_t am_machine_init(am_machine_t *machine);

/*
 * Resets machine and cascades reset to every subsystem. Idempotent:
 * calling it twice in a row produces the same state as calling it once.
 * Requires the machine to have been initialized first.
 */
am_status_t am_machine_reset(am_machine_t *machine);

/*
 * ADR-0013, Decision 2 (verbatim - this is the definition, not a
 * paraphrase of it):
 *
 * `am_machine_step` advances the machine by the smallest amount of
 * machine time after which the whole machine is again in a
 * consistent, observable state. A step begins at an instruction
 * boundary, or with no CPU executing, and is exactly one of: (i) one
 * CCK, when the CPU is not executing — not yet driven by the step
 * (R0325–R0326), in the stopped state (User's Manual Section 6,
 * STOP), or halted (double bus fault; not modelled); (ii) the
 * CCK-exact duration of one exception-processing sequence (User's
 * Manual Table 8-14), when an exception is recognised at the boundary
 * at which the step begins — pending interrupts are sampled at the
 * start of a step (Section 6.3.2, "between instruction executions"),
 * never left recognised-but-unprocessed between steps, and a stopped
 * CPU leaves the stopped state through exactly this clause; (iii)
 * otherwise, the CCK-exact duration of one instruction, bus waits
 * included. In every case time advances only through one-CCK ticks,
 * and which clause applies is a function of machine state, never of
 * the caller.
 *
 * R0325 implements clause (i)'s not-yet-driven case: one
 * am_timing_tick per call, and nothing else. Clauses (ii) and (iii)
 * arrive with R0327, when the CPU is first driven by the step. The
 * R0002 placeholder step_count this replaces is gone: a count of
 * steps has no historical meaning, and timing.cck is the count of
 * machine time.
 */
am_status_t am_machine_step(am_machine_t *machine);

/*
 * Marks the machine as shut down. Symmetric with am_machine_init.
 * After this call, the machine must be reinitialized before further use.
 */
am_status_t am_machine_shutdown(am_machine_t *machine);

#endif /* AMINDS_AM_MACHINE_H */
