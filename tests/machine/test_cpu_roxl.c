/*
 * test_cpu_roxl.c
 *
 * Host-Side Automated Validation for the ROXL mnemonic: R0248 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ROXL.L #<data>,Dn (quick-immediate count, `.L` size only) reuses
 * the Shift/Rotate family's own table shape (`tt = 10`, Rotate
 * through Extend). Re-derived from Musashi's own `roxl,32,s` handler
 * and independently hand/numerically verified.
 *
 * X plays a role found in NEITHER Shift (ASL/ASR/LSL/LSR, X=C both
 * newly computed) NOR plain Rotate (ROL/ROR, X never touched): the
 * OLD X value rotates INTO the result as an input (filling the bit
 * vacated at the far end), and the NEW C and X are then set TOGETHER
 * to the bit rotated out - a 33-bit rotation, not a 32-bit one.
 *
 * R0252 extends this file in place with `ROXL.L Dx,Dy` (register-
 * count form), the LAST remaining register-count Shift/Rotate
 * mnemonic pair. The rotation is 33-bit (32 data bits plus X), so its
 * own period is 33: `effective_shift = orig_shift % 33`. UNLIKE
 * ROL/ROR's own register-count form (R0251), where `orig_shift == 0`
 * and `orig_shift == 32` diverged in C, ROXL's/ROXR's own two
 * zero-equivalent inputs (`orig_shift == 0` and `orig_shift == 33`)
 * behave IDENTICALLY: the destination is unchanged and C simply
 * mirrors X's own current value in both cases. For `effective_shift`
 * in 1-32, the same "old X rotates in, new C/X set together" mechanic
 * this file's own quick-count R0248 tests established generalizes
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

static uint16_t roxl_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_MATCH | (field << 9) | dst);
}

static void test_roxl_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 1u;
    cpu.sr = 0u; /* X clear */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXL.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
    CHECK(cpu.d[0] == 2u, "D0 = roxl(1, x=0, count=1) = 2, confirming the opcode built via the field=0 base MATCH "
          "decodes correctly");
}

static void test_roxl_l_old_x_rotates_into_the_vacated_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_old_x_rotates_into_the_vacated_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 0u;
    cpu.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u,
          "*** with the SAME operand (0) but X starting SET, the OLD X value rotates into bit 0, giving 1 - "
          "proof that X is consumed as an INPUT to the rotation, unlike ROL which has no such input");
}

static void test_roxl_l_same_operand_with_x_clear_does_not_set_the_vacated_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_same_operand_with_x_clear_does_not_set_the_vacated_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 0u;
    cpu.sr = 0u; /* X starts CLEAR */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0u,
          "*** the SAME operand (0) with X starting CLEAR leaves the vacated bit 0 clear - the two tests "
          "together isolate old X's own role as a genuine rotation input, not a coincidence of the operand");
}

static void test_roxl_l_sets_c_and_x_together_when_bit31_was_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_sets_c_and_x_together_when_bit31_was_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = 0u; /* X starts CLEAR, yet bit 31 rotated out is 1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "D0 = roxl(0x80000000, x=0, count=1) = 0x00000000");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is SET (bit 31 rotated out was 1)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u,
          "*** X is set to the SAME new value as C, even though X started CLEAR - "
          "unlike ROL, where C and X are entirely independent");
}

static void test_roxl_l_clears_c_and_x_together_when_bit31_was_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_clears_c_and_x_together_when_bit31_was_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x7FFFFFFFu;
    cpu.sr = AM_CPU_SR_X; /* X starts SET, yet bit 31 rotated out is 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xFFFFFFFFu, "D0 = roxl(0x7FFFFFFF, x=1, count=1) = 0xFFFFFFFF (old X fills bit 0)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEAR (bit 31 rotated out was 0)");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u,
          "*** X is CLEARED to match the new C, even though X started SET - the old X was fully "
          "consumed as this rotation's input and does not persist on its own");
}

static void test_roxl_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x000000FFu;
    cpu.sr = 0u; /* X clear throughout the 8-bit rotation */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0000FF00u,
          "*** field value 0 means shift count 8: roxl(0xFF, x=0, count=8) = 0xFF00, matching ROL's own "
          "R0247 convention");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u, "C and X both clear (bit rotated out at count 8 was 0)");
}

