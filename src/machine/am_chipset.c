#include "aminds/am_chipset.h"
#include <stddef.h>
#include <string.h>

am_status_t am_chipset_init(am_chipset_t *chipset)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(chipset, 0, sizeof(*chipset));
    chipset->initialized = 1;
    return AM_OK;
}

am_status_t am_chipset_reset(am_chipset_t *chipset)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return AM_OK;
}

am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0352: a no-op participant hook. The parameter is the contract's
     * shape - every clocked participant is told which colour clock it
     * has arrived at - and is deliberately unconsulted until the Custom
     * Chipset milestone gives this function something to do. Marked
     * used explicitly rather than omitted from the signature, so that
     * filling it in later changes no call site (ADR-0015 Decision 4).
     */
    (void)timing;
    return AM_OK;
}
