/*
 * memfault.c - implementation of R0355's test-local fault-injection
 * harness. See memfault.h for the full contract and rationale; the
 * short version: the wrapper decides BEFORE delegating, a faulted call
 * transfers nothing and advances no machine time, and the machine
 * model does not know this file exists (Manifest Sec 15.7).
 */
#include "memfault.h"
#include "aminds/am_memory.h"
#include "aminds/am_status.h"

enum memfault_mode {
    MEMFAULT_MODE_NONE,
    MEMFAULT_MODE_ADDRESS,
    MEMFAULT_MODE_NTH
};

static enum memfault_mode g_mode = MEMFAULT_MODE_NONE;
static uint32_t g_address;
static unsigned g_nth;
static unsigned g_calls;

void memfault_reset(void)
{
    g_mode = MEMFAULT_MODE_NONE;
    g_address = 0u;
    g_nth = 0u;
    g_calls = 0u;
}

void memfault_fail_address(uint32_t address)
{
    g_mode = MEMFAULT_MODE_ADDRESS;
    g_address = address & 0x00FFFFFFu; /* compare on the pins (F-M5) */
    g_nth = 0u;
    g_calls = 0u;
}

void memfault_fail_nth_access(unsigned n)
{
    if (n == 0u) {
        memfault_reset();
        return;
    }
    g_mode = MEMFAULT_MODE_NTH;
    g_address = 0u;
    g_nth = n;
    g_calls = 0u;
}

/*
 * The whole-call decision. `first` is the call's address; `second` is
 * the second word cycle's address for 32-bit calls (has_second != 0).
 * Every wrapped call passes through here exactly once, so the NTH
 * counter counts CALLS, per the spec's "the n-th wrapped call".
 */
static int memfault_should_fail(uint32_t first, uint32_t second, int has_second)
{
    if (g_mode == MEMFAULT_MODE_ADDRESS) {
        if ((first & 0x00FFFFFFu) == g_address) {
            return 1;
        }
        if (has_second && (second & 0x00FFFFFFu) == g_address) {
            return 1;
        }
        return 0;
    }
    if (g_mode == MEMFAULT_MODE_NTH) {
        g_calls += 1u;
        return g_calls == g_nth;
    }
    return 0;
}

/* The real accessors, renamed by -Wl,--wrap at link time. */
am_status_t __real_am_memory_read32(const am_memory_t *memory, uint32_t address, uint32_t *out_value);
am_status_t __real_am_memory_write32(am_memory_t *memory, uint32_t address, uint32_t value);
am_status_t __real_am_memory_read16(const am_memory_t *memory, uint32_t address, uint16_t *out_value);
am_status_t __real_am_memory_write16(am_memory_t *memory, uint32_t address, uint16_t value);
am_status_t __real_am_memory_read8(const am_memory_t *memory, uint32_t address, uint8_t *out_value);
am_status_t __real_am_memory_write8(am_memory_t *memory, uint32_t address, uint8_t value);

am_status_t __wrap_am_memory_read32(const am_memory_t *memory, uint32_t address, uint32_t *out_value);
am_status_t __wrap_am_memory_write32(am_memory_t *memory, uint32_t address, uint32_t value);
am_status_t __wrap_am_memory_read16(const am_memory_t *memory, uint32_t address, uint16_t *out_value);
am_status_t __wrap_am_memory_write16(am_memory_t *memory, uint32_t address, uint16_t value);
am_status_t __wrap_am_memory_read8(const am_memory_t *memory, uint32_t address, uint8_t *out_value);
am_status_t __wrap_am_memory_write8(am_memory_t *memory, uint32_t address, uint8_t value);

am_status_t __wrap_am_memory_read32(const am_memory_t *memory, uint32_t address, uint32_t *out_value)
{
    if (memfault_should_fail(address, address + 2u, 1)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return __real_am_memory_read32(memory, address, out_value);
}

am_status_t __wrap_am_memory_write32(am_memory_t *memory, uint32_t address, uint32_t value)
{
    if (memfault_should_fail(address, address + 2u, 1)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return __real_am_memory_write32(memory, address, value);
}

am_status_t __wrap_am_memory_read16(const am_memory_t *memory, uint32_t address, uint16_t *out_value)
{
    if (memfault_should_fail(address, 0u, 0)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return __real_am_memory_read16(memory, address, out_value);
}

am_status_t __wrap_am_memory_write16(am_memory_t *memory, uint32_t address, uint16_t value)
{
    if (memfault_should_fail(address, 0u, 0)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return __real_am_memory_write16(memory, address, value);
}

am_status_t __wrap_am_memory_read8(const am_memory_t *memory, uint32_t address, uint8_t *out_value)
{
    if (memfault_should_fail(address, 0u, 0)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return __real_am_memory_read8(memory, address, out_value);
}

am_status_t __wrap_am_memory_write8(am_memory_t *memory, uint32_t address, uint8_t value)
{
    if (memfault_should_fail(address, 0u, 0)) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return __real_am_memory_write8(memory, address, value);
}