static void test_roxl_l_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROXL");
}

static void test_roxl_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, roxl_l_opcode(1u, 3u));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);
    cpu.d[3] = 5u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = roxl(5, x=0, count=1) = 10");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_roxl_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_roxl_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_roxl_l_does_not_misdecode_rol_ror_or_roxr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_does_not_misdecode_rol_ror_or_roxr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROL-shaped opcode (tt = 11) is decoded as ROL's own real effect "
          "(plain rotate, X untouched), not ROXL's own rotate-through-X handler");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X remains clear after that ROL opcode - confirming ROXL's own "
          "handler was not the one invoked");

    am_memory_write16(&memory, 0x000000B0u, (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000B0u;
    cpu.d[0] = 0x00000002u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROR-shaped opcode (tt = 11, bit 8 = 0) still decodes as ROR's own real "
          "effect, not ROXL's own left-rotate-through-X handler - ROXL.L's mask never matches this opcode");

    am_memory_write16(&memory, 0x000000C0u, (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000C0u;
    cpu.d[0] = 0x00000002u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROXR-shaped opcode (bit 8 = 0) decodes as ROXR's own real effect "
          "(rotate right through X), not ROXL's own left-rotate handler");
}

static void test_roxl_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_roxl_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000D0u, roxl_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000D0u, roxl_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000D0u;
    cpu_b.pc = 0x000000D0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;
    cpu_a.sr = AM_CPU_SR_X;
    cpu_b.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROXL.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0252: ROXL.L Dx,Dy (register-count form) */

static uint16_t roxl_l_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_roxl_l_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, roxl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = 0u; /* X clear */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXL.L D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000000E2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK(cpu.d[0] == 2u, "D0 = roxl(1, x=0, shift=1) = 2, confirming the count comes from D1's own value");
}

static void test_roxl_l_r_effective_shift_zero_equivalence_for_orig_shift_0_and_33(void)
{
    am_cpu_t cpu_zero_x1 = {0};
    am_cpu_t cpu_33_x1 = {0};
    am_cpu_t cpu_zero_x0 = {0};
    am_cpu_t cpu_33_x0 = {0};
    am_memory_t memory_zero_x1 = {0};
    am_memory_t memory_33_x1 = {0};
    am_memory_t memory_zero_x0 = {0};
    am_memory_t memory_33_x0 = {0};

    printf("test_roxl_l_r_effective_shift_zero_equivalence_for_orig_shift_0_and_33\n");

    am_cpu_init(&cpu_zero_x1);
    am_memory_init(&memory_zero_x1);
    am_memory_write16(&memory_zero_x1, 0x000000F0u, roxl_l_r_opcode(1u, 0u));
    cpu_zero_x1.pc = 0x000000F0u;
    cpu_zero_x1.d[1] = 0u; /* orig_shift = 0 */
    cpu_zero_x1.d[0] = 5u;
    cpu_zero_x1.sr = AM_CPU_SR_X; /* X set */
    am_cpu_execute_instruction(&cpu_zero_x1, &memory_zero_x1);

    am_cpu_init(&cpu_33_x1);
    am_memory_init(&memory_33_x1);
    am_memory_write16(&memory_33_x1, 0x00000100u, roxl_l_r_opcode(1u, 0u));
    cpu_33_x1.pc = 0x00000100u;
    cpu_33_x1.d[1] = 33u; /* orig_shift = 33, the ONLY other multiple of 33 reachable */
    cpu_33_x1.d[0] = 5u; /* the SAME operand */
    cpu_33_x1.sr = AM_CPU_SR_X; /* the SAME starting X */
    am_cpu_execute_instruction(&cpu_33_x1, &memory_33_x1);

    CHECK(cpu_zero_x1.d[0] == 5u && cpu_33_x1.d[0] == 5u, "both orig_shift == 0 and orig_shift == 33 leave the "
          "destination completely unchanged");
    CHECK((cpu_zero_x1.sr & AM_CPU_SR_C) != 0u && (cpu_33_x1.sr & AM_CPU_SR_C) != 0u,
          "*** UNLIKE ROL/ROR's own R0251 divergence, both cases produce the SAME C outcome (SET, mirroring "
          "X = 1) - ROXL's own two zero-equivalent inputs do not diverge");

    am_cpu_init(&cpu_zero_x0);
    am_memory_init(&memory_zero_x0);
    am_memory_write16(&memory_zero_x0, 0x00000110u, roxl_l_r_opcode(1u, 0u));
    cpu_zero_x0.pc = 0x00000110u;
    cpu_zero_x0.d[1] = 0u;
    cpu_zero_x0.d[0] = 5u;
    cpu_zero_x0.sr = 0u; /* X clear */
    am_cpu_execute_instruction(&cpu_zero_x0, &memory_zero_x0);

    am_cpu_init(&cpu_33_x0);
    am_memory_init(&memory_33_x0);
    am_memory_write16(&memory_33_x0, 0x00000120u, roxl_l_r_opcode(1u, 0u));
    cpu_33_x0.pc = 0x00000120u;
    cpu_33_x0.d[1] = 33u;
    cpu_33_x0.d[0] = 5u;
    cpu_33_x0.sr = 0u;
    am_cpu_execute_instruction(&cpu_33_x0, &memory_33_x0);

    CHECK((cpu_zero_x0.sr & AM_CPU_SR_C) == 0u && (cpu_33_x0.sr & AM_CPU_SR_C) == 0u,
          "with X starting CLEAR, both cases produce C CLEAR too - ruling out an implementation that "
          "unconditionally sets C regardless of X's own current value");
}

