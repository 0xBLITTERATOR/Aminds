/*
 * vecmem.c - R0367's flat-memory harness for reference-vector testing.
 *
 * The reference vectors place code and data anywhere in the 24-bit
 * address space. Aminds models an Amiga 500, where chip RAM is 512 KB
 * of 16 MB and everything else reads $0000 (ADR-0016 H-M1/H-M3) - so an
 * opcode fetched from an unmapped address comes back as 0x0000, which
 * is a legal ORI.B, and the model executes a different instruction. Gate
 * 0 measured the consequence: NOP agreed on 6% of cases with the map in
 * the way, and on 100% of the cases that happened to land in chip RAM.
 *
 * This file gives the CPU the flat memory the vectors assume, using the
 * lever R0355 already established: GNU ld --wrap interposition on the
 * six timed accessors, linked ONLY into the vector harness. Nothing in
 * src/machine knows it exists (Manifest Sec 15.7), and am_memory_t is
 * not modified, configured, or extended in any way.
 *
 * WHAT IS DELIBERATELY GIVEN UP: the bus-timing path. A wrapped
 * accessor never reaches am_bus_cpu_cycle, so no colour clocks are
 * charged. That costs this track nothing, because the cycle count under
 * test is the one the HANDLER PUBLISHES (ADR-0014's
 * last_instruction_timing), not one measured from bus activity. The
 * timed path has its own tests; this harness is about the CPU.
 *
 * The storage sextet is NOT wrapped: the harness seeds and inspects
 * through flat memory directly, and a wrapped sextet would only add a
 * second way to reach the same array.
 * R0586: was the whole sextet unwrapped, CC-51 - am_memory_storage_read16
 * is now wrapped too (see R0586 below), because the CPU calls it.
 *
 * R0457. A SEVENTH accessor is wrapped: am_memory_prefetch_read16, the
 * opcode-value read R0425 (ADR-0035) introduced. It resolves through the
 * model's own map, so without this wrap every opcode came from the Amiga
 * 500's storage instead of this array - $0000 outside chip RAM, a legal
 * ORI.B - and the CPU executed a different instruction in every case.
 * R0367's Gate 0 had measured exactly that failure (NOP at 6 %); it came
 * back silently at R0425 because nothing tied the wrap list to the set of
 * accessors the CPU calls. tests/check_vecmem_wraps.sh now does.
 */
#include "vecmem.h"
#include "aminds/am_memory.h"
#include "aminds/am_status.h"
#include <string.h>

/* 16 MiB, the whole physical address space the 68000 can drive. In
 * .bss: too large for any stack, and the harness is host-side. */
static unsigned char g_flat[VECMEM_SIZE];

void vecmem_clear(void)
{
    memset(g_flat, 0, sizeof(g_flat));
}

void vecmem_write8(uint32_t address, uint8_t value)
{
    g_flat[address & VECMEM_MASK] = value;
}

uint8_t vecmem_read8(uint32_t address)
{
    return g_flat[address & VECMEM_MASK];
}

/*
 * The six wrappers. Byte order is the MC68000's: most significant byte
 * at the lowest address. Addresses are masked to 24 bits exactly as
 * ADR-0016 F-M5 requires, so the model's own wrap behaviour at $FFFFFF
 * is preserved rather than papered over.
 *
 * No access can fail: flat memory has no unmapped region and no range
 * check, which is the whole point. am_memory_t's own error contracts
 * are exercised by its own suites.
 */
am_status_t __wrap_am_memory_read8(const am_memory_t *memory, uint32_t address,
                                    uint8_t *out_value)
{
    (void)memory;
    if (out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_value = g_flat[address & VECMEM_MASK];
    return AM_OK;
}

am_status_t __wrap_am_memory_write8(am_memory_t *memory, uint32_t address,
                                     uint8_t value)
{
    (void)memory;
    g_flat[address & VECMEM_MASK] = value;
    return AM_OK;
}

am_status_t __wrap_am_memory_read16(const am_memory_t *memory, uint32_t address,
                                     uint16_t *out_value)
{
    (void)memory;
    if (out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_value = (uint16_t)(((uint16_t)g_flat[address & VECMEM_MASK] << 8)
                          | (uint16_t)g_flat[(address + 1u) & VECMEM_MASK]);
    return AM_OK;
}

am_status_t __wrap_am_memory_write16(am_memory_t *memory, uint32_t address,
                                      uint16_t value)
{
    (void)memory;
    g_flat[address & VECMEM_MASK] = (unsigned char)(value >> 8);
    g_flat[(address + 1u) & VECMEM_MASK] = (unsigned char)(value & 0xFFu);
    return AM_OK;
}

am_status_t __wrap_am_memory_read32(const am_memory_t *memory, uint32_t address,
                                     uint32_t *out_value)
{
    uint16_t high;
    uint16_t low;

    if (__wrap_am_memory_read16(memory, address, &high) != AM_OK
            || __wrap_am_memory_read16(memory, address + 2u, &low) != AM_OK) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    *out_value = ((uint32_t)high << 16) | (uint32_t)low;
    return AM_OK;
}

am_status_t __wrap_am_memory_write32(am_memory_t *memory, uint32_t address,
                                      uint32_t value)
{
    (void)__wrap_am_memory_write16(memory, address,
                                   (uint16_t)((value >> 16) & 0xFFFFu));
    (void)__wrap_am_memory_write16(memory, address + 2u,
                                   (uint16_t)(value & 0xFFFFu));
    return AM_OK;
}

/*
 * R0457. The opcode-value read (ADR-0035, R0425). In the model it is
 * am_memory_read16's value path minus the bus charge; here, as for the
 * six, flat memory and no charge - the same value the harness seeded.
 */
am_status_t __wrap_am_memory_prefetch_read16(const am_memory_t *memory, uint32_t address,
                                              uint16_t *out_value)
{
    return __wrap_am_memory_read16(memory, address, out_value);
}

/*
 * R0586 (ADR-0035 Amendment A1, CC-51). An EIGHTH accessor is wrapped:
 * am_memory_storage_read16. The prefetch queue's peek (am_cpu.c, pq_peek)
 * asks it whether an address is storage before it holds the word there -
 * only its status is used, the value comes from am_memory_prefetch_read16.
 * Unwrapped, that status would come from the Amiga 500's map, so in these
 * instruments the queue would hold words only where chip RAM, slow RAM or
 * the ROM happen to sit: the R0457 defect class, caught by
 * tests/check_vecmem_wraps.sh at R0586's Gate 3. The flat array is storage
 * at every address, so the wrap answers as the flat read does.
 */
am_status_t __wrap_am_memory_storage_read16(const am_memory_t *memory, uint32_t address,
                                            uint16_t *out_value)
{
    return __wrap_am_memory_read16(memory, address, out_value);
}
