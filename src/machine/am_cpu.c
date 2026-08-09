#include "aminds/am_cpu.h"
#include <inttypes.h>
#include <stddef.h>
#include <stdio.h>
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

am_status_t am_cpu_reset(am_cpu_t *cpu, const am_memory_t *memory)
{
    am_status_t status;
    uint32_t new_ssp;
    uint32_t new_pc;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = am_memory_read32(memory, 0x00000000u, &new_ssp);
    if (status != AM_OK) {
        return status; /* propagates memory's own status, not forced */
    }
    status = am_memory_read32(memory, 0x00000004u, &new_pc);
    if (status != AM_OK) {
        return status;
    }

    /* Both reads succeeded: commit state. D0-D7, A0-A6 and usp are
     * deliberately left untouched - real MC68000 RESET does not
     * modify them. */
    cpu->ssp = new_ssp;
    cpu->pc = new_pc;
    cpu->sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);
    return AM_OK;
}

am_status_t am_cpu_dump_state(const am_cpu_t *cpu, char *buffer,
                               size_t buffer_size)
{
    int written;

    if (cpu == NULL || buffer == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    written = snprintf(buffer, buffer_size,
        "D0=%08" PRIX32 " D1=%08" PRIX32 " D2=%08" PRIX32 " D3=%08" PRIX32
        " D4=%08" PRIX32 " D5=%08" PRIX32 " D6=%08" PRIX32 " D7=%08" PRIX32 "\n"
        "A0=%08" PRIX32 " A1=%08" PRIX32 " A2=%08" PRIX32 " A3=%08" PRIX32
        " A4=%08" PRIX32 " A5=%08" PRIX32 " A6=%08" PRIX32 "\n"
        "USP=%08" PRIX32 " SSP=%08" PRIX32 " PC=%08" PRIX32 " SR=%04" PRIX32 "\n",
        cpu->d[0], cpu->d[1], cpu->d[2], cpu->d[3],
        cpu->d[4], cpu->d[5], cpu->d[6], cpu->d[7],
        cpu->a[0], cpu->a[1], cpu->a[2], cpu->a[3], cpu->a[4], cpu->a[5], cpu->a[6],
        cpu->usp, cpu->ssp, cpu->pc, (uint32_t)cpu->sr);

    if (written < 0 || (size_t)written >= buffer_size) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    return AM_OK;
}

/*
 * Sets N and Z in cpu->sr from a computed 32-bit result, leaving every
 * other bit (V, C, the system byte, and the still-undefined X)
 * untouched. File-local: nothing outside am_cpu.c needs this yet,
 * and it is exercised immediately by handle_moveq below - not
 * speculative ahead-of-need surface (Manifest Sec 4.6), just avoiding
 * duplicating the same 3-line bit-mask block inline (Manifest Sec 6.5).
 */
static void set_nz_flags(am_cpu_t *cpu, uint32_t result)
{
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_N | AM_CPU_SR_Z));
    if ((result & 0x80000000u) != 0u) {
        cpu->sr |= AM_CPU_SR_N;
    }
    if (result == 0u) {
        cpu->sr |= AM_CPU_SR_Z;
    }
}

/*
 * NOP handler. Byte-identical to R0004's original inline logic - a
 * pure refactor into the dispatch table (ADR-0007), not a behavior
 * change. memory and opcode are unused by NOP.
 */
static am_status_t handle_nop(am_cpu_t *cpu, const am_memory_t *memory, uint16_t opcode)
{
    (void)memory;
    (void)opcode;
    cpu->pc += 2u; /* opcode word only; NOP has no extension words */
    return AM_OK;
}

/*
 * MOVEQ handler (Motorola MC68000 Family Programmer's Reference
 * Manual): sign-extends the opcode's 8-bit immediate (bits 7-0) into
 * the destination data register (bits 11-9), sets N/Z from the
 * result, unconditionally clears V and C, leaves X and every other
 * register untouched. No extension words: pc advances by exactly 2.
 * See releases/R0005_CPU_Instruction_Decoding/specs/moveq_semantics.md.
 */
static am_status_t handle_moveq(am_cpu_t *cpu, const am_memory_t *memory, uint16_t opcode)
{
    uint8_t reg;
    int32_t value;

    (void)memory;

    reg = (uint8_t)((opcode >> 9) & 0x07u);
    value = (int32_t)(int8_t)(opcode & 0x00FFu); /* sign-extend imm8 -> 32 bits */

    cpu->d[reg] = (uint32_t)value;
    set_nz_flags(cpu, (uint32_t)value);
    cpu->sr = (uint16_t)(cpu->sr & ~(uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C));
    cpu->pc += 2u; /* opcode word only; MOVEQ has no extension words */
    return AM_OK;
}

/*
 * Opcode dispatch table (ADR-0007). Private to this file: no caller
 * outside am_cpu_execute_instruction needs to inspect it. Linearly
 * scanned - two entries do not justify a heavier mechanism (Manifest
 * Sec 4.6); revisit only if table size or a new decode dimension
 * makes linear scan a genuine constraint.
 */
typedef am_status_t (*am_cpu_opcode_handler_t)(am_cpu_t *cpu,
                                                const am_memory_t *memory,
                                                uint16_t opcode);

typedef struct am_cpu_opcode_entry {
    uint16_t mask;
    uint16_t match;
    am_cpu_opcode_handler_t handler;
} am_cpu_opcode_entry_t;

static const am_cpu_opcode_entry_t k_opcode_table[] = {
    { 0xFFFFu,                  AM_CPU_OPCODE_NOP,         handle_nop   },
    { AM_CPU_OPCODE_MOVEQ_MASK, AM_CPU_OPCODE_MOVEQ_MATCH, handle_moveq },
};

am_status_t am_cpu_execute_instruction(am_cpu_t *cpu, const am_memory_t *memory)
{
    am_status_t status;
    uint16_t opcode;
    size_t i;

    if (cpu == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!cpu->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    status = am_memory_read16(memory, cpu->pc, &opcode);
    if (status != AM_OK) {
        return status; /* cpu untouched */
    }

    for (i = 0; i < sizeof(k_opcode_table) / sizeof(k_opcode_table[0]); i++) {
        if ((uint16_t)(opcode & k_opcode_table[i].mask) == k_opcode_table[i].match) {
            return k_opcode_table[i].handler(cpu, memory, opcode);
        }
    }

    return AM_ERROR_OPCODE_NOT_IMPLEMENTED; /* cpu untouched, pc not advanced */
}