static void test_roxl_l_r_effective_shift_32_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_effective_shift_32_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, roxl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000130u;
    cpu.d[1] = 32u; /* orig_shift = 32 = effective_shift (32 % 33 = 32), the maximal rotation amount */
    cpu.d[0] = 1u;
    cpu.sr = AM_CPU_SR_X; /* X set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u,
          "*** effective_shift == 32 (the widest possible rotation, avoided-UB boundary in the implementation): "
          "roxl(1, x=1, shift=32) = 0x80000000 - the old X value has rotated all the way to bit 31");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) != 0u, "new C/X = bit 0 of the original value (1), which is 1");
}

static void test_roxl_l_r_old_x_rotates_into_a_general_position_not_just_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_old_x_rotates_into_a_general_position_not_just_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, roxl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[1] = 2u; /* effective_shift = 2, unlike the quick-count form's own shift=1-only tests */
    cpu.d[0] = 0u;
    cpu.sr = AM_CPU_SR_X; /* X set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 2u,
          "*** with a 2-position rotation, the old X value lands at BIT 1 (not bit 0) - roxl(0, x=1, shift=2) "
          "= 2, generalizing the quick-count form's own single-position finding to any rotation amount");
}

static void test_roxl_l_r_count_register_masked_and_reduced_modulo_33(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_count_register_masked_and_reduced_modulo_33\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, roxl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000150u;
    cpu.d[1] = 99u; /* 99 & 0x3F = 35 (outer mask), then 35 % 33 = 2 (33-bit periodicity reduction) */
    cpu.d[0] = 0u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 2u,
          "*** D1 = 99 is masked to orig_shift = 99 & 0x3F = 35, then reduced to effective_shift = 35 % 33 = 2, "
          "giving roxl(0, x=1, shift=2) = 2 - both maskings demonstrated together");
}

static void test_roxl_l_r_same_register_for_count_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_same_register_for_count_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, roxl_l_r_opcode(3u, 3u));
    cpu.pc = 0x00000160u;
    cpu.d[3] = 2u; /* serves as BOTH the count (2) and the value being rotated (2) */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 8u,
          "*** ROXL.L D3,D3: the count (2) is read from D3's own ORIGINAL value BEFORE D3 is overwritten with "
          "the rotation result (roxl(2, x=0, shift=2) = 8)");
}

