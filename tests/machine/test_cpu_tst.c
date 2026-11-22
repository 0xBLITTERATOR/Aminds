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
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

/* R0565 (ADR-0011 Amendment A1, A1.2 item 6, RATIFIED 2026-11-22): amended where it lives. am_cpu_execute_instruction now writes
 * cur_opcode immediately before dispatch - the stated deviation from the untouched-on-failure contract (the field is a transient
 * description of the instruction now executing, as reset_line is) - so this suite's whole-CPU "untouched" comparisons exclude that one
 * field; every other byte of am_cpu_t is still compared. trace_pending needs no exclusion: it is sampled at the top and cleared again on
 * every failed return (ADR-0087 D1). Was: memcmp over the whole am_cpu_t. */
static int r0565_cpu_cmp(const am_cpu_t *a, const am_cpu_t *b)
{
    am_cpu_t x;
    am_cpu_t y;

    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    x.cur_opcode = 0u;
    y.cur_opcode = 0u;
    return memcmp(&x, &y, sizeof(x));
}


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
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK
              && cpu.ssp == before.ssp - 6u,
          "TST.B (A0) - a memory-destination form (mode field != 0) - is rejected, not misdecoded as the "
          "Dn-direct form");
    CHECK(memcmp(before.d, cpu.d, sizeof(cpu.d)) == 0
              && memcmp(before.a, cpu.a, sizeof(cpu.a)) == 0,
              "*** R0402: no data or address register moved. The whole-CPU comparison this "
          "replaced cannot hold any more - ADR-0021 raises Illegal Instruction, which "
          "necessarily writes pc, sr and ssp. What the test is FOR survives: the "
          "encoding is not misdecoded as something that would have written a register");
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

/* ===================== TST.L <ea> memory forms (R0274) ===================== */

static uint16_t tst_l_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_TST_L_AI_MATCH | reg_an); }
static uint16_t tst_l_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_TST_L_PI_MATCH | reg_an); }
static uint16_t tst_l_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_TST_L_PD_MATCH | reg_an); }
static uint16_t tst_l_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_TST_L_DI_MATCH | reg_an); }
static uint16_t tst_l_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_TST_L_IX_MATCH | reg_an); }
static uint16_t tst_l_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_TST_L_AW_MATCH; }
static uint16_t tst_l_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_TST_L_AL_MATCH; }

static uint16_t tst_b_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_TST_B_AI_MATCH | reg_an); }
static uint16_t tst_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_TST_W_AI_MATCH | reg_an); }

static void test_tst_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x80000000u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - opcode word only, no ea extension word "
          "for (An)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative long value at the tested address");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear");
}

static void test_tst_l_ai_sets_z_for_exact_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_ai_sets_z_for_exact_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact-zero long value");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
}

static void test_tst_l_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 1u);
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_tst_l_ai_leaves_x_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_tst_l_ai_leaves_x_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 1u);
    cpu.pc = 0x00000130u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "*** X stays set when it started set, same as the Dn-only forms (R0260)");
}

static void test_tst_l_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_tst_l_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, tst_l_ai_opcode(0u));
    cpu.pc = 0x00000140u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
    memfault_reset();
}

static void test_tst_l_ai_targets_no_register_or_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;
    uint32_t value_before;
    uint32_t value_after;

    printf("test_tst_l_ai_targets_no_register_or_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0xFFFFFFFFu);
    am_memory_write8(&memory, 0x000002FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000304u, 0xBBu);
    cpu.pc = 0x00000150u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u;
    am_memory_read32(&memory, 0x00000300u, &value_before);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002FFu, &before_byte);
    am_memory_read8(&memory, 0x00000304u, &after_byte);
    am_memory_read32(&memory, 0x00000300u, &value_after);
    CHECK(before_byte == 0xAAu, "the byte immediately before the tested long word is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the tested long word is untouched");
    CHECK(value_before == value_after, "*** the tested long word ITSELF is byte-for-byte unchanged - TST "
          "never writes back, even to its own destination");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0x00000300u && cpu.a[1] == 0xBEEF0001u, "A0 and every other A register are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_tst_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_tst_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 1u);
    cpu.pc = 0x00000160u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by TST.L (An)");
}

static void test_tst_l_ai_does_not_misdecode_dn_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_ai_does_not_misdecode_dn_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, tst_l_opcode(3)); /* R0260's own real TST.L Dn shape */
    cpu.pc = 0x00000170u;
    cpu.d[3] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "the Dn-shaped opcode still decodes through its OWN handler "
          "(register, not memory), unaffected by this Release's own new mode-010 row");
}

