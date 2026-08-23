#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include <stddef.h>
#include <string.h>

/*
 * The raw transfers, behind every path in this file.
 *
 * They exist so that the TIMED accessors and the UNTIMED storage sextet
 * cannot drift apart: "byte-identical to the bench behaviour of the six
 * accessors" (ADR-0015 Decision 3) is guaranteed here STRUCTURALLY, by
 * both paths performing literally the same transfer, rather than by two
 * parallel copies of the byte-order composition that a later edit could
 * silently desynchronise.
 *
 * They perform no validation of their own: every caller below completes
 * ALL validation before reaching them (accessor atomicity, ADR-0015
 * Decision 2).
 */
static uint8_t storage_load8(const am_memory_t *memory, uint32_t address)
{
    return (uint8_t)memory->data[address];
}

static uint16_t storage_load16(const am_memory_t *memory, uint32_t address)
{
    return (uint16_t)(((uint32_t)memory->data[address] << 8)
                     | ((uint32_t)memory->data[address + 1]));
}

static void storage_store8(am_memory_t *memory, uint32_t address, uint8_t value)
{
    memory->data[address] = (unsigned char)value;
}

static void storage_store16(am_memory_t *memory, uint32_t address, uint16_t value)
{
    memory->data[address]     = (unsigned char)((value >> 8) & 0xFFu);
    memory->data[address + 1] = (unsigned char)(value & 0xFFu);
}

/*
 * Bounds, in one place per width, for the same reason: the timed and
 * untimed paths must reject exactly the same addresses. The
 * address + n < address term catches the wrap a 32-bit address near the
 * top of the range would otherwise produce.
 */
static int in_range8(uint32_t address)
{
    return address < AM_MEMORY_INTERIM_SIZE;
}

static int in_range16(uint32_t address)
{
    return !(address + 2u < address) && (address + 2u <= AM_MEMORY_INTERIM_SIZE);
}

static int in_range32(uint32_t address)
{
    return !(address + 4u < address) && (address + 4u <= AM_MEMORY_INTERIM_SIZE);
}

/*
 * One CPU bus cycle, when a bus is attached.
 *
 * `memory` is const because a READ is a const operation on the storage
 * - and yet it costs machine time. That is the whole of ADR-0015
 * Decision 2's const contract in one function signature: C's
 * const-qualification of the `bus` MEMBER makes the pointer itself
 * const, not the am_bus_t it refers to, so the grant is entirely legal
 * while `data` stays fully protected.
 */
static am_status_t bus_cycle(const am_memory_t *memory, uint32_t address,
                             int is_write, am_bus_width_t width)
{
    return am_bus_cpu_cycle(memory->bus, address, is_write, width);
}

am_status_t am_memory_init(am_memory_t *memory)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(memory, 0, sizeof(*memory));
    memory->initialized = 1;
    /* `bus` is left NULL by the memset above: no bus attached is the
     * bench posture, and am_machine_init is the only thing that ever
     * changes it (ADR-0015 Decision 1). */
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
     *
     * Deliberately does not clear `bus` either: wiring survives reset
     * (ADR-0015 Decision 9). A memory that lost its attachment here
     * would have to be re-wired by someone, which would put a second
     * wiring site into the codebase.
     */
    return AM_OK;
}

