/*
 * amcheck.c
 *
 * R0001's build check. Rewritten twice, and the second rewrite is the
 * interesting one.
 *
 * R0401 replaced a hard-coded `Release: R0001_Project_Foundation` -
 * printed for four hundred releases - with figures computed by asking
 * the dispatcher how many opcodes it decodes.
 *
 * R0402 had to change it again, and the reason is worth keeping.
 * ADR-0021 makes every opcode execute: an opcode with no dispatch row
 * now raises Illegal Instruction rather than returning
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED. R0401's counting loop keys on
 * exactly that status, so it would have printed
 *
 *     opcodes the CPU decodes : 65536 of 65536
 *     opcodes not decoded     : 0
 *
 * computed and silently wrong - in the release immediately after the
 * one whose entire subject was numbers that go silently stale. Gate 2
 * caught it as a blocking finding.
 *
 * Reading the dispatch index instead is not available: ADR-0018
 * Decision 10 forbids exposing it, and a program that read it would be
 * checking the builder against itself.
 *
 * So this program stops asking a question the dispatcher no longer
 * answers, and checks BEHAVIOUR instead. Every assertion below either
 * holds or the build is broken; nothing is transcribed and nothing is
 * counted from a structure this program does not own.
 */
#include <stdio.h>
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "aminds/am_machine.h"

#define PC_AT      0x00000100u
#define VECTOR_4   0x00000010u   /* Illegal Instruction, MC68000 Table 6-2 */
#define HANDLER    0x00000400u
#define STACK_TOP  0x00000300u

static int fail(const char *what)
{
    printf("Build check FAILED - %s\n", what);
    return 1;
}

int main(void)
{
    am_machine_t machine = {0};
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("Aminds - Virtual Amiga Platform\n");

    if (am_machine_init(&machine) != AM_OK) {
        return fail("a machine would not compose");
    }

    /* (1) a legal instruction executes and advances. NOP is the
     * smallest thing that proves the fetch/decode/dispatch path runs
     * end to end. */
    if (am_memory_init(&memory) != AM_OK || am_cpu_init(&cpu) != AM_OK) {
        return fail("a CPU or memory would not initialise");
    }
    cpu.pc = PC_AT;
    (void)am_memory_write16(&memory, PC_AT, AM_CPU_OPCODE_NOP);
    if (am_cpu_execute_instruction(&cpu, &memory) != AM_OK
            || cpu.pc != PC_AT + 2u) {
        return fail("NOP did not execute and advance the program counter");
    }

    /* (2) an illegal encoding traps to vector 4. 0x0008 is ORI.B with
     * an address-register destination - address registers do not
     * support byte-sized operands, so no MC68000 decodes it. The check
     * is that the PC landed in the handler and six bytes were stacked:
     * the group-2 frame. */
    if (am_memory_init(&memory) != AM_OK || am_cpu_init(&cpu) != AM_OK) {
        return fail("a CPU or memory would not initialise");
    }
    cpu.pc = PC_AT;
    cpu.ssp = STACK_TOP;
    cpu.usp = STACK_TOP;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    (void)am_memory_write16(&memory, PC_AT, 0x0008u);
    (void)am_memory_write32(&memory, VECTOR_4, HANDLER);
    if (am_cpu_execute_instruction(&cpu, &memory) != AM_OK
            || cpu.pc != HANDLER
            || cpu.ssp != STACK_TOP - 6u) {
        return fail("an illegal encoding did not raise Illegal Instruction");
    }

    printf("Build check OK\n");
    printf("  a machine composes                 : yes\n");
    printf("  a legal instruction executes       : yes\n");
    printf("  an illegal encoding traps to vec 4 : yes\n");
    printf("\n");
    printf("This program checks that the machine WORKS. It deliberately\n");
    printf("reports no counts and names no release: since R0402 every\n");
    printf("opcode executes, so \"how many are decoded\" is no longer a\n");
    printf("question the dispatcher can answer. The exact dispatch counts\n");
    printf("are asserted in tests/machine/test_cpu_dispatch_index.c; for\n");
    printf("where the project stands, read CORRECTNESS_CAMPAIGN_STATE.md.\n");
    return 0;
}
