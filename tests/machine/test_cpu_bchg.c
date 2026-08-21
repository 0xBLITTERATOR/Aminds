/*
 * test_cpu_bchg.c
 *
 * Host-Side Automated Validation for the BCHG mnemonic: R0243 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * BCHG Dn,Dn complements a single bit (bit number = source Dn % 32)
 * in the destination Dn, setting Z from the tested bit's own PRE-
 * modification value, mirroring BTST's own R0243 Z-flag shape exactly
 * (see test_cpu_btst.c). Unlike BTST, BCHG modifies the destination.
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

static uint16_t bchg_opcode(unsigned bitnum_reg, unsigned dst_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BCHG_DN_DN_MATCH | (bitnum_reg << 9) | dst_reg);
}

static void test_bchg_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, bchg_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BCHG D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the register bit-number form");
}

static void test_bchg_complements_zero_bit_to_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_complements_zero_bit_to_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, bchg_opcode(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 3u; /* bit 3 */
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000008u, "bit 3 (was 0) is complemented to 1");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: the tested bit's own PRE-modification value (0) was zero");
}

static void test_bchg_complements_one_bit_to_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_complements_one_bit_to_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, bchg_opcode(1u, 0u));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0x0000000Fu; /* bits 0-3 all set */
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000007u, "bit 3 (was 1) is complemented to 0, other bits untouched");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared: the tested bit's own PRE-modification value (1) was not zero");
}

static void test_bchg_bit_number_taken_modulo_32(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_bit_number_taken_modulo_32\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, bchg_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 33u; /* 33 % 32 = 1 */
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000002u, "*** MODULO 32: bit-number 33 wraps to bit 1, which is correctly complemented");
}

static void test_bchg_does_not_affect_n_v_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t nvc_before;

    printf("test_bchg_does_not_affect_n_v_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, bchg_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0x12345678u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C);
    nvc_before = (uint16_t)(cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C));

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)) == nvc_before,
          "N, V, and C are all completely unaffected - only Z changes");
}

static void test_bchg_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, bchg_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u, "D1 (the bit-number source) is completely unchanged");
}

static void test_bchg_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, bchg_opcode(2u, 3u));
    cpu.pc = 0x00000070u;
    poison_registers(&cpu);
    cpu.d[2] = 0u;
    cpu.d[3] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 1u, "D3's own bit 0 is complemented from 0 to 1");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_bchg_same_register_source_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_same_register_source_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, bchg_opcode(0u, 0u)); /* BCHG D0,D0 */
    cpu.pc = 0x00000080u;
    cpu.d[0] = 5u; /* bit number = 5; bit 5 of 5 (0b101) is 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000025u, "*** BCHG D0,D0: bit 5 of D0's own value (5) is complemented, giving 0x25 (37)");
}

static void test_bchg_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_bchg_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000090u, bchg_opcode(1u, 0u));
    am_memory_write16(&memory_b, 0x00000090u, bchg_opcode(1u, 0u));
    cpu_a.pc = 0x00000090u;
    cpu_b.pc = 0x00000090u;
    cpu_a.d[1] = 2u;
    cpu_b.d[1] = 2u;
    cpu_a.d[0] = 4u;
    cpu_b.d[0] = 4u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BCHG Dn,Dn with identical starting state are byte-for-byte identical");
}

/* ===================== BCHG #<data>,Dn (immediate bit-number form) (R0244) ===================== */

static uint16_t bchg_imm_opcode(unsigned dst_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_DN_MATCH | dst_reg);
}

static void test_bchg_imm_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_imm_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, bchg_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000A2u, 0x0003u);
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BCHG #3,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000000A4u,
          "pc advances by exactly 4 - a NEW value for this family, opcode word plus extension word");
}

static void test_bchg_imm_complements_zero_bit_to_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_imm_complements_zero_bit_to_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, bchg_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000B2u, 0x0003u);
    cpu.pc = 0x000000B0u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000008u, "bit 3 (was 0) is complemented to 1");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: the tested bit's own PRE-modification value (0) was zero");
}

static void test_bchg_imm_complements_one_bit_to_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_imm_complements_one_bit_to_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, bchg_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000C2u, 0x0003u);
    cpu.pc = 0x000000C0u;
    cpu.d[0] = 0x0000000Fu;
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000007u, "bit 3 (was 1) is complemented to 0, other bits untouched");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared: the tested bit's own PRE-modification value (1) was not zero");
}