am_status_t am_memory_attach_bus(am_memory_t *memory, struct am_bus *bus)
{
    if (memory == NULL || bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    memory->bus = bus;
    return AM_OK;
}

am_status_t am_memory_read32(const am_memory_t *memory, uint32_t address,
                              uint32_t *out_value)
{
    am_status_t status;
    uint16_t high;
    uint16_t low;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range32(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    if (memory->bus == NULL) {
        *out_value = ((uint32_t)storage_load16(memory, address) << 16)
                   | (uint32_t)storage_load16(memory, address + 2u);
        return AM_OK;
    }

    /*
     * TWO bus cycles, low address first, each transferring at its own
     * grant (ADR-0015 Decision 2, Alternative C2). *out_value is written
     * only once both words are in hand, so a failed second cycle leaves
     * the caller's output untouched - the accessor's own documented
     * contract, unchanged.
     */
    status = bus_cycle(memory, address, 0, AM_BUS_WIDTH_WORD);
    if (status != AM_OK) {
        return status;
    }
    high = storage_load16(memory, address);

    status = bus_cycle(memory, address + 2u, 0, AM_BUS_WIDTH_WORD);
    if (status != AM_OK) {
        return status;
    }
    low = storage_load16(memory, address + 2u);

    *out_value = ((uint32_t)high << 16) | (uint32_t)low;
    return AM_OK;
}

am_status_t am_memory_write32(am_memory_t *memory, uint32_t address,
                               uint32_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range32(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    if (memory->bus == NULL) {
        storage_store16(memory, address, (uint16_t)((value >> 16) & 0xFFFFu));
        storage_store16(memory, address + 2u, (uint16_t)(value & 0xFFFFu));
        return AM_OK;
    }

    /*
     * Each granted cycle stores its own word immediately, so a failure
     * between the two leaves the first word written. That is Alternative
     * C2's honest consequence, not a defect: under C1 - two grants then
     * one 32-bit store - a future DMA write landing between the two word
     * cycles would be invisible to the second, which is an atomicity the
     * MC68000's 16-bit bus does not have.
     */
    status = bus_cycle(memory, address, 1, AM_BUS_WIDTH_WORD);
    if (status != AM_OK) {
        return status;
    }
    storage_store16(memory, address, (uint16_t)((value >> 16) & 0xFFFFu));

    status = bus_cycle(memory, address + 2u, 1, AM_BUS_WIDTH_WORD);
    if (status != AM_OK) {
        return status;
    }
    storage_store16(memory, address + 2u, (uint16_t)(value & 0xFFFFu));
    return AM_OK;
}

am_status_t am_memory_read16(const am_memory_t *memory, uint32_t address,
                              uint16_t *out_value)
{
    am_status_t status;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range16(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    if (memory->bus != NULL) {
        status = bus_cycle(memory, address, 0, AM_BUS_WIDTH_WORD);
        if (status != AM_OK) {
            return status;
        }
    }

    *out_value = storage_load16(memory, address);
    return AM_OK;
}

am_status_t am_memory_write16(am_memory_t *memory, uint32_t address,
                               uint16_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range16(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    if (memory->bus != NULL) {
        status = bus_cycle(memory, address, 1, AM_BUS_WIDTH_WORD);
        if (status != AM_OK) {
            return status;
        }
    }

    storage_store16(memory, address, value);
    return AM_OK;
}

am_status_t am_memory_read8(const am_memory_t *memory, uint32_t address,
                             uint8_t *out_value)
{
    am_status_t status;

    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range8(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    if (memory->bus != NULL) {
        status = bus_cycle(memory, address, 0, AM_BUS_WIDTH_BYTE);
        if (status != AM_OK) {
            return status;
        }
    }

    *out_value = storage_load8(memory, address);
    return AM_OK;
}

am_status_t am_memory_write8(am_memory_t *memory, uint32_t address,
                              uint8_t value)
{
    am_status_t status;

    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range8(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    if (memory->bus != NULL) {
        status = bus_cycle(memory, address, 1, AM_BUS_WIDTH_BYTE);
        if (status != AM_OK) {
            return status;
        }
    }

    storage_store8(memory, address, value);
    return AM_OK;
}

/* --- The untimed storage path (ADR-0015 Decision 3) --------------------- *
 *
 * Identical validation, identical transfers, and NO bus consultation on
 * any path - which is what breaks the Memory -> Bus -> Chipset ->
 * Memory call cycle (ADR-0015 Alternative E3). Note that not one of the
 * six functions below mentions `memory->bus` at all: the absence is the
 * mechanism.
 */

am_status_t am_memory_storage_read8(const am_memory_t *memory, uint32_t address,
                                     uint8_t *out_value)
{
    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range8(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    *out_value = storage_load8(memory, address);
    return AM_OK;
}

am_status_t am_memory_storage_read16(const am_memory_t *memory, uint32_t address,
                                      uint16_t *out_value)
{
    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range16(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    *out_value = storage_load16(memory, address);
    return AM_OK;
}

am_status_t am_memory_storage_read32(const am_memory_t *memory, uint32_t address,
                                      uint32_t *out_value)
{
    if (memory == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range32(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    *out_value = ((uint32_t)storage_load16(memory, address) << 16)
               | (uint32_t)storage_load16(memory, address + 2u);
    return AM_OK;
}

am_status_t am_memory_storage_write8(am_memory_t *memory, uint32_t address,
                                      uint8_t value)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range8(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    storage_store8(memory, address, value);
    return AM_OK;
}

am_status_t am_memory_storage_write16(am_memory_t *memory, uint32_t address,
                                       uint16_t value)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range16(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    storage_store16(memory, address, value);
    return AM_OK;
}

am_status_t am_memory_storage_write32(am_memory_t *memory, uint32_t address,
                                       uint32_t value)
{
    if (memory == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!memory->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (!in_range32(address)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    storage_store16(memory, address, (uint16_t)((value >> 16) & 0xFFFFu));
    storage_store16(memory, address + 2u, (uint16_t)(value & 0xFFFFu));
    return AM_OK;
}
