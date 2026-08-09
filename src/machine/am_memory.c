#include "aminds/am_memory.h"
#include <stddef.h>
#include <string.h>

am_status_t am_memory_init(am_memory_t *memory)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(memory, 0, sizeof(*memory));
    memory->initialized = 1;
    return AM_OK;
}

am_status_t am_memory_reset(am_memory_t *memory)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return AM_OK;
}
