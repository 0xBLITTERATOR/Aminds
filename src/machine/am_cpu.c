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

am_status_t am_cpu_execute_instruction(am_cpu_t *cpu, const am_memory_t *memory)
{
    am_status_t status;
    uint16_t opcode;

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

    if (opcode == AM_CPU_OPCODE_NOP) {
        cpu->pc += 2u; /* opcode word only; NOP has no extension words */
        return AM_OK;
    }

    return AM_ERROR_OPCODE_NOT_IMPLEMENTED; /* cpu untouched, pc not advanced */
}
