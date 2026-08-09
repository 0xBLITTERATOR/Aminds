#include "aminds/am_timing.h"
#include <stddef.h>
#include <string.h>

am_status_t am_timing_init(am_timing_t *timing)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(timing, 0, sizeof(*timing));
    timing->initialized = 1;
    return AM_OK;
}

am_status_t am_timing_reset(am_timing_t *timing)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return AM_OK;
}
