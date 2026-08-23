#include "aminds/am_machine.h"
#include <stddef.h>

/*
 * The M68000 User's Manual Table 8-14, row RESET: 40(6/0). The machine
 * charges it as an instruction-boundary remainder at the end of
 * am_machine_reset, exactly as it charges an instruction's own
 * published cost - which is what makes reset end at cck == 20, the
 * documented 40 clocks at 2 clocks per colour clock (ADR-0015
 * Decision 9; Decision 4's worked example is normative).
 *
 * It lives here rather than in am_cpu.c on purpose: the CPU publishes
 * nothing for reset (R0326's decision, unchanged), because the
 * component that knows a reset happened is the machine.
 */
#define AM_MACHINE_RESET_SEQUENCE_CLOCKS 40u

am_status_t am_machine_init(am_machine_t *machine)
{
    am_status_t status;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (machine->initialized) {
        return AM_ERROR_ALREADY_INITIALIZED;
    }

    status = am_cpu_init(&machine->cpu);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_init(&machine->memory);
    if (status != AM_OK) {
        return status;
    }
    status = am_timing_init(&machine->timing, AM_MACHINE_VIDEO_STANDARD);
    if (status != AM_OK) {
        return status;
    }
    status = am_chipset_init(&machine->chipset);
    if (status != AM_OK) {
        return status;
    }
    /*
     * THE ONLY WIRING SITE IN THE CODEBASE (ADR-0015 Decision 1,
     * Alternative E3). am_machine_init is the one component that
     * already sees every subsystem, so concentrating the wiring here is
     * what keeps the dependency graph acyclic: am_bus.h knows nothing
     * of Memory or Chipset at type level, am_memory.h only
     * forward-declares the bus, and nothing wires itself.
     *
     * The bus is wired first because Memory's attachment needs a bus
     * that already exists and is initialized. Obligation (f): from this
     * point on, a composed machine ALWAYS has its bus attached - the
     * no-bus posture exists only on the bench, and a test asserts it.
     */
    status = am_bus_init(&machine->bus, &machine->timing, &machine->chipset);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_attach_bus(&machine->memory, &machine->bus);
    if (status != AM_OK) {
        return status;
    }

    machine->initialized = 1;
    return AM_OK;
}

am_status_t am_machine_reset(am_machine_t *machine)
{
    am_status_t status;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * The order is ADR-0015 Decision 9's, and every position in it is
     * load-bearing - see am_machine.h for the full statement.
     */
    status = am_timing_reset(&machine->timing);
    if (status != AM_OK) {
        return status;
    }
    status = am_chipset_reset(&machine->chipset);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_reset(&machine->memory);
    if (status != AM_OK) {
        return status;
    }
    status = am_bus_reset(&machine->bus);
    if (status != AM_OK) {
        return status;
    }

    /*
     * The CPU's two reset vector fetches are four word bus cycles,
     * timed naturally through the path every other CPU access now
     * takes: granted at hpos 0, 2, 4 and 6, they leave the machine at
     * cck 8 once the last one's own two colour clocks are settled.
     */
    status = am_cpu_reset(&machine->cpu, &machine->memory);
    if (status != AM_OK) {
        return status;
    }

    /*
     * Table 8-14's RESET row, charged through exactly the same engine
     * an instruction's cost is charged through: 40 clocks = 20 CCK,
     * minus the 8 CCK the four vector fetches already spent, is a
     * 12-CCK remainder. Reset ends at cck == 20.
     */
    return am_bus_instruction_boundary(&machine->bus,
                                       (uint16_t)AM_MACHINE_RESET_SEQUENCE_CLOCKS);
}

am_status_t am_machine_step(am_machine_t *machine)
{
    am_status_t status;
    am_status_t settle_status;
    uint16_t kind;

    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * ADR-0013 Decision 2's clause (iii): the CCK-exact duration of one
     * instruction, bus waits included. See am_machine.h for the full
     * definition and for every disclosed posture this implements.
     *
     * (1) The boundary poll for pending exceptions belongs here, at the
     *     START of the step - the MC68000 samples interrupts "between
     *     instruction executions" (User's Manual Sec 6.3.2). It is
     *     VACUOUS in R0352 because no interrupt source exists yet, and
     *     R0353 fills it in together with clause (ii). Nothing is
     *     written here in its place: an empty comment position is
     *     honest, an invented poll would not be.
     */

    /*
     * (2) The instruction's own bus-cycle accounting starts from zero
     *     (ADR-0015 Decision 5). Zeroing at the START of the step, not
     *     only at a successful boundary, is what makes a FAILED step
     *     deterministic on retry: the same instruction is attempted
     *     again and charges the same time again, instead of
     *     accumulating the previous attempt's cycles.
     */
    machine->bus.cpu_word_cycles = 0u;

    status = am_cpu_execute_instruction(&machine->cpu, &machine->memory);
    if (status != AM_OK) {
        /*
         * ADR-0015 Decision 6: the step returns THAT status, charges no
         * remainder, and leaves every already-granted cycle charged -
         * settling here pays the last grant's own colour clocks,
         * because a grant that happened cannot be uncharged.
         *
         * The settle's own status is checked rather than discarded (the
         * coding standard's no-silent-failure rule). It can only fail
         * on a machine whose clock itself is broken - in which case the
         * cycles are NOT charged and Decision 6's contract cannot be
         * honoured, so reporting that failure is the only honest
         * answer. On any well-formed machine this branch is
         * unreachable and `status` is what the caller receives.
         */
        settle_status = am_bus_settle(&machine->bus);
        if (settle_status != AM_OK) {
            return settle_status;
        }
        return status;
    }

    /*
     * (3) The charging engine's defensive contract (ADR-0015 Decision
     *     5(i)). An execution that succeeded but published no usable
     *     cost would otherwise become a silent zero-cost instruction,
     *     and the clock would drift with nothing to say so. It is
     *     STRUCTURALLY UNREACHABLE today - all 1,165 dispatch rows
     *     publish - and exists so that a future Release adding an
     *     ungated row is caught by a failing test rather than by a
     *     drifting clock. Refusing to charge is disclosed; guessing a
     *     cost would not be (Manifest Sec 6.4).
     */
    kind = machine->cpu.last_instruction_timing.kind;
    if (kind == (uint16_t)AM_CPU_TIMING_KIND_NONE
        || kind == (uint16_t)AM_CPU_TIMING_KIND_UNAVAILABLE) {
        settle_status = am_bus_settle(&machine->bus);
        if (settle_status != AM_OK) {
            return settle_status;
        }
        return AM_ERROR_INVALID_ARGUMENT;
    }

    /*
     * (4) The boundary charge. MAXIMUM and CONVENTION values are
     *     charged exactly as published (ADR-0013 Decision 3(c)) - the
     *     kind above is a disclosure to the reader, never a discount
     *     applied here.
     */
    return am_bus_instruction_boundary(&machine->bus,
                                       machine->cpu.last_instruction_timing.n);
}

am_status_t am_machine_shutdown(am_machine_t *machine)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    machine->initialized = 0;
    return AM_OK;
}
