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
