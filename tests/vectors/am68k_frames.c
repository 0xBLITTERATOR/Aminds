/*
 * am68k_frames.c -- R0378. This CPU's own group-0 (Address Error) frame,
 * emitted case by case so tools/vecquery_frame.py can compare it word by
 * word against the reference corpus.
 *
 * It reports; it does not judge. Every classification - did the corpus
 * fault, did we fault, did the frame land at the same SSP - is made in
 * the Python tool, where it can be read and argued with. This file's job
 * is to run each case and say exactly what this machine did.
 *
 * A DISAGREEMENT IS A QUESTION, NOT A VERDICT (Manifest Sec 6.4, and
 * R0367's S-6). Nothing here decides anything.
 *
 * Input: the same flattened case stream tools/vecflat.py produces for
 * am68k_vectors. Output: one line per case, in input order,
 *
 *   <kind> <ssp_before> <ssp_after> <pc_after> <sr_after> <b0..b13>
 *
 * where kind is the published timing kind, the SSPs are the supervisor
 * stack pointer before and after, and b0..b13 are the fourteen bytes at
 * the post-instruction SSP - the frame, if there is one.
 */
#define _POSIX_C_SOURCE 199309L
#include <stdio.h>
#include <string.h>
#include <stdint.h>

#include "aminds/am_machine.h"
#include "aminds/am_memory.h"
#include "aminds/am_cpu.h"
#include "vecmem.h"

/* MOVEM.l with all sixteen registers touches 64 bytes of data plus the
 * instruction and its extension word, so 64 entries is not enough - it
 * silently dropped 5 of MOVEM.l's 2,500 cases and misaligned the whole
 * family's stream. Found by the sweep's own case count, not by reading
 * the code. */
#define MAX_RAM 256

static am_cpu_t g_cpu;
static am_memory_t g_memory;

int main(void)
{
    static char line[1 << 16];
    long cases = 0;

    while (fgets(line, sizeof(line), stdin) != NULL) {
        unsigned long id[19];
        unsigned long fd[19];
        unsigned long ram_a[MAX_RAM];
        unsigned long ram_v[MAX_RAM];
        unsigned long fram_a[MAX_RAM];
        unsigned long fram_v[MAX_RAM];
        unsigned long ram_n;
        unsigned long fram_n;
        unsigned long length;
        char *p = line;
        int consumed;
        unsigned long i;
        uint32_t ssp_before;
        uint32_t ssp_after;
        unsigned k;

        for (i = 0; i < 19u; i++) {
            if (sscanf(p, "%lu%n", &id[i], &consumed) != 1) { break; }
            p += consumed;
        }
        if (i != 19u) { printf("UNPARSED\n"); cases++; continue; }
        if (sscanf(p, "%lu%n", &ram_n, &consumed) != 1 || ram_n > MAX_RAM) {
            printf("UNPARSED\n"); cases++; continue;
        }
        p += consumed;
        for (i = 0; i < ram_n; i++) {
            if (sscanf(p, "%lu %lu%n", &ram_a[i], &ram_v[i], &consumed) != 2) { break; }
            p += consumed;
        }
        if (i != ram_n) { printf("UNPARSED\n"); cases++; continue; }
        for (i = 0; i < 19u; i++) {
            if (sscanf(p, "%lu%n", &fd[i], &consumed) != 1) { break; }
            p += consumed;
        }
        if (i != 19u) { printf("UNPARSED\n"); cases++; continue; }
        if (sscanf(p, "%lu%n", &fram_n, &consumed) != 1 || fram_n > MAX_RAM) {
            printf("UNPARSED\n"); cases++; continue;
        }
        p += consumed;
        for (i = 0; i < fram_n; i++) {
            if (sscanf(p, "%lu %lu%n", &fram_a[i], &fram_v[i], &consumed) != 2) { break; }
            p += consumed;
        }
        if (i != fram_n) { printf("UNPARSED\n"); cases++; continue; }
        if (sscanf(p, "%lu", &length) != 1) { printf("UNPARSED\n"); cases++; continue; }
        (void)length;
        (void)fram_a;
        (void)fram_v;

        vecmem_clear();
        am_cpu_init(&g_cpu);
        am_memory_init(&g_memory);
        for (i = 0; i < 8u; i++) { g_cpu.d[i] = (uint32_t)id[i]; }
        for (i = 0; i < 7u; i++) { g_cpu.a[i] = (uint32_t)id[8u + i]; }
        g_cpu.usp = (uint32_t)id[15];
        g_cpu.ssp = (uint32_t)id[16];
        g_cpu.sr = (uint16_t)id[17];
        g_cpu.pc = (uint32_t)id[18] - 4u;   /* their m_au is our pc + 4 (R0367 F-V3) */
        for (i = 0; i < ram_n; i++) {
            vecmem_write8((uint32_t)ram_a[i], (uint8_t)ram_v[i]);
        }

        /* THE SSP REGISTER, not A7. A group-0 frame is always pushed on
         * the supervisor stack, whichever mode the fault happened in - so
         * comparing "A7 before" with "A7 after" is meaningless when the
         * exception itself switched privilege. That confusion is exactly
         * R0371's recorded A7 lesson, and it is avoided here by naming
         * the register rather than the alias. */
        ssp_before = (uint32_t)id[16];

        if (am_cpu_execute_instruction(&g_cpu, &g_memory) != AM_OK) {
            /* R0386: name the opcode, so a decode gap can be closed by
             * what it actually contains rather than by a family count. */
            printf("REFUSED %04X\n",
                   (unsigned)((vecmem_read8(g_cpu.pc) << 8) | vecmem_read8(g_cpu.pc + 1u)));
            cases++;
            continue;
        }

        ssp_after = g_cpu.ssp;

        printf("%u %lu %lu %lu %u",
               (unsigned)g_cpu.last_instruction_timing.kind,
               (unsigned long)ssp_before,
               (unsigned long)ssp_after,
               (unsigned long)g_cpu.pc,
               (unsigned)g_cpu.sr);
        for (k = 0; k < 14u; k++) {
            printf(" %u", (unsigned)vecmem_read8(ssp_after + k));
        }
        printf("\n");
        cases++;
    }

    fprintf(stderr, "am68k_frames: %ld cases\n", cases);
    return 0;
}
