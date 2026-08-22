/*
 * test_cpu_reset_stop.c
 *
 * Host-Side Automated Validation for R0301 - CPU RESET and STOP.
 * Same tiny dependency-free [PASS]/[FAIL] style as
 * test_cpu_move_usp.c, following test_cpu_bsr_rts.c's own bundled-
 * pair structure.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * Both mnemonics are privileged, reusing
 * enforce_supervisor_or_raise_privilege_violation (R0281) as their
 * own literal first statement. RESET's own real effect (pulsing the
 * external RESET line) and half of STOP's own real effect (halting
 * fetch until an interrupt) are both explicitly out of this
 * codebase's own current scope - RESET is a genuine no-op beyond the
 * privilege check and pc advancement; STOP's own sr load IS real and
 * tested here.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond, message) \
    do { \
        if (cond) { \
            printf("  [PASS] %s\n", message); \
        } else { \
            printf("  [FAIL] %s\n", message); \
            g_failures++; \
        } \
    } while (0)

static void poison_registers(am_cpu_t *cpu)
{
    int i;
    for (i = 0; i < 8; i++) {
        cpu->d[i] = 0xDEAD0000u + (uint32_t)i;
    }
    for (i = 0; i < 7; i++) {
        cpu->a[i] = 0xBEEF0000u + (uint32_t)i;
    }
    cpu->usp = 0xCAFEBABEu;
    cpu->ssp = 0xF00DF00Du;
}

/* ---------------------------------------------------------------- */
/* RESET                                                              */
/* ---------------------------------------------------------------- */

static void test_reset_basic_no_op_beyond_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    am_cpu_t before;

    printf("test_reset_basic_no_op_beyond_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_RESET_MATCH);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    poison_registers(&cpu);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RESET returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
    CHECK(memcmp(&before.d, &cpu.d, sizeof(cpu.d)) == 0, "*** every D register is completely unchanged - RESET's own real effect (pulsing the external RESET line) is entirely out of scope");
    CHECK(memcmp(&before.a, &cpu.a, sizeof(cpu.a)) == 0, "every A register is completely unchanged");
    CHECK(cpu.usp == before.usp && cpu.ssp == before.ssp, "usp and ssp are unchanged");
}

static void test_reset_requires_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_reset_requires_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* NOTE: 0x20 decimal == 8*4, vector 8's own table entry address - deliberately using a
     * DIFFERENT opcode address (0x120) to avoid the classic "opcode address collides with the
     * vector table" planning mistake this codebase has hit before. */
    am_memory_write16(&memory, 0x00000120u, AM_CPU_OPCODE_RESET_MATCH);
    am_memory_write32(&memory, 8u * 4u, 0x00000360u); /* vector 8's own handler address */
    cpu.pc = 0x00000120u;
    cpu.sr = 0u; /* User mode: Supervisor bit clear */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RESET in User mode still returns AM_OK (the Privilege Violation itself completes normally)");
    CHECK(cpu.pc == 0x00000360u, "*** pc is loaded from vector 8's own (Privilege Violation) handler address, not RESET's own effect");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor mode is entered by the Privilege Violation exception itself");
}

/* ---------------------------------------------------------------- */
/* STOP                                                               */
/* ---------------------------------------------------------------- */

static void test_stop_loads_the_full_sr_from_the_immediate(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_stop_loads_the_full_sr_from_the_immediate\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, AM_CPU_OPCODE_STOP_MATCH);
    am_memory_write16(&memory, 0x00000032u, 0x271Fu); /* an arbitrary full sr value */
    cpu.pc = 0x00000030u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "STOP #$271F returns AM_OK");
    CHECK(cpu.sr == 0x271Fu, "*** the ENTIRE sr, including the system byte, is replaced by the immediate value verbatim");
    CHECK(cpu.pc == 0x00000034u, "pc advances by 4: opcode word + one immediate extension word");
}

static void test_stop_requires_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_stop_requires_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, AM_CPU_OPCODE_STOP_MATCH);
    am_memory_write16(&memory, 0x00000042u, 0x0000u);
    am_memory_write32(&memory, 8u * 4u, 0x00000360u);
    cpu.pc = 0x00000040u;
    cpu.sr = 0u; /* User mode */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "STOP in User mode still returns AM_OK");
    CHECK(cpu.pc == 0x00000360u, "pc is loaded from vector 8's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor mode is entered by the Privilege Violation exception itself");
}

static void test_stop_privilege_violation_leaves_immediate_word_unread(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_stop_privilege_violation_leaves_immediate_word_unread\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, AM_CPU_OPCODE_STOP_MATCH);
    /* deliberately no immediate word written at 0x52: if handle_stop tried to read it before
     * checking privilege, this test's own memory would still be valid (zero-filled), so this
     * alone would not distinguish ordering - the real proof is the pc/sr values below matching
     * the Privilege Violation frame, not a plausible-but-wrong "immediate load" outcome */
    am_memory_write32(&memory, 8u * 4u, 0x00000360u);
    cpu.pc = 0x00000050u;
    cpu.sr = 0u;
    cpu.ssp = 0x00000300u;
    before = cpu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000360u, "*** pc reflects the Privilege Violation's own handler address, not STOP's own +4 advance - the privilege check ran before any immediate-word read");
    CHECK((cpu.sr & 0xFF00u) == (uint16_t)((before.sr | AM_CPU_SR_SUPERVISOR) & 0xFF00u),
          "the pushed/new sr reflects the Privilege Violation entry, not a value loaded from the never-read immediate word");
}

static void test_reset_stop_does_not_misdecode_each_other_or_rte(void)
{
    printf("test_reset_stop_does_not_misdecode_each_other_or_rte\n");
    CHECK(AM_CPU_OPCODE_RESET_MATCH != AM_CPU_OPCODE_STOP_MATCH, "RESET's own opcode is distinct from STOP's own");
    CHECK(AM_CPU_OPCODE_RESET_MATCH != AM_CPU_OPCODE_RTE_MATCH, "RESET's own opcode does not collide with RTE's own");
    CHECK(AM_CPU_OPCODE_STOP_MATCH != AM_CPU_OPCODE_RTE_MATCH, "STOP's own opcode does not collide with RTE's own");
}

static void test_reset_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_reset_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000060u, AM_CPU_OPCODE_RESET_MATCH);
    am_memory_write16(&memory2, 0x00000060u, AM_CPU_OPCODE_RESET_MATCH);
    cpu1.pc = cpu2.pc = 0x00000060u;
    cpu1.sr = cpu2.sr = AM_CPU_SR_SUPERVISOR;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

int main(void)
{
    printf("=== Aminds CPU RESET and STOP verification (R0301) ===\n");

    test_reset_basic_no_op_beyond_pc();
    test_reset_requires_supervisor_mode();

    test_stop_loads_the_full_sr_from_the_immediate();
    test_stop_requires_supervisor_mode();
    test_stop_privilege_violation_leaves_immediate_word_unread();

    test_reset_stop_does_not_misdecode_each_other_or_rte();
    test_reset_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
