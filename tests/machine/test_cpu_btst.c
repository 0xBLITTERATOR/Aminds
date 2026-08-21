/*
 * test_cpu_btst.c
 *
 * Host-Side Automated Validation for the BTST mnemonic: R0243 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * BTST Dn,Dn tests a single bit (bit number = source Dn % 32) in the
 * destination Dn, setting Z from the tested bit's own PRE-
 * modification value ("Z: Set if the bit tested is zero. Cleared
 * otherwise. N, V, C: Not affected.") - the first mnemonic family in
 * this project's own history where Z is NOT "the result equals zero".
 * BTST modifies nothing in the destination.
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

static uint16_t btst_opcode(unsigned bitnum_reg, unsigned dst_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_DN_DN_MATCH | (bitnum_reg << 9) | dst_reg);
}

static void test_btst_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, btst_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the register bit-number form");
}

static void test_btst_sets_z_when_tested_bit_is_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_sets_z_when_tested_bit_is_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, btst_opcode(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 3u; /* test bit 3 */
    cpu.d[0] = 0x00000000u; /* bit 3 is 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: bit 3 of D0 (0) is zero");
}

static void test_btst_clears_z_when_tested_bit_is_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_clears_z_when_tested_bit_is_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, btst_opcode(1u, 0u));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 3u; /* test bit 3 */
    cpu.d[0] = 0x00000008u; /* bit 3 is 1 */
    cpu.sr = AM_CPU_SR_Z; /* poison Z set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared: bit 3 of D0 (1) is not zero");
}

static void test_btst_bit_number_taken_modulo_32(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_bit_number_taken_modulo_32\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, btst_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 33u; /* 33 % 32 = 1 */
    cpu.d[0] = 0x00000002u; /* bit 1 is 1 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "*** MODULO 32: bit-number 33 wraps to bit 1, which IS set in D0 - Z correctly cleared");
}

static void test_btst_does_not_affect_n_v_c_or_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t nvc_before;

    printf("test_btst_does_not_affect_n_v_c_or_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, btst_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0x12345678u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C); /* poison N/V/C */
    nvc_before = (uint16_t)(cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C));

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)) == nvc_before,
          "N, V, and C are all completely unaffected - only Z changes");
    CHECK(cpu.d[0] == 0x12345678u, "the destination D0 is never modified by BTST");
}

static void test_btst_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, btst_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u, "D1 (the bit-number source) is completely unchanged");
}

static void test_btst_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, btst_opcode(2u, 3u));
    cpu.pc = 0x00000070u;
    poison_registers(&cpu);
    cpu.d[2] = 0u;
    cpu.d[3] = 1u; /* bit 0 is set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z correctly reflects D3's own bit 0 (set)");
    CHECK(cpu.d[3] == 1u, "D3 (destination) is unmodified by BTST");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_btst_same_register_source_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_same_register_source_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, btst_opcode(0u, 0u)); /* BTST D0,D0 */
    cpu.pc = 0x00000080u;
    cpu.d[0] = 5u; /* bit number = 5 % 32 = 5; bit 5 of 5 (0b101) is 0 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** BTST D0,D0: D0's own value (5) supplies both roles - bit 5 of 5 is 0");
    CHECK(cpu.d[0] == 5u, "D0 itself is unchanged");
}

static void test_btst_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_btst_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000090u, btst_opcode(1u, 0u));
    am_memory_write16(&memory_b, 0x00000090u, btst_opcode(1u, 0u));
    cpu_a.pc = 0x00000090u;
    cpu_b.pc = 0x00000090u;
    cpu_a.d[1] = 2u;
    cpu_b.d[1] = 2u;
    cpu_a.d[0] = 4u;
    cpu_b.d[0] = 4u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BTST Dn,Dn with identical starting state are byte-for-byte identical");
}

/* ===================== BTST #<data>,Dn (immediate bit-number form) (R0244) ===================== */

static uint16_t btst_imm_opcode(unsigned dst_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_IMM_DN_MATCH | dst_reg);
}

static void test_btst_imm_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, btst_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000A2u, 0x0003u); /* bit number = 3 */
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #3,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000000A4u,
          "pc advances by exactly 4 - a NEW value for this family, opcode word plus extension word");
}

