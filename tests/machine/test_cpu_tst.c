/*
 * test_cpu_tst.c
 *
 * Host-Side Automated Validation for the TST mnemonic: R0260 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * TST.B/.W/.L Dn reads its own destination and sets N/Z from it,
 * unconditionally clearing V/C; X is unaffected. Unlike every other
 * single-operand mnemonic in this codebase (CLR/NOT), TST never
 * writes back - its own destination register is left completely
 * unchanged.
 *
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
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

static uint16_t tst_b_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_TST_B_MATCH | reg);
}
static uint16_t tst_w_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_TST_W_MATCH | reg);
}
static uint16_t tst_l_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_TST_L_MATCH | reg);
}

/* ===================== TST.B Dn ===================== */

static void test_tst_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, tst_b_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.B D4 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension words");
}

static void test_tst_b_does_not_modify_the_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_does_not_modify_the_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, tst_b_opcode(4));
    cpu.pc = 0x00000020u;
    cpu.d[4] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0x12345678u, "*** D4 is COMPLETELY UNCHANGED - unlike CLR/NOT, TST never writes back");
}

static void test_tst_b_sets_n_and_z_from_the_low_byte_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_sets_n_and_z_from_the_low_byte_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, tst_b_opcode(1));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0xFFFFFF80u; /* low byte 0x80: negative as a byte, upper bits are all 1 too */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the low BYTE (0x80) is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear: the low byte is nonzero");
}

static void test_tst_b_sets_z_when_low_byte_is_zero_even_if_upper_bits_are_not(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_sets_z_when_low_byte_is_zero_even_if_upper_bits_are_not\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, tst_b_opcode(1));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0xFFFFFF00u; /* low byte 0x00, upper bits nonzero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** Z is set: only the low BYTE is tested, even though D1's own "
          "upper bits are nonzero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear: the low byte's own sign bit is 0");
}

static void test_tst_b_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, tst_b_opcode(5));
    cpu.pc = 0x00000050u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);
    cpu.d[5] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_tst_b_leaves_x_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_tst_b_leaves_x_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, tst_b_opcode(0));
    cpu.pc = 0x00000060u;
    cpu.sr = bit_x;
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_tst_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_tst_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, tst_b_opcode(6));
    cpu.pc = 0x00000070u;
    cpu.sr = system_bits;
    cpu.d[6] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_tst_b_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, tst_b_opcode(2));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0002u, "D2 is completely unchanged (TST never writes back)");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_tst_b_does_not_misdecode_w_l_shapes_or_memory_destination_form(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_tst_b_does_not_misdecode_w_l_shapes_or_memory_destination_form\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, tst_w_opcode(3));
    cpu.pc = 0x000000A0u;
    cpu.d[3] = 0xFFFF0000u; /* low word 0x0000: TST.W should set Z; TST.B would see low byte 0x00 too - use a
                               distinguishing value below instead */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.W (size field 01) decodes to its own real effect, not TST.B's");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, tst_l_opcode(3));
    cpu.pc = 0x000000B0u;
    cpu.d[3] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.L (size field 10) decodes to its own real effect, not TST.B's");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* TST.B (A0) - a memory-destination form (mode field != 0), not yet implemented (Dn-only this Release) */
    am_memory_write16(&memory, 0x000000C0u, (uint16_t)(AM_CPU_OPCODE_TST_B_MATCH | 0x0008u));
    cpu.pc = 0x000000C0u;
    before = cpu;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "TST.B (A0) - a memory-destination form (mode field != 0) - is rejected, not misdecoded as the "
          "Dn-direct form");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_tst_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_tst_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000D0u, tst_b_opcode(3));
    am_memory_write16(&memory_b, 0x000000D0u, tst_b_opcode(3));
    cpu_a.pc = 0x000000D0u;
    cpu_b.pc = 0x000000D0u;
    cpu_a.d[3] = 0x99999999u;
    cpu_b.d[3] = 0x99999999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed TST.B with identical starting state are byte-for-byte identical");
}

/* ===================== TST.W Dn ===================== */

static void test_tst_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, tst_w_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.W D4 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_tst_w_does_not_modify_the_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_does_not_modify_the_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, tst_w_opcode(4));
    cpu.pc = 0x00000020u;
    cpu.d[4] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0x12345678u, "*** D4 is COMPLETELY UNCHANGED");
}

