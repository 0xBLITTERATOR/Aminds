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
    /*
     * Deliberately does not clear `data`: on real MC68000/Amiga
     * hardware, RAM contents survive a CPU reset - only CPU state is
     * defined to change. Clearing it here would be historically wrong.
     */
    return AM_OK;
}

am_status_t am_memory_read32(const am_memory_t *memory, uint32_t address,
                              uint32_t *out_value)
{
    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (address + 4u < address || address + 4u > AM_MEMORY_INTERIM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    *out_value = ((uint32_t)memory->data[address] << 24)
               | ((uint32_t)memory->data[address + 1] << 16)
               | ((uint32_t)memory->data[address + 2] << 8)
               | ((uint32_t)memory->data[address + 3]);
    return AM_OK;
}

am_status_t am_memory_write32(am_memory_t *memory, uint32_t address,
                               uint32_t value)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (address + 4u < address || address + 4u > AM_MEMORY_INTERIM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    memory->data[address]     = (unsigned char)((value >> 24) & 0xFFu);
    memory->data[address + 1] = (unsigned char)((value >> 16) & 0xFFu);
    memory->data[address + 2] = (unsigned char)((value >> 8) & 0xFFu);
    memory->data[address + 3] = (unsigned char)(value & 0xFFu);
    return AM_OK;
}

am_status_t am_memory_read16(const am_memory_t *memory, uint32_t address,
                              uint16_t *out_value)
{
    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (address + 2u < address || address + 2u > AM_MEMORY_INTERIM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    *out_value = (uint16_t)(((uint32_t)memory->data[address] << 8)
                           | ((uint32_t)memory->data[address + 1]));
    return AM_OK;
}

am_status_t am_memory_write16(am_memory_t *memory, uint32_t address,
                               uint16_t value)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (address + 2u < address || address + 2u > AM_MEMORY_INTERIM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    memory->data[address]     = (unsigned char)((value >> 8) & 0xFFu);
    memory->data[address + 1] = (unsigned char)(value & 0xFFu);
    return AM_OK;
}

am_status_t am_memory_read8(const am_memory_t *memory, uint32_t address,
                             uint8_t *out_value)
{
    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (address >= AM_MEMORY_INTERIM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    *out_value = (uint8_t)memory->data[address];
    return AM_OK;
}

am_status_t am_memory_write8(am_memory_t *memory, uint32_t address,
                              uint8_t value)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (address >= AM_MEMORY_INTERIM_SIZE) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    memory->data[address] = (unsigned char)value;
    return AM_OK;
}