static void test_btst_imm_sets_z_when_tested_bit_is_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_sets_z_when_tested_bit_is_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, btst_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000B2u, 0x0003u);
    cpu.pc = 0x000000B0u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: bit 3 of D0 (0) is zero");
}

static void test_btst_imm_clears_z_when_tested_bit_is_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_clears_z_when_tested_bit_is_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, btst_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000C2u, 0x0003u);
    cpu.pc = 0x000000C0u;
    cpu.d[0] = 0x00000008u;
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared: bit 3 of D0 (1) is not zero");
}

static void test_btst_imm_bit_number_taken_modulo_32(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_bit_number_taken_modulo_32\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, btst_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000D2u, 0x0021u); /* 33 % 32 = 1 */
    cpu.pc = 0x000000D0u;
    cpu.d[0] = 0x00000002u; /* bit 1 is set */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "*** MODULO 32: bit-number 33 wraps to bit 1, which IS set in D0 - Z correctly cleared");
}

static void test_btst_imm_does_not_affect_n_v_c_or_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t nvc_before;

    printf("test_btst_imm_does_not_affect_n_v_c_or_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, btst_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000E2u, 0x0003u);
    cpu.pc = 0x000000E0u;
    cpu.d[0] = 0x12345678u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C);
    nvc_before = (uint16_t)(cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C));

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)) == nvc_before,
          "N, V, and C are all completely unaffected - only Z changes");
    CHECK(cpu.d[0] == 0x12345678u, "the destination D0 is never modified by BTST");
}

static void test_btst_imm_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.d[0] = 0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the extension-word READ can fail - a genuinely new failure mode for this family, "
          "R0243's own register form never reads Memory at all");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_btst_imm_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, btst_imm_opcode(3u));
    am_memory_write16(&memory, 0x000000F2u, 0x0000u);
    cpu.pc = 0x000000F0u;
    poison_registers(&cpu);
    cpu.d[3] = 1u; /* bit 0 is set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z correctly reflects D3's own bit 0 (set)");
    CHECK(cpu.d[3] == 1u, "D3 (destination) is unmodified by BTST");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_btst_imm_does_not_misdecode_register_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_does_not_misdecode_register_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, btst_opcode(1u, 0u)); /* R0243's own real register-form shape */
    cpu.pc = 0x00000100u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000102u,
          "the register-bit-number-shaped opcode still decodes through its OWN handler, not the immediate "
          "form's - pc only advances by 2, no extension word consumed");
}

static void test_btst_imm_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_btst_imm_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000110u, btst_imm_opcode(0u));
    am_memory_write16(&memory_a, 0x00000112u, 0x0002u);
    am_memory_write16(&memory_b, 0x00000110u, btst_imm_opcode(0u));
    am_memory_write16(&memory_b, 0x00000112u, 0x0002u);
    cpu_a.pc = 0x00000110u;
    cpu_b.pc = 0x00000110u;
    cpu_a.d[0] = 4u;
    cpu_b.d[0] = 4u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BTST #<data>,Dn with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Bit Manipulation verification "
           "(R0243: BTST Dn,Dn - register bit-number form, "
           "R0244: BTST #<data>,Dn - immediate bit-number form) ===\n\n");

    test_btst_returns_ok_and_advances_pc();
    test_btst_sets_z_when_tested_bit_is_zero();
    test_btst_clears_z_when_tested_bit_is_one();
    test_btst_bit_number_taken_modulo_32();
    test_btst_does_not_affect_n_v_c_or_destination();
    test_btst_leaves_source_register_unchanged();
    test_btst_targets_correct_registers_only();
    test_btst_same_register_source_and_destination();
    test_btst_is_deterministic_across_instances();

    test_btst_imm_returns_ok_and_advances_pc_by_four();
    test_btst_imm_sets_z_when_tested_bit_is_zero();
    test_btst_imm_clears_z_when_tested_bit_is_one();
    test_btst_imm_bit_number_taken_modulo_32();
    test_btst_imm_does_not_affect_n_v_c_or_destination();
    test_btst_imm_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_targets_correct_registers_only();
    test_btst_imm_does_not_misdecode_register_form_shape();
    test_btst_imm_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