static void test_roxl_l_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, roxl_l_r_opcode(1u, 3u));
    cpu.pc = 0x00000170u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = roxl(5, x=0, shift=1) = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged by the rotation");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_roxl_l_r_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, roxl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000180u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROXL's register-count form too");
}

static void test_roxl_l_r_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_roxl_l_r_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, roxl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000190u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_roxl_l_r_does_not_misdecode_quick_form_or_sibling_register_forms(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_l_r_does_not_misdecode_quick_form_or_sibling_register_forms\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000001A0u, roxl_l_opcode(1u, 0u));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 1u;
    cpu.d[1] = 63u; /* if this were misread as a register-count opcode, orig_shift would be 63, not 1 */
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 2u, "a quick-count-shaped opcode (i = 0) is decoded as a quick rotate by 1, not a "
          "register-count rotate reading D1's own value");

    am_memory_write16(&memory, 0x000001B0u, (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000001B0u;
    cpu.d[0] = 0x00000002u;
    cpu.d[1] = 1u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROXR register-count-shaped opcode (d = 0) decodes as ROXR's own real "
          "effect, not ROXL's own left-rotate-through-X handler");

    am_memory_write16(&memory, 0x000001C0u, (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_R_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000001C0u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 1u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROL register-count-shaped opcode (tt = 11) decodes as ROL's own real "
          "effect (plain rotate, X untouched), not ROXL's own rotate-through-X handler");
}

static void test_roxl_l_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_roxl_l_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001D0u, roxl_l_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x000001D0u, roxl_l_r_opcode(1u, 2u));
    cpu_a.pc = 0x000001D0u;
    cpu_b.pc = 0x000001D0u;
    cpu_a.d[1] = 5u;
    cpu_b.d[1] = 5u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;
    cpu_a.sr = AM_CPU_SR_X;
    cpu_b.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROXL.L Dx,Dy with identical starting state are byte-for-byte identical");
}

/* R0258: ROXL.B/.W #<data>,Dn (quick-count byte/word "second wave") */

static uint16_t roxl_b_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_MATCH | (field << 9) | dst);
}
static uint16_t roxl_w_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_MATCH | (field << 9) | dst);
}

static void test_roxl_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, roxl_b_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[0] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXL.B #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_roxl_b_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, roxl_b_opcode(1u, 0u));
    cpu.pc = 0x00000110u;
    cpu.d[0] = 0xDEADBE02u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE04u, "*** only the low byte rotates through X (2 roxl 1, x=0, = 4) - the upper "
          "24 bits of D0 are completely preserved");
}

static void test_roxl_b_old_x_rotates_into_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_old_x_rotates_into_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, roxl_b_opcode(1u, 0u));
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0x00000002u;
    cpu.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x05u, "*** the OLD X value (1) rotates into bit 0: 2 roxl 1 with x=1 gives "
          "0x05 (0x04 from the shift, plus the old X in bit 0) - not 0x04, which is what a plain ROL would "
          "give");
}

static void test_roxl_b_data_eight_is_not_a_value_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_data_eight_is_not_a_value_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0xFFFFFF83u; /* low byte 0x83 = 1000 0011 */
    cpu.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0xC1u, "*** GENUINE DIFFERENCE FROM ROL/ROR: ROXL's own period is width+1 (9 "
          "bits for a byte, the 8 data bits plus X), so data == 8 (the byte's own full width) is NOT a "
          "value no-op the way it is for ROL/ROR - 0x83 roxl 8 with x=1 gives 0xC1, not 0x83 unchanged");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 7 of the original value (1) was the last bit rotated "
          "out on this 8-step rotation");
}

static void test_roxl_b_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, roxl_b_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0x00000080u;
    cpu.sr = AM_CPU_SR_V; /* poison V set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROXL");
}

static void test_roxl_b_does_not_misdecode_roxl_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_does_not_misdecode_roxl_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, roxl_w_opcode(1u, 0u)); /* R0258's own real ROXL.W shape */
    cpu.pc = 0x00000150u;
    cpu.d[0] = 0x00008000u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "the ROXL.W-shaped opcode still decodes through its OWN handler (16-bit "
          "rotate through X), not ROXL.B's own 8-bit one");
}

