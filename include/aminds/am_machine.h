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
#include "aminds/am_bus.h"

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
    /*
     * R0352: the Machine Bus (ADR-0015 Decision 1). The machine owns it
     * because the machine is the one component that already sees every
     * subsystem, and therefore the only one that can wire it - see
     * am_machine_init below.
     */
    am_bus_t bus;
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
 *
 * THE ORDER IS HISTORICAL, NOT INCIDENTAL (ADR-0015 Decision 9):
 * timing -> chipset -> memory -> bus -> cpu. The clock is returned to
 * the origin of machine time FIRST, so that the CPU's own two reset
 * vector fetches are timed naturally through the bus path onto a clock
 * that will not be reset out from under them; the bus's bookkeeping is
 * zeroed BEFORE those fetches, because the boundary charge that follows
 * them is computed from it; and the CPU goes last because it is the one
 * subsystem whose reset performs real bus cycles.
 *
 * The machine then charges the M68000 User's Manual Table 8-14 RESET
 * row, 40(6/0), as an instruction-boundary remainder. RESET therefore
 * ENDS AT cck == 20 - four granted word cycles (8 CCK) plus a 12-CCK
 * remainder - with the beam on slot 20 of line 0 of frame 0, an even,
 * CPU-eligible slot.
 *
 * X-P15 (disclosed): the reset sequence performs FOUR of its six
 * documented reads. The missing pair is the handler prefetch this model
 * does not perform (disclosed simplification S-1), the same shortfall
 * recorded across the campaign's other Table 8-14 entries. The
 * documented 40 clocks are charged in full regardless: the total is the
 * documented one, and only its split between bus time and idle time
 * differs.
 *
 * The CPU publishes nothing for reset - its last_instruction_timing
 * reads NONE afterwards (R0326's decision, unchanged). The RESET row is
 * charged by the machine, which is the component that knows a reset
 * happened.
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
 * R0325 implemented clause (i)'s not-yet-driven case: one
 * am_timing_tick per call, and nothing else. R0352 implements CLAUSE
 * (iii) - the CPU is now driven by the step, and a step is one
 * instruction, charged at its documented cost with bus waits included.
 * Clause (ii), the exception-processing step, arrives with R0353
 * together with the boundary interrupt poll and the STOP state
 * (ADR-0015 Decisions 10 and 11). The R0002 placeholder step_count this
 * replaces is gone: a count of steps has no historical meaning, and
 * timing.cck is the count of machine time.
 *
 * HOW CLAUSE (iii) IS CHARGED (ADR-0015 Decision 5). The step polls for
 * boundary exceptions (vacuous until R0353 - no interrupt source
 * exists), zeroes the bus's granted-cycle count, executes exactly one
 * instruction, and then charges the boundary remainder: the
 * instruction's own published n, in CCK, minus the time its bus cycles
 * already consumed. Bus cycles are charged when they occur; the
 * remainder is charged at instruction end; the total is exactly the
 * documented n (ADR-0013 Decision 3(c)). MAXIMUM and CONVENTION values
 * are charged as published - a recorded convention, never a silent
 * approximation.
 *
 * ON FAILURE (ADR-0015 Decision 6). If the instruction returns a
 * non-AM_OK status, the step returns THAT status, charges NO remainder,
 * and leaves every already-granted cycle charged: a grant that happened
 * cannot be uncharged. The CPU is untouched (the handlers' existing
 * contract). No poisoned flag is set - a repeated step retries the same
 * instruction and fails identically, so the machine stays
 * deterministic, but it is NO LONGER ON THE HISTORICAL TIMELINE,
 * because real MC68000 hardware has no such failure. Adding state to
 * record that would need an owner and a reset story for a case the
 * model defines as non-historical.
 *
 * A refuse-to-charge branch exists for one more case, disclosed rather
 * than hidden: an execution that returns AM_OK while publishing no
 * usable cost (kind NONE or UNAVAILABLE) charges no remainder and
 * returns an error, instead of silently becoming a zero-cost
 * instruction. It is structurally unreachable today - every one of the
 * CPU's 1,165 dispatch rows publishes - and exists so that a future
 * Release adding an ungated row is caught by a failing test rather than
 * by a drifting clock.
 *
 * TWO DISCLOSED INTERIM POSTURES, both closed by R0353: a stepped STOP
 * executes WITHOUT halting (today's behaviour, unchanged), and no
 * interrupt can be recognised at a boundary because no source exists.
 *
 * A machine that has been initialized but never reset steps
 * deterministically from the init-state CPU - pc 0, all registers 0 -
 * which is a legitimate bench posture, not an error. HISTORICAL
 * OPERATION BEGINS AT am_machine_reset, which is what places the CPU at
 * the reset vectors and the clock at the documented cost of having done
 * so.
 */
am_status_t am_machine_step(am_machine_t *machine);

/*
 * Marks the machine as shut down. Symmetric with am_machine_init.
 * After this call, the machine must be reinitialized before further use.
 */
am_status_t am_machine_shutdown(am_machine_t *machine);

#endif /* AMINDS_AM_MACHINE_H */