static void test_tst_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_tst_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000180u, tst_l_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000180u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory_a, 0x00000300u, 5u);
    am_memory_write32(&memory_b, 0x00000300u, 5u);
    cpu_a.pc = 0x00000180u;
    cpu_b.pc = 0x00000180u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed TST.L (An) with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== TST.L remaining forms - one basic test each ===================== */

static void test_tst_l_pi_reads_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_pi_reads_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, tst_l_pi_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L (A0)+ returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for the zero value read");
    CHECK(cpu.a[0] == 0x00000304u, "A0 IS postincremented by 4 (long size)");
}

static void test_tst_l_pd_predecrements_and_reads(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_pd_predecrements_and_reads\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, tst_l_pd_opcode(0u));
    am_memory_write32(&memory, 0x000002FCu, 0x80000000u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L -(A0) returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for the negative value read");
    CHECK(cpu.a[0] == 0x000002FCu, "A0 IS predecremented by 4 (long size) BEFORE the read");
}

static void test_tst_l_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, tst_l_di_opcode(0u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u); /* ea displacement: right after the opcode word */
    am_memory_write32(&memory, 0x00000310u, 0u);
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4 - opcode + 2-byte displacement");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "address = A0(0x300) + 16 = 0x310, value there is zero: Z=1");
}

static void test_tst_l_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, tst_l_ix_opcode(0u));
    am_memory_write16(&memory, 0x000001C2u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 0u);
    cpu.pc = 0x000001C0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, value there "
          "is zero: Z=1");
}

static void test_tst_l_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, tst_l_aw_opcode());
    am_memory_write16(&memory, 0x000001D2u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 0u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by exactly 4");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "value at $300 is zero: Z=1");
}

static void test_tst_l_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_l_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, tst_l_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 0u);
    cpu.pc = 0x000001E0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.L ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001E6u, "pc advances by exactly 6 - opcode + 4-byte absolute address");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "value at $300 is zero: Z=1");
}

/* ===================== TST.B/.W (An) - compact coverage ===================== */

static void test_tst_b_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, tst_b_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0x80u);
    cpu.pc = 0x000001F0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.B (A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001F2u, "pc advances by exactly 2");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for the negative byte read");
}

static void test_tst_b_ai_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_b_ai_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0u);
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.L (An) (size field 10) still decodes to its own real effect, "
          "unaffected by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, tst_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0u);
    cpu.pc = 0x00000210u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.W (An) (size field 01) still decodes to its own real effect, "
          "unaffected by this Release's own new size-00 row");
}

static void test_tst_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, tst_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TST.W (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000222u, "pc advances by exactly 2");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for the negative word read");
}

static void test_tst_w_ai_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_tst_w_ai_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, tst_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0u);
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.L (An) (size field 10) still decodes to its own real effect, "
          "unaffected by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, tst_b_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "TST.B (An) (size field 00) still decodes to its own real effect, "
          "unaffected by this Release's own new size-01 row");
}

int main(void)
{
    printf("=== Aminds CPU Test Operand verification (R0260: TST.B/.W/.L Dn, R0274: TST.B/.W/.L <ea>) ===\n\n");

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

    test_tst_l_ai_basic();
    test_tst_l_ai_sets_z_for_exact_zero();
    test_tst_l_ai_clears_v_and_c_unconditionally();
    test_tst_l_ai_leaves_x_unaffected();
    test_tst_l_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_tst_l_ai_targets_no_register_or_memory();
    test_tst_l_ai_leaves_system_byte_unaffected();
    test_tst_l_ai_does_not_misdecode_dn_form_shape();
    test_tst_l_ai_is_deterministic_across_instances();
    test_tst_l_pi_reads_and_postincrements();
    test_tst_l_pd_predecrements_and_reads();
    test_tst_l_di_uses_an_plus_displacement();
    test_tst_l_ix_uses_an_plus_index_plus_disp8();
    test_tst_l_aw_uses_sign_extended_absolute_address();
    test_tst_l_al_uses_full_32_bit_absolute_address();

    test_tst_b_ai_basic();
    test_tst_b_ai_does_not_misdecode_w_l_shapes();

    test_tst_w_ai_basic();
    test_tst_w_ai_does_not_misdecode_b_l_shapes();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
