/*
 * test_cpu_ror.c
 *
 * Host-Side Automated Validation for the ROR mnemonic: R0247 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ROR.L #<data>,Dn (quick-immediate count, `.L` size only) mirrors
 * ROL's own R0247 shape. Re-derived from Musashi's own `ror,32,s`
 * handler. X is NOT TOUCHED AT ALL, matching ROL's own finding.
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

static uint16_t ror_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (field << 9) | dst);
}

static void test_ror_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ror_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, ror_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROR.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
    CHECK(cpu.d[0] == 1u, "D0 = rotate_right(2, 1) = 1, confirming the opcode built via the field=0 base MATCH "
          "decodes correctly");
}

static void test_ror_l_wraps_the_bottom_bit_around_to_the_top(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ror_l_wraps_the_bottom_bit_around_to_the_top\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, ror_l_opcode(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u,
          "*** ROTATION: bit 0 (1) wraps around to bit 31, giving 0x80000000 - UNLIKE ASR/LSR, "
          "which would shift this bit out and lose it entirely");
}

static void test_ror_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ror_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 0x0000FF00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x000000FFu,
          "*** field value 0 means shift count 8: rotate_right(0xFF00, 8) = 0xFF, matching ROL's own R0247 convention");
}

static void test_ror_l_x_is_never_touched_regardless_of_carry(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t x_before;

    printf("test_ror_l_x_is_never_touched_regardless_of_carry\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, ror_l_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x00000001u; /* this rotation DOES set C */
    cpu.sr = 0u; /* X starts CLEAR */
    x_before = (uint16_t)(cpu.sr & AM_CPU_SR_X);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this rotation (bit 0 rotated out was 1)");
    CHECK((cpu.sr & AM_CPU_SR_X) == x_before,
          "*** X remains EXACTLY as it was before (clear) even though C was just set - "
          "UNLIKE every Shift instruction (ASL/ASR/LSL/LSR), Rotate never touches X at all");
}

static void test_ror_l_x_stays_set_when_it_was_set_beforehand(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ror_l_x_stays_set_when_it_was_set_beforehand\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, ror_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x80000000u; /* this rotation does NOT set C (bit 0 is 0) */
    cpu.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear this time (bit 0 rotated out was 0)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u,
          "*** X remains SET, even though C is now clear - X is completely independent of this "
          "instruction's own C computation");
}

static void test_ror_l_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ror_l_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, ror_l_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROR");
}

static void test_ror_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ror_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, ror_l_opcode(1u, 3u));
    cpu.pc = 0x00000070u;
    poison_registers(&cpu);
    cpu.d[3] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 5u, "D3 = rotate_right(10, 1) = 5");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_ror_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_ror_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, ror_l_opcode(1u, 0u));
    cpu.pc = 0x00000080u;
    cpu.d[0] = 2u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_ror_l_does_not_misdecode_rol_or_asr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ror_l_does_not_misdecode_rol_or_asr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000090u, (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 0x00000001u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000002u, "an ROL-shaped opcode (bit 8 = 1) is decoded as ROL's own real effect, "
          "not ROR's own right rotation");

    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0x80000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0xC0000000u, "an ASR-shaped opcode (tt = 00) still decodes as ASR's own real effect "
          "(sign-extended, not rotated), not ROR's own handler - ROR.L's mask never matches this opcode");
}

static void test_ror_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_ror_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, ror_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000B0u, ror_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[1] = 28u;
    cpu_b.d[1] = 28u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROR.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0247: ROR.L #<data>,Dn - quick-immediate count, register form) ===\n\n");

    test_ror_l_returns_ok_and_advances_pc();
    test_ror_l_wraps_the_bottom_bit_around_to_the_top();
    test_ror_l_data_field_zero_means_eight();
    test_ror_l_x_is_never_touched_regardless_of_carry();
    test_ror_l_x_stays_set_when_it_was_set_beforehand();
    test_ror_l_v_is_always_clear();
    test_ror_l_targets_correct_register_only();
    test_ror_l_leaves_system_byte_unaffected();
    test_ror_l_does_not_misdecode_rol_or_asr_shaped_opcode();
    test_ror_l_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
