/*
 * am68k_host_run.c - R0359's host-side runner: boots am_machine_t
 * through the R0357 historical sequence, loads a raw 68000 binary
 * into chip RAM, and drives am_machine_step while servicing the
 * TRAP #15 hostcall micro-ABI (specs/execution_semantics.md Sec 2).
 *
 * This is a VALIDATION TOOL, not part of the machine model (Manifest
 * Sec 15.7): the machine executes a real TRAP through its real
 * exception mechanism; this program merely watches for the handler
 * stub's address and performs the I/O a tiny monitor ROM would.
 *
 * Usage: am68k_host_run <image.bin> [load_address]
 *   default load address 0x1000; boot SSP 0x78000, boot PC = load.
 * Exit: 0 = guest reached STOP; 2 = a step failed (diagnosed);
 *       3 = step cap hit; 4 = usage/load errors.
 */
#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_bus.h"
#include "aminds/am_cpu.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define HOSTSTUB_ADDRESS 0x00000FFCu
#define BOOT_SSP         0x00078000u
#define DEFAULT_LOAD     0x00000FFCu /* the image starts at the hoststub */
#define DEFAULT_ENTRY    0x00001000u
#define STEP_CAP         100000000ull

static am_machine_t g_machine; /* ~1.3 MiB: static, never on a stack */

int main(int argc, char **argv)
{
    am_machine_t *m = &g_machine;
    unsigned char vector_image[8];
    FILE *f;
    uint32_t load = DEFAULT_LOAD;
    uint32_t entry = DEFAULT_ENTRY;
    uint32_t addr;
    unsigned long long steps = 0;
    int byte;

    if (argc < 2 || argc > 4) {
        fprintf(stderr, "usage: %s <image.bin> [load_address [entry]]\n", argv[0]);
        return 4;
    }
    if (argc >= 3) {
        load = (uint32_t)strtoul(argv[2], NULL, 0);
    }
    if (argc == 4) {
        entry = (uint32_t)strtoul(argv[3], NULL, 0);
    }

    if (am_machine_init(m) != AM_OK) {
        fprintf(stderr, "am_machine_init failed\n");
        return 4;
    }

    /* Load the raw image into chip RAM through the storage sextet -
     * host seeding, zero machine time. */
    f = fopen(argv[1], "rb");
    if (f == NULL) {
        fprintf(stderr, "cannot open %s\n", argv[1]);
        return 4;
    }
    addr = load;
    while ((byte = fgetc(f)) != EOF) {
        if (am_memory_storage_write8(&m->memory, addr, (uint8_t)byte) != AM_OK) {
            fprintf(stderr, "load failed at 0x%06X\n", (unsigned)addr);
            fclose(f);
            return 4;
        }
        addr++;
    }
    fclose(f);
    fprintf(stderr, "[am68k] loaded %s: 0x%06X..0x%06X\n",
            argv[1], (unsigned)load, (unsigned)(addr - 1u));

    /* The historical boot (R0357): vector pair in a synthetic ROM
     * image, reset through the overlay, software dismissal. */
    vector_image[0] = (unsigned char)(BOOT_SSP >> 24);
    vector_image[1] = (unsigned char)((BOOT_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((BOOT_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(BOOT_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(entry >> 24);
    vector_image[5] = (unsigned char)((entry >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((entry >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(entry & 0xFFu);
    if (am_memory_load_rom(&m->memory, vector_image, 8u) != AM_OK
            || am_machine_reset(m) != AM_OK
            || am_memory_set_overlay(&m->memory, 0) != AM_OK) {
        fprintf(stderr, "historical boot failed\n");
        return 4;
    }

    while (!m->cpu.stopped) {
        am_status_t status;

        if (steps++ >= STEP_CAP) {
            fprintf(stderr, "[am68k] step cap hit at pc=0x%06X\n",
                    (unsigned)m->cpu.pc);
            return 3;
        }
        status = am_machine_step(m);
        if (status != AM_OK) {
            uint16_t opcode = 0;
            (void)am_memory_storage_read16(&m->memory, m->cpu.pc, &opcode);
            fprintf(stderr,
                    "[am68k] step %llu failed: status=%d pc=0x%06X sr=0x%04X "
                    "opcode=0x%04X\n",
                    steps, (int)status, (unsigned)m->cpu.pc,
                    (unsigned)m->cpu.sr, (unsigned)opcode);
            return 2;
        }
        if (m->cpu.pc == HOSTSTUB_ADDRESS) {
            /* TRAP #15 entered the stub: service the hostcall. The
             * next step executes the stub's RTE. */
            fputc((int)(m->cpu.d[0] & 0xFFu), stdout);
            fflush(stdout);
        }
    }

    fprintf(stderr, "[am68k] STOP reached after %llu steps, cck=%llu\n",
            steps, (unsigned long long)m->timing.cck);
    return 0;
}
