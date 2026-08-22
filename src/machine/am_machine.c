#include "aminds/am_machine.h"
#include <stddef.h>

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

    status = am_cpu_reset(&machine->cpu, &machine->memory);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_reset(&machine->memory);
    if (status != AM_OK) {
        return status;
    }
    status = am_timing_reset(&machine->timing);
    if (status != AM_OK) {
        return status;
    }
    status = am_chipset_reset(&machine->chipset);
    if (status != AM_OK) {
        return status;
    }

    return AM_OK;
}

am_status_t am_machine_step(am_machine_t *machine)
{
    if (machine == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!machine->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * One colour clock, and nothing else: ADR-0013 Decision 2's clause
     * (i), the case where the CPU is not yet driven by the step. See
     * am_machine.h for the full definition this implements a slice of.
     */
    return am_timing_tick(&machine->timing);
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