static void test_bchg_imm_bit_number_taken_modulo_32(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_imm_bit_number_taken_modulo_32\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, bchg_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000D2u, 0x0021u); /* 33 % 32 = 1 */
    cpu.pc = 0x000000D0u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000002u, "*** MODULO 32: bit-number 33 wraps to bit 1, which is correctly complemented");
}

static void test_bchg_imm_does_not_affect_n_v_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t nvc_before;

    printf("test_bchg_imm_does_not_affect_n_v_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, bchg_imm_opcode(0u));
    am_memory_write16(&memory, 0x000000E2u, 0x0003u);
    cpu.pc = 0x000000E0u;
    cpu.d[0] = 0x12345678u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C);
    nvc_before = (uint16_t)(cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C));

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)) == nvc_before,
          "N, V, and C are all completely unaffected - only Z changes");
}

static void test_bchg_imm_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_bchg_imm_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, bchg_imm_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.d[0] = 0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the extension-word READ can fail - a genuinely new failure mode for this family, "
          "R0243's own register form never reads Memory at all");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_bchg_imm_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_imm_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, bchg_imm_opcode(3u));
    am_memory_write16(&memory, 0x000000F2u, 0x0000u);
    cpu.pc = 0x000000F0u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 1u, "D3's own bit 0 is complemented from 0 to 1");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_bchg_imm_does_not_misdecode_register_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_imm_does_not_misdecode_register_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, bchg_opcode(1u, 0u)); /* R0243's own real register-form shape */
    cpu.pc = 0x00000100u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.pc == 0x00000102u,
          "the register-bit-number-shaped opcode still decodes through its OWN handler, not the immediate "
          "form's - pc only advances by 2, no extension word consumed");
}

static void test_bchg_imm_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_bchg_imm_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000110u, bchg_imm_opcode(0u));
    am_memory_write16(&memory_a, 0x00000112u, 0x0002u);
    am_memory_write16(&memory_b, 0x00000110u, bchg_imm_opcode(0u));
    am_memory_write16(&memory_b, 0x00000112u, 0x0002u);
    cpu_a.pc = 0x00000110u;
    cpu_b.pc = 0x00000110u;
    cpu_a.d[0] = 4u;
    cpu_b.d[0] = 4u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BCHG #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* ===================== BCHG Dn,(An) (Memory <ea> destination form) (R0253) ===================== */

static uint16_t bchg_ai_opcode(unsigned bitnum_reg, unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BCHG_AI_MATCH | (bitnum_reg << 9) | an_reg);
}

static void test_bchg_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x00u);
    cpu.pc = 0x00000120u;
    cpu.d[1] = 1u;
    cpu.a[0] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BCHG D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000122u, "pc advances by exactly 2 - Address Register Indirect has no extension words");
}

static void test_bchg_ai_complements_zero_bit_to_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte_after;

    printf("test_bchg_ai_complements_zero_bit_to_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x00u);
    cpu.pc = 0x00000130u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &byte_after);
    CHECK(byte_after == 0x08u, "bit 3 of the memory byte (was 0) is complemented to 1");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: the tested bit's own PRE-modification value (0) was zero");
}

static void test_bchg_ai_complements_one_bit_to_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte_after;

    printf("test_bchg_ai_complements_one_bit_to_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x0Fu); /* bits 0-3 all set */
    cpu.pc = 0x00000140u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000200u;
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &byte_after);
    CHECK(byte_after == 0x07u, "bit 3 (was 1) is complemented to 0, other bits untouched");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared: the tested bit's own PRE-modification value (1) was not zero");
}

static void test_bchg_ai_bit_number_taken_modulo_8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t byte_after;

    printf("test_bchg_ai_bit_number_taken_modulo_8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x00u);
    cpu.pc = 0x00000150u;
    cpu.d[1] = 9u; /* 9 % 8 = 1 */
    cpu.a[0] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &byte_after);
    CHECK(byte_after == 0x02u,
          "*** MODULO 8 (not 32, unlike the Dn destination forms): bit-number 9 wraps to bit 1, which is "
          "correctly complemented");
}

static void test_bchg_ai_does_not_affect_n_v_c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t nvc_before;

    printf("test_bchg_ai_does_not_affect_n_v_c\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x00u);
    cpu.pc = 0x00000160u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C);
    nvc_before = (uint16_t)(cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C));

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)) == nvc_before,
          "N, V, and C are all completely unaffected - only Z changes");
}