static void test_roxl_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_roxl_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000160u, roxl_b_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x00000160u, roxl_b_opcode(2u, 1u));
    cpu_a.pc = 0x00000160u;
    cpu_b.pc = 0x00000160u;
    cpu_a.d[1] = 9u;
    cpu_b.d[1] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROXL.B #<data>,Dn with identical starting state are byte-for-byte "
          "identical");
}

static void test_roxl_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, roxl_w_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXL.W #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000172u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_roxl_w_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, roxl_w_opcode(1u, 0u));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 0xDEAD0002u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0004u, "*** only the low word rotates through X - the upper 16 bits of D0 are "
          "completely preserved");
}

static void test_roxl_w_old_x_rotates_into_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_old_x_rotates_into_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, roxl_w_opcode(1u, 0u));
    cpu.pc = 0x00000190u;
    cpu.d[0] = 0x00000002u;
    cpu.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0005u, "*** the OLD X value (1) rotates into bit 0");
}

static void test_roxl_w_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, roxl_w_opcode(1u, 0u));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 0x00008000u;
    cpu.sr = AM_CPU_SR_V; /* poison V set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROXL");
}

static void test_roxl_w_does_not_misdecode_roxl_l_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_does_not_misdecode_roxl_l_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, roxl_l_opcode(1u, 0u)); /* R0248's own real ROXL.L shape */
    cpu.pc = 0x000001B0u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "the ROXL.L-shaped opcode still decodes through its OWN handler (32-bit "
          "rotate through X), not ROXL.W's own 16-bit one");
}

static void test_roxl_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_roxl_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001C0u, roxl_w_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000001C0u, roxl_w_opcode(2u, 1u));
    cpu_a.pc = 0x000001C0u;
    cpu_b.pc = 0x000001C0u;
    cpu_a.d[1] = 9u;
    cpu_b.d[1] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROXL.W #<data>,Dn with identical starting state are byte-for-byte "
          "identical");
}

/* R0259: ROXL.B/.W Dx,Dy (register-count byte/word "second wave") */

static uint16_t roxl_b_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (count_reg << 9) | dst);
}
static uint16_t roxl_w_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_roxl_b_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, roxl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 1u;
    cpu.d[0] = 2u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXL.B D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - no extension word for the register-count form");
}

static void test_roxl_b_r_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_r_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, roxl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEADBE02u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE04u, "*** only the low byte rotates through X - the upper 24 bits of D0 are "
          "completely preserved");
}

static void test_roxl_b_r_shift_zero_reachable_at_multiple_nonzero_orig_shift_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_r_shift_zero_reachable_at_multiple_nonzero_orig_shift_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000220u, roxl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 9u; /* orig_shift = 9: 9 % 9 = 0, the width+1 period's own first nonzero multiple */
    cpu.d[0] = 0x00000055u;
    cpu.sr = AM_CPU_SR_X;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0x55u, "*** orig_shift == 9 (== width+1, the ROX period): a VALUE no-op, "
          "mirroring the .L form's own R0252 finding at its own period (33) - generalized here to width+1 (9)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "*** C simply MIRRORS X's own current value (SET) - NOT freshly "
          "recomputed from a rotated bit, UNLIKE ROL's own equivalent no-op case");

    am_memory_write16(&memory, 0x00000230u, roxl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 45u; /* orig_shift = 45: 45 % 9 = 0 too - a THIRD zero-equivalent value beyond 0 and 9 */
    cpu.d[0] = 0x000000AAu;
    cpu.sr = 0u; /* X starts CLEAR this time */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0xAAu, "*** orig_shift == 45 ALSO gives shift == 0 - the register-count form's "
          "own wide 0-63 range hits ROXL's own width+1 period at SEVERAL distinct orig_shift values (0, 9, "
          "18, 27, 36, 45, 54, 63 for a byte), unlike quick-count's own single-period reach");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C mirrors X's own current value (CLEAR) this time");
}

