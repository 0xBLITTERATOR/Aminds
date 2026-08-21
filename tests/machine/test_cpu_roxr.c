/*
 * test_cpu_roxr.c
 *
 * Host-Side Automated Validation for the ROXR mnemonic: R0248 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ROXR.L #<data>,Dn (quick-immediate count, `.L` size only) reuses
 * the Shift/Rotate family's own table shape (`tt = 10`, Rotate
 * through Extend). Re-derived from Musashi's own `roxr,32,s` handler
 * and independently hand/numerically verified.
 *
 * Same "33-bit rotation" mechanic as ROXL (see test_cpu_roxl.c's own
 * header comment), mirrored in the opposite direction: the OLD X
 * value rotates INTO bit 31 (the bit vacated at the top by a right
 * rotation), and the NEW C and X are set TOGETHER to the bit rotated
 * out of bit 0.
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

static uint16_t roxr_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_MATCH | (field << 9) | dst);
}

static void test_roxr_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, roxr_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 2u;
    cpu.sr = 0u; /* X clear */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXR.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
    CHECK(cpu.d[0] == 1u, "D0 = roxr(2, x=0, count=1) = 1, confirming the opcode built via the field=0 base MATCH "
          "decodes correctly");
}

static void test_roxr_l_old_x_rotates_into_the_vacated_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_old_x_rotates_into_the_vacated_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, roxr_l_opcode(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 0u;
    cpu.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u,
          "*** with the SAME operand (0) but X starting SET, the OLD X value rotates into bit 31, giving "
          "0x80000000 - proof that X is consumed as an INPUT to the rotation, unlike ROR which has no such input");
}

static void test_roxr_l_same_operand_with_x_clear_does_not_set_the_vacated_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_same_operand_with_x_clear_does_not_set_the_vacated_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, roxr_l_opcode(1u, 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 0u;
    cpu.sr = 0u; /* X starts CLEAR */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0u,
          "*** the SAME operand (0) with X starting CLEAR leaves the vacated bit 31 clear - the two tests "
          "together isolate old X's own role as a genuine rotation input, not a coincidence of the operand");
}

static void test_roxr_l_sets_c_and_x_together_when_bit0_was_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_sets_c_and_x_together_when_bit0_was_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, roxr_l_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u; /* X starts CLEAR, yet bit 0 rotated out is 1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "D0 = roxr(0x00000001, x=0, count=1) = 0x00000000");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is SET (bit 0 rotated out was 1)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u,
          "*** X is set to the SAME new value as C, even though X started CLEAR - "
          "unlike ROR, where C and X are entirely independent");
}

static void test_roxr_l_clears_c_and_x_together_when_bit0_was_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_clears_c_and_x_together_when_bit0_was_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, roxr_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0xFFFFFFFEu;
    cpu.sr = AM_CPU_SR_X; /* X starts SET, yet bit 0 rotated out is 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xFFFFFFFFu, "D0 = roxr(0xFFFFFFFE, x=1, count=1) = 0xFFFFFFFF (old X fills bit 31)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEAR (bit 0 rotated out was 0)");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u,
          "*** X is CLEARED to match the new C, even though X started SET - the old X was fully "
          "consumed as this rotation's input and does not persist on its own");
}

static void test_roxr_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x0000FF00u;
    cpu.sr = 0u; /* X clear throughout the 8-bit rotation */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x000000FFu,
          "*** field value 0 means shift count 8: roxr(0xFF00, x=0, count=8) = 0xFF, matching ROR's own "
          "R0247 convention");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u, "C and X both clear (bit rotated out at count 8 was 0)");
}

static void test_roxr_l_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, roxr_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROXR");
}

static void test_roxr_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, roxr_l_opcode(1u, 3u));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);
    cpu.d[3] = 10u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 5u, "D3 = roxr(10, x=0, count=1) = 5");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_roxr_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_roxr_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, roxr_l_opcode(1u, 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 2u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_roxr_l_does_not_misdecode_rol_ror_or_roxl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxr_l_does_not_misdecode_rol_ror_or_roxl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0x00000002u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROR-shaped opcode (tt = 11) is decoded as ROR's own real effect "
          "(plain rotate, X untouched), not ROXR's own rotate-through-X handler");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X remains clear after that ROR opcode - confirming ROXR's own "
          "handler was not the one invoked");

    am_memory_write16(&memory, 0x000000B0u, (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000B0u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROL-shaped opcode (tt = 11, bit 8 = 1) still decodes as ROL's own real "
          "effect, not ROXR's own right-rotate-through-X handler - ROXR.L's mask never matches this opcode");

    am_memory_write16(&memory, 0x000000C0u, (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000C0u;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000002u, "a ROXL-shaped opcode (bit 8 = 1) decodes as ROXL's own real effect "
          "(rotate left through X), not ROXR's own right-rotate handler");
}

static void test_roxr_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_roxr_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000D0u, roxr_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000D0u, roxr_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000D0u;
    cpu_b.pc = 0x000000D0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;
    cpu_a.sr = AM_CPU_SR_X;
    cpu_b.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROXR.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0248: ROXR.L #<data>,Dn - quick-immediate count, register form) ===\n\n");

    test_roxr_l_returns_ok_and_advances_pc();
    test_roxr_l_old_x_rotates_into_the_vacated_bit();
    test_roxr_l_same_operand_with_x_clear_does_not_set_the_vacated_bit();
    test_roxr_l_sets_c_and_x_together_when_bit0_was_one();
    test_roxr_l_clears_c_and_x_together_when_bit0_was_zero();
    test_roxr_l_data_field_zero_means_eight();
    test_roxr_l_v_is_always_clear();
    test_roxr_l_targets_correct_register_only();
    test_roxr_l_leaves_system_byte_unaffected();
    test_roxr_l_does_not_misdecode_rol_ror_or_roxl_shaped_opcode();
    test_roxr_l_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
