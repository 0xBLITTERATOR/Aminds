#include "aminds/am_cpu.h"
#include <stddef.h>
#include <string.h>

am_status_t am_cpu_init(am_cpu_t *cpu)
{
    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(cpu, 0, sizeof(*cpu));
    cpu->initialized = 1;
    return AM_OK;
}

am_status_t am_cpu_reset(am_cpu_t *cpu)
{
    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /* No real register state exists yet; reset is a no-op beyond this. */
    return AM_OK;
}