static void test_roxl_b_r_old_x_rotates_into_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_r_old_x_rotates_into_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, roxl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000002u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x05u, "*** the OLD X value (1) rotates into bit 0: 2 roxl 1 with x=1 gives "
          "0x05");
}

static void test_roxl_b_r_count_register_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_r_count_register_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, roxl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 0x00000043u; /* 67 & 0x3F = 3 */
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x08u, "*** D1 = 67 is masked to orig_shift = 3, then reduced to shift = "
          "3 % 9 = 3, giving 1 roxl 3 (x=0) = 8");
}

static void test_roxl_b_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, roxl_b_r_opcode(1u, 3u));
    cpu.pc = 0x00000260u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 10u, "D3 low byte = 5 roxl 1 (x=0) = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_roxl_b_r_does_not_misdecode_quick_form_or_roxl_w_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_b_r_does_not_misdecode_quick_form_or_roxl_w_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000270u, roxl_b_opcode(1u, 0u));
    cpu.pc = 0x00000270u;
    cpu.d[0] = 2u;
    cpu.d[1] = 63u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 4u, "a quick-count-shaped opcode still decodes as a quick rotate-through-X by 1");

    am_memory_write16(&memory, 0x00000280u, roxl_w_r_opcode(1u, 0u)); /* R0259's own real ROXL.W Dx,Dy shape */
    cpu.pc = 0x00000280u;
    cpu.d[0] = 0x00008000u;
    cpu.d[1] = 1u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000000u, "the ROXL.W Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(16-bit rotate through X), not ROXL.B's own 8-bit one");
}

static void test_roxl_b_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_roxl_b_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000290u, roxl_b_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000290u, roxl_b_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000290u;
    cpu_b.pc = 0x00000290u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 9u;
    cpu_b.d[2] = 9u;
    cpu_a.sr = 0u;
    cpu_b.sr = 0u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROXL.B Dx,Dy with identical starting state are byte-for-byte identical");
}

static void test_roxl_w_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, roxl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 2u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROXL.W D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000002A2u, "pc advances by exactly 2 - no extension word for the register-count form");
}

static void test_roxl_w_r_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_r_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, roxl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEAD0002u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0004u, "*** only the low word rotates through X - the upper 16 bits of D0 are "
          "completely preserved");
}

static void test_roxl_w_r_shift_zero_reachable_at_multiple_nonzero_orig_shift_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_r_shift_zero_reachable_at_multiple_nonzero_orig_shift_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000002C0u, roxl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 17u; /* orig_shift = 17: 17 % 17 = 0, the width+1 (16+1) period */
    cpu.d[0] = 0x00005555u;
    cpu.sr = AM_CPU_SR_X;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 0x5555u, "*** orig_shift == 17 (== width+1): a VALUE no-op");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C mirrors X's own current value (SET)");

    am_memory_write16(&memory, 0x000002D0u, roxl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 34u; /* orig_shift = 34: 34 % 17 = 0 too */
    cpu.d[0] = 0x0000AAAAu;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 0xAAAAu, "*** orig_shift == 34 ALSO gives shift == 0");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C mirrors X's own current value (CLEAR) this time");
}

static void test_roxl_w_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, roxl_w_r_opcode(1u, 3u));
    cpu.pc = 0x000002E0u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFFFu) == 10u, "D3 low word = 5 roxl 1 (x=0) = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_roxl_w_r_does_not_misdecode_quick_form_or_roxl_l_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_roxl_w_r_does_not_misdecode_quick_form_or_roxl_l_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000002F0u, roxl_w_opcode(1u, 0u));
    cpu.pc = 0x000002F0u;
    cpu.d[0] = 2u;
    cpu.d[1] = 63u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 4u, "a quick-count-shaped opcode still decodes as a quick rotate-through-X "
          "by 1");

    am_memory_write16(&memory, 0x00000300u, roxl_l_r_opcode(1u, 0u)); /* R0252's own real ROXL.L Dx,Dy shape */
    cpu.pc = 0x00000300u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 1u;
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000000u, "the ROXL.L Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(32-bit rotate through X), not ROXL.W's own 16-bit one");
}