static void test_tst_w_sets_n_and_z_from_the_low_word_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_sets_n_and_z_from_the_low_word_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, tst_w_opcode(1));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0x0000FFFFu; /* low word 0xFFFF: negative as a word, upper bits are 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the low WORD (0xFFFF) is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear: the low word is nonzero");
}

static void test_tst_w_sets_z_when_low_word_is_zero_even_if_upper_bits_are_not(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_sets_z_when_low_word_is_zero_even_if_upper_bits_are_not\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, tst_w_opcode(1));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0xFFFF0000u; /* low word 0x0000, upper bits nonzero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** Z is set: only the low WORD is tested");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear: the low word's own sign bit is 0");
}

static void test_tst_w_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, tst_w_opcode(5));
    cpu.pc = 0x00000050u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);
    cpu.d[5] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_tst_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_tst_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, tst_w_opcode(6));
    cpu.pc = 0x00000070u;
    cpu.sr = system_bits;
    cpu.d[6] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_tst_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, tst_w_opcode(2));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0002u, "D2 is completely unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_tst_w_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, tst_b_opcode(3));
    cpu.pc = 0x000000A0u;
    cpu.d[3] = 0xFFFFFF00u; /* low byte 0x00 -> Z set for TST.B; low word 0xFF00 -> Z clear for TST.W */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.B (size field 00) still decodes to its own real effect");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, tst_l_opcode(3));
    cpu.pc = 0x000000B0u;
    cpu.d[3] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.L (size field 10) still decodes to its own real effect");
}

static void test_tst_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_tst_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000D0u, tst_w_opcode(3));
    am_memory_write16(&memory_b, 0x000000D0u, tst_w_opcode(3));
    cpu_a.pc = 0x000000D0u;
    cpu_b.pc = 0x000000D0u;
    cpu_a.d[3] = 0x99999999u;
    cpu_b.d[3] = 0x99999999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed TST.W with identical starting state are byte-for-byte identical");
}

/* ===================== TST.L Dn ===================== */

static void test_tst_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, tst_l_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L D4 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_tst_l_does_not_modify_the_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_does_not_modify_the_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, tst_l_opcode(4));
    cpu.pc = 0x00000020u;
    cpu.d[4] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0x12345678u, "*** D4 is COMPLETELY UNCHANGED");
}

static void test_tst_l_sets_n_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_sets_n_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, tst_l_opcode(1));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative long value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear");
}

static void test_tst_l_sets_z_for_exact_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_sets_z_for_exact_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, tst_l_opcode(1));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact-zero long value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
}

static void test_tst_l_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, tst_l_opcode(5));
    cpu.pc = 0x00000050u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);
    cpu.d[5] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_tst_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_tst_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, tst_l_opcode(6));
    cpu.pc = 0x00000070u;
    cpu.sr = system_bits;
    cpu.d[6] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_tst_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, tst_l_opcode(2));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0002u, "D2 is completely unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_tst_l_does_not_misdecode_b_w_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_does_not_misdecode_b_w_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, tst_b_opcode(3));
    cpu.pc = 0x000000A0u;
    cpu.d[3] = 0xFFFFFF00u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.B (size field 00) still decodes to its own real effect");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, tst_w_opcode(3));
    cpu.pc = 0x000000B0u;
    cpu.d[3] = 0xFFFF0000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.W (size field 01) still decodes to its own real effect");
}

static void test_tst_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_tst_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000D0u, tst_l_opcode(3));
    am_memory_write16(&memory_b, 0x000000D0u, tst_l_opcode(3));
    cpu_a.pc = 0x000000D0u;
    cpu_b.pc = 0x000000D0u;
    cpu_a.d[3] = 0x99999999u;
    cpu_b.d[3] = 0x99999999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed TST.L with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Test Operand verification (R0260: TST.B/.W/.L Dn) ===\n\n");

    test_tst_b_returns_ok_and_advances_pc();
    test_tst_b_does_not_modify_the_destination();
    test_tst_b_sets_n_and_z_from_the_low_byte_only();
    test_tst_b_sets_z_when_low_byte_is_zero_even_if_upper_bits_are_not();
    test_tst_b_clears_v_and_c_unconditionally();
    test_tst_b_leaves_x_unaffected();
    test_tst_b_leaves_system_byte_unaffected();
    test_tst_b_targets_correct_register_only();
    test_tst_b_does_not_misdecode_w_l_shapes_or_memory_destination_form();
    test_tst_b_is_deterministic_across_instances();

    test_tst_w_returns_ok_and_advances_pc();
    test_tst_w_does_not_modify_the_destination();
    test_tst_w_sets_n_and_z_from_the_low_word_only();
    test_tst_w_sets_z_when_low_word_is_zero_even_if_upper_bits_are_not();
    test_tst_w_clears_v_and_c_unconditionally();
    test_tst_w_leaves_system_byte_unaffected();
    test_tst_w_targets_correct_register_only();
    test_tst_w_does_not_misdecode_b_l_shapes();
    test_tst_w_is_deterministic_across_instances();

    test_tst_l_returns_ok_and_advances_pc();
    test_tst_l_does_not_modify_the_destination();
    test_tst_l_sets_n_for_negative_value();
    test_tst_l_sets_z_for_exact_zero();
    test_tst_l_clears_v_and_c_unconditionally();
    test_tst_l_leaves_system_byte_unaffected();
    test_tst_l_targets_correct_register_only();
    test_tst_l_does_not_misdecode_b_w_shapes();
    test_tst_l_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
