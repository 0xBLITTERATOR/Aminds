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

typedef struct am_machine {
    am_cpu_t cpu;
    am_memory_t memory;
    am_timing_t timing;
    am_chipset_t chipset;
    int initialized;

    /*
     * Placeholder step counter. It has no historical meaning: it is not
     * an instruction count, a bus cycle count, or any unit of Amiga
     * time. It exists only so am_machine_step()'s effect is observable
     * and testable. Its meaning is redefined - deliberately, via a new
     * ADR - once the Machine Timing milestone introduces the real CCK
     * clock (Manifest Sec 17.2).
     */
    unsigned long step_count;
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
 * Advances the machine by one placeholder step. Deliberately abstract:
 * see the step_count field comment and
 * specs/execution_lifecycle.md for why this is not yet defined as one
 * CPU instruction or one historical bus cycle.
 */
am_status_t am_machine_step(am_machine_t *machine);

/*
 * Marks the machine as shut down. Symmetric with am_machine_init.
 * After this call, the machine must be reinitialized before further use.
 */
am_status_t am_machine_shutdown(am_machine_t *machine);

#endif /* AMINDS_AM_MACHINE_H */