static void test_roxl_w_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_roxl_w_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000310u, roxl_w_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000310u, roxl_w_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000310u;
    cpu_b.pc = 0x00000310u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 9u;
    cpu_b.d[2] = 9u;
    cpu_a.sr = 0u;
    cpu_b.sr = 0u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROXL.W Dx,Dy with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0248: ROXL.L #<data>,Dn quick-count; R0252: ROXL.L Dx,Dy register-count; "
           "R0258: ROXL.B/.W #<data>,Dn quick-count; R0259: ROXL.B/.W Dx,Dy register-count) ===\n\n");

    test_roxl_l_returns_ok_and_advances_pc();
    test_roxl_l_old_x_rotates_into_the_vacated_bit();
    test_roxl_l_same_operand_with_x_clear_does_not_set_the_vacated_bit();
    test_roxl_l_sets_c_and_x_together_when_bit31_was_one();
    test_roxl_l_clears_c_and_x_together_when_bit31_was_zero();
    test_roxl_l_data_field_zero_means_eight();
    test_roxl_l_v_is_always_clear();
    test_roxl_l_targets_correct_register_only();
    test_roxl_l_leaves_system_byte_unaffected();
    test_roxl_l_does_not_misdecode_rol_ror_or_roxr_shaped_opcode();
    test_roxl_l_is_deterministic_across_instances();

    test_roxl_l_r_returns_ok_and_advances_pc();
    test_roxl_l_r_effective_shift_zero_equivalence_for_orig_shift_0_and_33();
    test_roxl_l_r_effective_shift_32_boundary();
    test_roxl_l_r_old_x_rotates_into_a_general_position_not_just_bit_zero();
    test_roxl_l_r_count_register_masked_and_reduced_modulo_33();
    test_roxl_l_r_same_register_for_count_and_destination();
    test_roxl_l_r_targets_correct_registers_only();
    test_roxl_l_r_v_is_always_clear();
    test_roxl_l_r_leaves_system_byte_unaffected();
    test_roxl_l_r_does_not_misdecode_quick_form_or_sibling_register_forms();
    test_roxl_l_r_is_deterministic_across_instances();

    test_roxl_b_returns_ok_and_advances_pc();
    test_roxl_b_preserves_upper_24_bits_of_destination();
    test_roxl_b_old_x_rotates_into_bit_zero();
    test_roxl_b_data_eight_is_not_a_value_no_op();
    test_roxl_b_v_is_always_clear();
    test_roxl_b_does_not_misdecode_roxl_w_shaped_opcode();
    test_roxl_b_is_deterministic_across_instances();

    test_roxl_w_returns_ok_and_advances_pc();
    test_roxl_w_preserves_upper_16_bits_of_destination();
    test_roxl_w_old_x_rotates_into_bit_zero();
    test_roxl_w_v_is_always_clear();
    test_roxl_w_does_not_misdecode_roxl_l_shaped_opcode();
    test_roxl_w_is_deterministic_across_instances();

    test_roxl_b_r_returns_ok_and_advances_pc();
    test_roxl_b_r_preserves_upper_24_bits_of_destination();
    test_roxl_b_r_shift_zero_reachable_at_multiple_nonzero_orig_shift_values();
    test_roxl_b_r_old_x_rotates_into_bit_zero();
    test_roxl_b_r_count_register_masked_to_six_bits();
    test_roxl_b_r_targets_correct_registers_only();
    test_roxl_b_r_does_not_misdecode_quick_form_or_roxl_w_r_shaped_opcode();
    test_roxl_b_r_is_deterministic_across_instances();

    test_roxl_w_r_returns_ok_and_advances_pc();
    test_roxl_w_r_preserves_upper_16_bits_of_destination();
    test_roxl_w_r_shift_zero_reachable_at_multiple_nonzero_orig_shift_values();
    test_roxl_w_r_targets_correct_registers_only();
    test_roxl_w_r_does_not_misdecode_quick_form_or_roxl_l_r_shaped_opcode();
    test_roxl_w_r_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