static void test_bchg_ai_destination_operation_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_bchg_ai_destination_operation_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, bchg_ai_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.d[1] = 1u;
    cpu.a[0] = 0x00000400u; /* one byte past AM_MEMORY_INTERIM_SIZE (1024) - out of bounds */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the destination BYTE READ can fail before any write is attempted - a genuinely new failure "
          "mode for this family, R0243's own register form never touches Memory at all");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_bchg_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, bchg_ai_opcode(2u, 3u));
    am_memory_write8(&memory, 0x00000200u, 0x00u);
    cpu.pc = 0x00000180u;
    poison_registers(&cpu);
    cpu.d[2] = 1u;
    cpu.a[3] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 1u, "D2 (the bit-number source) is completely unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u
              && cpu.a[2] == 0xBEEF0002u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_bchg_ai_does_not_misdecode_dn_form_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bchg_ai_does_not_misdecode_dn_form_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000190u, bchg_opcode(1u, 0u));
    cpu.pc = 0x00000190u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0x00000000u;
    cpu.a[0] = 0x00000400u; /* deliberately invalid - would fail if wrongly dispatched to the AI handler */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a Dn-form-shaped opcode (mode = 000) is decoded as BCHG Dn,Dn, never touching Memory at A0's own "
          "(invalid) address");
    CHECK(cpu.d[0] == 0x00000008u, "D0's own bit 3 is complemented, not any memory byte");

    am_memory_write16(&memory, 0x000001A0u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x00u);
    cpu.pc = 0x000001A0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0x00000000u; /* if wrongly dispatched to the Dn handler, D0 would change instead of memory */
    cpu.a[0] = 0x00000200u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000000u,
          "an AI-form-shaped opcode (mode = 010) leaves D0 completely untouched, confirming the Dn handler "
          "was not the one invoked");
}

static void test_bchg_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_bchg_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001B0u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory_a, 0x00000200u, 0x04u);
    am_memory_write16(&memory_b, 0x000001B0u, bchg_ai_opcode(1u, 0u));
    am_memory_write8(&memory_b, 0x00000200u, 0x04u);
    cpu_a.pc = 0x000001B0u;
    cpu_b.pc = 0x000001B0u;
    cpu_a.d[1] = 2u;
    cpu_b.d[1] = 2u;
    cpu_a.a[0] = 0x00000200u;
    cpu_b.a[0] = 0x00000200u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BCHG Dn,(An) with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Bit Manipulation verification "
           "(R0243: BCHG Dn,Dn - register bit-number form, "
           "R0244: BCHG #<data>,Dn - immediate bit-number form, "
           "R0253: BCHG Dn,(An) - Memory <ea> destination form) ===\n\n");

    test_bchg_returns_ok_and_advances_pc();
    test_bchg_complements_zero_bit_to_one();
    test_bchg_complements_one_bit_to_zero();
    test_bchg_bit_number_taken_modulo_32();
    test_bchg_does_not_affect_n_v_c();
    test_bchg_leaves_source_register_unchanged();
    test_bchg_targets_correct_registers_only();
    test_bchg_same_register_source_and_destination();
    test_bchg_is_deterministic_across_instances();

    test_bchg_imm_returns_ok_and_advances_pc_by_four();
    test_bchg_imm_complements_zero_bit_to_one();
    test_bchg_imm_complements_one_bit_to_zero();
    test_bchg_imm_bit_number_taken_modulo_32();
    test_bchg_imm_does_not_affect_n_v_c();
    test_bchg_imm_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_bchg_imm_targets_correct_registers_only();
    test_bchg_imm_does_not_misdecode_register_form_shape();
    test_bchg_imm_is_deterministic_across_instances();

    test_bchg_ai_returns_ok_and_advances_pc();
    test_bchg_ai_complements_zero_bit_to_one();
    test_bchg_ai_complements_one_bit_to_zero();
    test_bchg_ai_bit_number_taken_modulo_8();
    test_bchg_ai_does_not_affect_n_v_c();
    test_bchg_ai_destination_operation_failure_leaves_cpu_completely_unchanged();
    test_bchg_ai_targets_correct_registers_only();
    test_bchg_ai_does_not_misdecode_dn_form_shaped_opcode();
    test_bchg_ai_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
