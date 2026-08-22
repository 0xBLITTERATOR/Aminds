/*
 * test_cpu_exg.c
 *
 * Host-Side Automated Validation for R0300 - CPU EXG Dx,Dy / EXG
 * Ax,Ay / EXG Dx,Ay. Same tiny dependency-free [PASS]/[FAIL] style
 * as test_cpu_swap.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * EXG is a genuine register swap with no CCR effect at all and no
 * fallible operation anywhere in its own execution.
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

static uint16_t exg_dd_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_EXG_DD_MATCH | (dx << 9) | dy); }
static uint16_t exg_aa_opcode(unsigned ax, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_EXG_AA_MATCH | (ax << 9) | ay); }
static uint16_t exg_da_opcode(unsigned dx, unsigned ay) { return (uint16_t)(AM_CPU_OPCODE_EXG_DA_MATCH | (dx << 9) | ay); }

/* ---------------------------------------------------------------- */
/* EXG Dx,Dy                                                          */
/* ---------------------------------------------------------------- */

static void test_exg_dd_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_exg_dd_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, exg_dd_opcode(1u, 2u));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x11111111u;
    cpu.d[2] = 0x22222222u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EXG D1,D2 returns AM_OK");
    CHECK(cpu.d[1] == 0x22222222u, "D1 now holds D2's own old value");
    CHECK(cpu.d[2] == 0x11111111u, "D2 now holds D1's own old value");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_exg_dd_same_register_is_true_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_exg_dd_same_register_is_true_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, exg_dd_opcode(3u, 3u));
    cpu.pc = 0x00000020u;
    cpu.d[3] = 0x42424242u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x42424242u, "EXG D3,D3 leaves D3 exactly unchanged - a genuine self-swap no-op");
}

static void test_exg_dd_leaves_ccr_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t all_flags = (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C);

    printf("test_exg_dd_leaves_ccr_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, exg_dd_opcode(1u, 2u));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0x11111111u;
    cpu.d[2] = 0x22222222u;
    cpu.sr = all_flags;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.sr == all_flags, "*** EXG affects NO CCR bits whatsoever - not even an unconditional clear");
}

static void test_exg_dd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_exg_dd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, exg_dd_opcode(1u, 2u));
    cpu.pc = 0x00000040u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xDEAD0002u && cpu.d[2] == 0xDEAD0001u, "D1 and D2 are correctly swapped");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

/* ---------------------------------------------------------------- */
/* EXG Ax,Ay                                                          */
/* ---------------------------------------------------------------- */

static void test_exg_aa_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_exg_aa_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, exg_aa_opcode(1u, 2u));
    cpu.pc = 0x00000050u;
    cpu.a[1] = 0x33333333u;
    cpu.a[2] = 0x44444444u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EXG A1,A2 returns AM_OK");
    CHECK(cpu.a[1] == 0x44444444u, "A1 now holds A2's own old value");
    CHECK(cpu.a[2] == 0x33333333u, "A2 now holds A1's own old value");
}

static void test_exg_aa_with_a7_uses_current_mode_alias(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_exg_aa_with_a7_uses_current_mode_alias\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, exg_aa_opcode(1u, 7u));
    cpu.pc = 0x00000060u;
    cpu.a[1] = 0x55555555u;
    cpu.sr = 0u; /* User mode: A7 aliases usp */
    cpu.usp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[1] == 0x00000300u, "*** A1 now holds the OLD usp value - EXG A1,A7 correctly reads the current-mode stack pointer");
    CHECK(cpu.usp == 0x55555555u, "*** usp now holds A1's own old value - correctly written through the current-mode alias");
}

/* ---------------------------------------------------------------- */
/* EXG Dx,Ay                                                          */
/* ---------------------------------------------------------------- */

static void test_exg_da_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_exg_da_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, exg_da_opcode(1u, 2u));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 0x66666666u;
    cpu.a[2] = 0x77777777u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EXG D1,A2 returns AM_OK");
    CHECK(cpu.d[1] == 0x77777777u, "*** D1 (a data register) now holds A2's own old value directly - no addressing-mode computation involved");
    CHECK(cpu.a[2] == 0x66666666u, "*** A2 (an address register) now holds D1's own old value directly");
}

static void test_exg_da_with_a7_uses_current_mode_alias(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_exg_da_with_a7_uses_current_mode_alias\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, exg_da_opcode(1u, 7u));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 0x88888888u;
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* Supervisor mode: A7 aliases ssp */
    cpu.ssp = 0x00000400u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000400u, "D1 now holds the OLD ssp value, since A7 aliases ssp in Supervisor mode");
    CHECK(cpu.ssp == 0x88888888u, "ssp now holds D1's own old value");
}

static void test_exg_does_not_misdecode_abcd_or_and(void)
{
    printf("test_exg_does_not_misdecode_abcd_or_and\n");
    CHECK((AM_CPU_OPCODE_ABCD_MATCH & AM_CPU_OPCODE_EXG_DD_MASK) != AM_CPU_OPCODE_EXG_DD_MATCH,
          "ABCD's own opcode does not collide with EXG Dx,Dy");
    CHECK((AM_CPU_OPCODE_AND_B_DN_DN_MATCH & AM_CPU_OPCODE_EXG_DD_MASK) != AM_CPU_OPCODE_EXG_DD_MATCH,
          "*** the load-bearing check: AND.B Dn,Dn's own opcode does not collide with EXG Dx,Dy - "
          "confirming the mode=000/001 non-collision reasoning was applied correctly");
    CHECK((AM_CPU_OPCODE_EXG_AA_MATCH & AM_CPU_OPCODE_EXG_DD_MASK) != AM_CPU_OPCODE_EXG_DD_MATCH,
          "EXG Ax,Ay's own opcode does not satisfy EXG Dx,Dy's own mask/match pair");
    CHECK((AM_CPU_OPCODE_EXG_DA_MATCH & AM_CPU_OPCODE_EXG_DD_MASK) != AM_CPU_OPCODE_EXG_DD_MATCH,
          "EXG Dx,Ay's own opcode does not satisfy EXG Dx,Dy's own mask/match pair");
}

static void test_exg_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_exg_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000090u, exg_dd_opcode(1u, 2u));
    am_memory_write16(&memory2, 0x00000090u, exg_dd_opcode(1u, 2u));
    cpu1.pc = cpu2.pc = 0x00000090u;
    cpu1.d[1] = cpu2.d[1] = 0x11111111u;
    cpu1.d[2] = cpu2.d[2] = 0x22222222u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

int main(void)
{
    printf("=== Aminds CPU EXG Dx,Dy / Ax,Ay / Dx,Ay verification (R0300) ===\n");

    test_exg_dd_basic();
    test_exg_dd_same_register_is_true_no_op();
    test_exg_dd_leaves_ccr_completely_unaffected();
    test_exg_dd_targets_correct_registers_only();

    test_exg_aa_basic();
    test_exg_aa_with_a7_uses_current_mode_alias();

    test_exg_da_basic();
    test_exg_da_with_a7_uses_current_mode_alias();

    test_exg_does_not_misdecode_abcd_or_and();
    test_exg_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
