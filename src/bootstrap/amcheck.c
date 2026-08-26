/*
 * amcheck.c
 *
 * R0001's build check, rewritten at R0401.
 *
 * Its job is unchanged: prove that the toolchain, compiler flags and
 * build system work end-to-end on a clean checkout, without manual
 * steps. It is the first command README.md and
 * docs/guides/build-and-verify.md tell a newcomer to run.
 *
 * WHAT CHANGED, AND WHY IT IS THE POINT OF R0401. It used to print
 *
 *     Build check OK - Release: R0001_Project_Foundation
 *
 * from a `#define AMINDS_RELEASE`, and it printed that for 400
 * releases. A program that names a release must be edited every
 * release, so it will be wrong nearly always - and this one was the
 * first thing a newcomer saw.
 *
 * Two answers were available: teach it the current release, or stop
 * claiming one. Teaching it the current release creates a new instance
 * of exactly the defect class this release exists to eliminate, so it
 * reports what it can actually ATTEST instead: that the build works,
 * and figures it computes from the binary it was linked against. Every
 * number below is derived at run time. There is nothing here to go
 * stale.
 */
#include <stdio.h>
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "aminds/am_machine.h"

int main(void)
{
    am_machine_t machine = {0};
    unsigned long covered = 0ul;
    unsigned long op;

    printf("Aminds - Virtual Amiga Platform\n");

    if (am_machine_init(&machine) != AM_OK) {
        printf("Build check FAILED - a machine would not compose\n");
        return 1;
    }

    /*
     * Counted by asking the dispatcher, one opcode at a time, rather
     * than by reading a table this program does not own. Slower than a
     * table walk and irrelevantly so: it runs once, and it measures
     * what the machine actually decodes rather than what a structure
     * suggests it should.
     */
    for (op = 0ul; op < 65536ul; op++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};

        if (am_memory_init(&memory) != AM_OK || am_cpu_init(&cpu) != AM_OK) {
            printf("Build check FAILED - a CPU or memory would not initialise\n");
            return 1;
        }
        cpu.pc = 0x00000100u;
        (void)am_memory_write16(&memory, cpu.pc, (uint16_t)op);
        if (am_cpu_execute_instruction(&cpu, &memory)
                != AM_ERROR_OPCODE_NOT_IMPLEMENTED) {
            covered++;
        }
    }

    printf("Build check OK\n");
    printf("  a machine composes            : yes\n");
    printf("  opcodes the CPU decodes       : %lu of 65536\n", covered);
    printf("  opcodes not decoded           : %lu\n", 65536ul - covered);
    printf("\n");
    printf("This program deliberately does not name a release: it reports\n");
    printf("what it measured, not what it was told. For where the project\n");
    printf("stands, read CORRECTNESS_CAMPAIGN_STATE.md.\n");
    return 0;
}
