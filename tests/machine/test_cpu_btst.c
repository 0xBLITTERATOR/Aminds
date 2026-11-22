/*
 * test_cpu_btst.c
 *
 * Host-Side Automated Validation for the BTST mnemonic: R0243 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file. R0257 extends
 * this file with BTST's own PC-relative control addressing
 * ((d16,PC)/(d8,PC,Xn), both bit-number sources) - the mnemonic's own
 * final gap, since BCHG/BCLR/BSET can never legally target a
 * read-only PC-relative address.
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
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the extension-word READ can fail - a genuinely new failure mode for this family, "
          "R0243's own register form never reads Memory at all");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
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

/* ===================== BTST Dn,(An) (Memory <ea> destination form) (R0253) ===================== */

static uint16_t btst_ai_opcode(unsigned bitnum_reg, unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_AI_MATCH | (bitnum_reg << 9) | an_reg);
}

static void test_btst_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, btst_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x00u);
    cpu.pc = 0x00000120u;
    cpu.d[1] = 1u;
    cpu.a[0] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000122u, "pc advances by exactly 2 - Address Register Indirect has no extension words");
}

static void test_btst_ai_sets_z_from_the_memory_byte_own_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_ai_sets_z_from_the_memory_byte_own_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, btst_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x00u); /* bit 3 is 0 */
    cpu.pc = 0x00000130u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: bit 3 of the memory byte (0x00) is zero");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, btst_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x08u); /* bit 3 is 1 */
    cpu.pc = 0x00000140u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000200u;
    cpu.sr = AM_CPU_SR_Z; /* poison Z set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared: bit 3 of the memory byte (0x08) is not zero");
}

static void test_btst_ai_bit_number_taken_modulo_8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_ai_bit_number_taken_modulo_8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, btst_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x02u); /* bit 1 is 1 */
    cpu.pc = 0x00000150u;
    cpu.d[1] = 9u; /* 9 % 8 = 1 */
    cpu.a[0] = 0x00000200u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "*** MODULO 8 (not 32, unlike the Dn destination forms): bit-number 9 wraps to bit 1, which IS set "
          "in the memory byte - Z correctly cleared");
}

static void test_btst_ai_does_not_affect_n_v_c_or_the_memory_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t nvc_before;
    uint8_t byte_after;

    printf("test_btst_ai_does_not_affect_n_v_c_or_the_memory_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, btst_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0xFFu);
    cpu.pc = 0x00000160u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C);
    nvc_before = (uint16_t)(cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C));

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)) == nvc_before,
          "N, V, and C are all completely unaffected - only Z changes");
    am_memory_read8(&memory, 0x00000200u, &byte_after);
    CHECK(byte_after == 0xFFu, "the memory byte is never modified by BTST");
}

static void test_btst_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, btst_ai_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.d[1] = 1u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the destination BYTE READ can fail - the first fallible operation in BTST's own history "
          "(its Dn form, R0243, never touches Memory at all)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, btst_ai_opcode(2u, 3u));
    am_memory_write8(&memory, 0x00000200u, 0x02u); /* bit 1 is set */
    cpu.pc = 0x00000180u;
    poison_registers(&cpu);
    cpu.d[2] = 1u; /* bit number source: overridden to a valid small value */
    cpu.a[3] = 0x00000200u; /* address source: overridden to a valid address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z correctly reflects the memory byte's own bit 1 (set)");
    CHECK(cpu.d[2] == 1u, "D2 (the bit-number source) is completely unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u
              && cpu.a[2] == 0xBEEF0002u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_btst_ai_does_not_misdecode_dn_form_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_ai_does_not_misdecode_dn_form_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* the Dn-form's own real opcode (mode = 000) must still test D0's own bit, not read Memory at A0 */
    am_memory_write16(&memory, 0x00000190u, btst_opcode(1u, 0u));
    cpu.pc = 0x00000190u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0x00000000u; /* bit 3 of D0 is 0 */
    cpu.a[0] = 0x00000400u; /* deliberately an INVALID address - if wrongly dispatched to the AI handler, this would fail */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a Dn-form-shaped opcode (mode = 000) is decoded as BTST Dn,Dn, never touching Memory at A0's own "
          "(invalid) address - confirms the AI handler was not the one invoked");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z reflects D0's own bit 3 (0), not any memory byte");

    /* the AI-form's own real opcode (mode = 010) must read Memory at A0, not test D0's own bit */
    am_memory_write16(&memory, 0x000001A0u, btst_ai_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000200u, 0x08u); /* bit 3 is 1 */
    cpu.pc = 0x000001A0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 0x00000000u; /* D0's own bit 3 is 0 - if wrongly dispatched to the Dn handler, Z would be SET */
    cpu.a[0] = 0x00000200u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "an AI-form-shaped opcode (mode = 010) correctly reads the MEMORY byte's own bit 3 (1), not D0's "
          "own bit 3 (0) - confirms the Dn handler was not the one invoked");
}

static void test_btst_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_btst_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001B0u, btst_ai_opcode(1u, 0u));
    am_memory_write8(&memory_a, 0x00000200u, 0x04u);
    am_memory_write16(&memory_b, 0x000001B0u, btst_ai_opcode(1u, 0u));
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
          "two independently executed BTST Dn,(An) with identical starting state are byte-for-byte identical");
}

/* ===================== BTST Dn,<ea> - remaining Memory submodes (R0254) ===================== */

static uint16_t btst_pi_opcode(unsigned bitnum_reg, unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_PI_MATCH | (bitnum_reg << 9) | an_reg);
}
static uint16_t btst_pd_opcode(unsigned bitnum_reg, unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_PD_MATCH | (bitnum_reg << 9) | an_reg);
}
static uint16_t btst_di_opcode(unsigned bitnum_reg, unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_DI_MATCH | (bitnum_reg << 9) | an_reg);
}
static uint16_t btst_ix_opcode(unsigned bitnum_reg, unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_IX_MATCH | (bitnum_reg << 9) | an_reg);
}
static uint16_t btst_aw_opcode(unsigned bitnum_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_AW_MATCH | (bitnum_reg << 9));
}
static uint16_t btst_al_opcode(unsigned bitnum_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_AL_MATCH | (bitnum_reg << 9));
}

static void test_btst_pi_reads_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_pi_reads_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, btst_pi_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000300u, 0x08u); /* bit 3 is 1 */
    cpu.pc = 0x000001C0u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D1,(A0)+ returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z reflects the memory byte's own bit 3 (1)");
    CHECK(cpu.a[0] == 0x00000301u, "*** A0 is postincremented by 1 (byte size) after a successful read");
}

static void test_btst_pi_read_failure_does_not_increment_a0(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_pi_read_failure_does_not_increment_a0\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, btst_pi_opcode(1u, 0u));
    cpu.pc = 0x000001D0u;
    cpu.d[1] = 1u;
    cpu.a[0] = 0xFFFFFFFFu; /* invalid address */
    memfault_fail_address(0xFFFFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination byte read fails for an invalid address");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "*** cpu state, including A0, is completely unchanged - "
          "A0 is NOT incremented when the read fails");
    memfault_reset();
}

static void test_btst_pd_predecrements_and_reads(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_pd_predecrements_and_reads\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, btst_pd_opcode(1u, 0u));
    am_memory_write8(&memory, 0x00000300u, 0x00u); /* bit 3 is 0 */
    cpu.pc = 0x000001E0u;
    cpu.d[1] = 3u;
    cpu.a[0] = 0x00000301u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "*** the address is DECREMENTED before the read: A0 - 1 = 0x300, "
          "whose own bit 3 is 0");
    CHECK(cpu.a[0] == 0x00000300u, "A0 is predecremented by 1 (byte size)");
}

static void test_btst_pd_read_failure_does_not_decrement_a0(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_pd_read_failure_does_not_decrement_a0\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, btst_pd_opcode(1u, 0u));
    cpu.pc = 0x000001F0u;
    cpu.d[1] = 1u;
    cpu.a[0] = 0x00000000u; /* predecrementing by 1 wraps to an invalid address */
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination byte read fails after wraparound");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "*** cpu state, including A0, is completely unchanged - "
          "A0 is NOT decremented when the read fails");
    memfault_reset();
}

static void test_btst_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, btst_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000212u, 0x0010u); /* displacement = 16 */
    am_memory_write8(&memory, 0x00000310u, 0x04u); /* bit 2 is 1 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 2u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D1,(16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000214u, "pc advances by exactly 4 - opcode word plus displacement extension word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** address = A0(0x300) + displacement(16) = 0x310, whose own bit 2 "
          "is 1");
}

static void test_btst_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_di_opcode(1u, 0u));
    cpu.pc = 0x000003FEu;
    cpu.d[1] = 1u;
    cpu.a[0] = 0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the displacement extension-word read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, btst_ix_opcode(0u, 0u));
    am_memory_write16(&memory, 0x00000222u, 0x2804u); /* index = D2, long, disp8 = 4 */
    am_memory_write8(&memory, 0x00000314u, 0x01u); /* bit 0 is 1 */
    cpu.pc = 0x00000220u;
    cpu.d[0] = 0u; /* bit number */
    cpu.d[2] = 0x00000010u; /* index register value: 16 */
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D0,(4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000224u, "pc advances by exactly 4 - opcode word plus brief extension word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** address = A0(0x300) + D2(16) + disp8(4) = 0x314, whose own bit 0 "
          "is 1");
}

static void test_btst_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_ix_opcode(0u, 0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the brief extension-word read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, btst_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000232u, 0x0300u); /* absolute address 0x300 */
    am_memory_write8(&memory, 0x00000300u, 0x00u); /* bit 3 is 0 */
    cpu.pc = 0x00000230u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D1,($300).W returns AM_OK");
    CHECK(cpu.pc == 0x00000234u, "pc advances by exactly 4 - opcode word plus the 16-bit absolute address");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z reflects the memory byte at the absolute address's own bit 3 (0)");
}

static void test_btst_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_aw_opcode(1u));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the absolute-address extension-word read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, btst_al_opcode(0u));
    am_memory_write32(&memory, 0x00000242u, 0x00000300u);
    am_memory_write8(&memory, 0x00000300u, 0xFFu); /* bit 0 is 1 */
    cpu.pc = 0x00000240u;
    cpu.d[0] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D0,($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x00000246u, "pc advances by exactly 6 - opcode word plus the 32-bit absolute address");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z reflects the memory byte at the absolute address's own bit 0 (1)");
}

static void test_btst_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_al_opcode(0u));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the 32-bit absolute-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

/* ===================== BTST #<data>,(An) (immediate bit-number, Memory AI destination) (R0255) ===================== */

static uint16_t btst_imm_ai_opcode(unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_IMM_AI_MATCH | an_reg);
}

static void test_btst_imm_ai_returns_ok_and_advances_pc_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_ai_returns_ok_and_advances_pc_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, btst_imm_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000252u, 0x0003u); /* bit number = 3 */
    am_memory_write8(&memory, 0x00000300u, 0x00u);
    cpu.pc = 0x00000250u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #3,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000254u, "pc advances by exactly 4 - opcode word plus the bit-number extension word "
          "(AI itself has no extension word of its own)");
}

static void test_btst_imm_ai_sets_z_from_the_memory_byte_own_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_ai_sets_z_from_the_memory_byte_own_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, btst_imm_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000262u, 0x0003u);
    am_memory_write8(&memory, 0x00000300u, 0x08u); /* bit 3 is 1 */
    cpu.pc = 0x00000260u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_Z; /* poison Z set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared: bit 3 of the memory byte (0x08) is not zero");
}

static void test_btst_imm_ai_bit_number_taken_modulo_8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_ai_bit_number_taken_modulo_8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, btst_imm_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000272u, 0x0009u); /* 9 % 8 = 1 */
    am_memory_write8(&memory, 0x00000300u, 0x02u); /* bit 1 is 1 */
    cpu.pc = 0x00000270u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "*** MODULO 8 (not 32, unlike the Dn destination form): bit-number 9 wraps to bit 1, which IS set");
}

static void test_btst_imm_ai_does_not_affect_n_v_c_or_the_memory_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t nvc_before;
    uint8_t byte_after;

    printf("test_btst_imm_ai_does_not_affect_n_v_c_or_the_memory_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, btst_imm_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000282u, 0x0003u);
    am_memory_write8(&memory, 0x00000300u, 0xFFu);
    cpu.pc = 0x00000280u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C);
    nvc_before = (uint16_t)(cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C));

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & (AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)) == nvc_before,
          "N, V, and C are all completely unaffected - only Z changes");
    am_memory_read8(&memory, 0x00000300u, &byte_after);
    CHECK(byte_after == 0xFFu, "the memory byte is never modified by BTST");
}

static void test_btst_imm_ai_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_ai_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_ai_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000300u; /* a VALID address - proves the extension-word read is what fails, not the destination */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the bit-number extension-word read fails FIRST, before the destination address is even used");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, btst_imm_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000292u, 0x0003u); /* the extension-word read succeeds */
    cpu.pc = 0x00000290u;
    cpu.a[0] = 0x00000400u; /* invalid address */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the destination byte read fails SEPARATELY, after the extension-word read already succeeded");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, btst_imm_ai_opcode(3u));
    am_memory_write16(&memory, 0x000002A2u, 0x0001u);
    am_memory_write8(&memory, 0x00000300u, 0x02u); /* bit 1 is set */
    cpu.pc = 0x000002A0u;
    poison_registers(&cpu);
    cpu.a[3] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z correctly reflects the memory byte's own bit 1 (set)");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[7] == 0xDEAD0007u,
          "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u
              && cpu.a[2] == 0xBEEF0002u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_btst_imm_ai_does_not_misdecode_register_form_or_dn_immediate_form(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_ai_does_not_misdecode_register_form_or_dn_immediate_form\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* the register-bit-number AI form's own real opcode (bit 8 = 1) must still read D1, not an extension word */
    am_memory_write16(&memory, 0x000002B0u, btst_ai_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000300u, 0x08u);
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.pc == 0x000002B2u, "the register-bit-number-shaped opcode (bit 8 = 1) advances pc by only 2, "
          "confirming it decoded through its OWN handler, not the immediate form's");

    /* the Dn-destination immediate form's own real opcode (mode = 000) must test D0, not read Memory */
    am_memory_write16(&memory, 0x000002C0u, btst_imm_opcode(0u));
    am_memory_write16(&memory, 0x000002C2u, 0x0003u);
    cpu.pc = 0x000002C0u;
    cpu.d[0] = 0x00000000u;
    cpu.a[0] = 0x00000400u; /* deliberately invalid - would fail if wrongly dispatched to the AI handler */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "the Dn-destination-shaped opcode (mode = 000) is decoded as BTST #<data>,Dn, never touching "
          "Memory at A0's own (invalid) address");
}

static void test_btst_imm_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_btst_imm_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000002D0u, btst_imm_ai_opcode(2u));
    am_memory_write16(&memory_a, 0x000002D2u, 0x0002u);
    am_memory_write8(&memory_a, 0x00000300u, 0x04u);
    am_memory_write16(&memory_b, 0x000002D0u, btst_imm_ai_opcode(2u));
    am_memory_write16(&memory_b, 0x000002D2u, 0x0002u);
    am_memory_write8(&memory_b, 0x00000300u, 0x04u);
    cpu_a.pc = 0x000002D0u;
    cpu_b.pc = 0x000002D0u;
    cpu_a.a[2] = 0x00000300u;
    cpu_b.a[2] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed BTST #<data>,(An) with identical starting state are byte-for-byte identical");
}

/* ===================== BTST #<data>,<ea> - remaining Memory submodes (R0256) ===================== */

static uint16_t btst_imm_pi_opcode(unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PI_MATCH | an_reg);
}
static uint16_t btst_imm_pd_opcode(unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PD_MATCH | an_reg);
}
static uint16_t btst_imm_di_opcode(unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_IMM_DI_MATCH | an_reg);
}
static uint16_t btst_imm_ix_opcode(unsigned an_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_IMM_IX_MATCH | an_reg);
}
static uint16_t btst_imm_aw_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_BTST_IMM_AW_MATCH;
}
static uint16_t btst_imm_al_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_BTST_IMM_AL_MATCH;
}

static void test_btst_imm_pi_reads_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_pi_reads_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, btst_imm_pi_opcode(0u));
    am_memory_write16(&memory, 0x000002E2u, 0x0003u);
    am_memory_write8(&memory, 0x00000010u, 0x08u); /* bit 3 is 1 */
    cpu.pc = 0x000002E0u;
    cpu.a[0] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #3,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x000002E4u, "pc advances by exactly 4 - opcode word plus the bit-number extension word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z reflects the memory byte's own bit 3 (1)");
    CHECK(cpu.a[0] == 0x00000011u, "*** A0 is postincremented by 1 after a successful read");
}

static void test_btst_imm_pi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_pi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_pi_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before A0 is even used");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_pd_predecrements_and_reads(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_pd_predecrements_and_reads\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, btst_imm_pd_opcode(0u));
    am_memory_write16(&memory, 0x000002F2u, 0x0003u);
    am_memory_write8(&memory, 0x00000010u, 0x08u);
    cpu.pc = 0x000002F0u;
    cpu.a[0] = 0x00000011u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** the address is decremented before the read: A0 - 1 = 0x10, "
          "whose own bit 3 is 1");
    CHECK(cpu.a[0] == 0x00000010u, "A0 is predecremented by 1");
}

static void test_btst_imm_pd_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_pd_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_pd_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000011u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before A0 is even used");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, btst_imm_di_opcode(0u));
    am_memory_write16(&memory, 0x00000302u, 0x0002u); /* bit number = 2, read FIRST */
    am_memory_write16(&memory, 0x00000304u, 0x0010u); /* displacement = 16, read SECOND */
    am_memory_write8(&memory, 0x00000020u, 0x04u); /* bit 2 is 1 */
    cpu.pc = 0x00000300u;
    cpu.a[0] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #2,(16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000306u, "pc advances by exactly 6 - opcode word + bit-number word + displacement word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** the bit number (2, from the FIRST extension word) and the "
          "address (A0 + 16 = 0x20, from the SECOND extension word) are correctly kept separate");
}

static void test_btst_imm_di_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_di_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_di_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before the displacement word is even read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, btst_imm_ix_opcode(0u));
    am_memory_write16(&memory, 0x00000312u, 0x0000u); /* bit number = 0, read FIRST */
    am_memory_write16(&memory, 0x00000314u, 0x2804u); /* index = D2, long, disp8 = 4, read SECOND */
    am_memory_write8(&memory, 0x00000024u, 0x01u); /* bit 0 is 1 */
    cpu.pc = 0x00000310u;
    cpu.a[0] = 0x00000010u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #0,(4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000316u, "pc advances by exactly 6 - opcode word + bit-number word + brief word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** address = A0(0x10) + D2(0x10) + disp8(4) = 0x24, whose own bit 0 "
          "is 1");
}

static void test_btst_imm_ix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_ix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_ix_opcode(0u));
    cpu.pc = 0x000003FEu;
    cpu.a[0] = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before the brief word is even read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, btst_imm_aw_opcode());
    am_memory_write16(&memory, 0x00000322u, 0x0003u); /* bit number = 3, read FIRST */
    am_memory_write16(&memory, 0x00000324u, 0x0010u); /* absolute address 0x10, read SECOND */
    am_memory_write8(&memory, 0x00000010u, 0x08u); /* bit 3 is 1 */
    cpu.pc = 0x00000320u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #3,($10).W returns AM_OK");
    CHECK(cpu.pc == 0x00000326u, "pc advances by exactly 6 - opcode word + bit-number word + absolute-address word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z reflects the memory byte at the absolute address's own bit 3 (1)");
}

static void test_btst_imm_aw_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_aw_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_aw_opcode());
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before the absolute-address word is even read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, btst_imm_al_opcode());
    am_memory_write16(&memory, 0x00000332u, 0x0000u); /* bit number = 0, read FIRST */
    am_memory_write32(&memory, 0x00000334u, 0x00000010u); /* absolute address, read SECOND */
    am_memory_write8(&memory, 0x00000010u, 0x01u); /* bit 0 is 1 */
    cpu.pc = 0x00000330u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #0,($00000010).L returns AM_OK");
    CHECK(cpu.pc == 0x00000338u, "pc advances by exactly 8 - opcode word + bit-number word + 32-bit absolute address");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z reflects the memory byte at the absolute address's own bit 0 (1)");
}

static void test_btst_imm_al_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_al_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_al_opcode());
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before the 32-bit absolute-address word is even read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

/* ===================== BTST Dn,(d16,PC) (PC-relative Displacement, register bit-number) (R0257) ===================== */

static uint16_t btst_pcdi_opcode(unsigned bitnum_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_PCDI_MATCH | (bitnum_reg << 9));
}
static uint16_t btst_pcix_opcode(unsigned bitnum_reg)
{
    return (uint16_t)(AM_CPU_OPCODE_BTST_PCIX_MATCH | (bitnum_reg << 9));
}
static uint16_t btst_imm_pcdi_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_BTST_IMM_PCDI_MATCH;
}
static uint16_t btst_imm_pcix_opcode(void)
{
    return (uint16_t)AM_CPU_OPCODE_BTST_IMM_PCIX_MATCH;
}

static void test_btst_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, btst_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000152u, 0x0010u); /* displacement = +16 */
    am_memory_write8(&memory, 0x00000162u, 0x04u); /* bit 2 is 1 */
    cpu.pc = 0x00000150u;
    cpu.d[1] = 2u; /* bit number */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D1,(16,PC) returns AM_OK");
    CHECK(cpu.pc == 0x00000154u, "pc advances by exactly 4 - opcode word plus displacement extension word "
          "(no bit-number extension word - the register form takes it from D1)");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** PC-RELATIVE BASE: the base is the address of the EXTENSION WORD "
          "ITSELF (0x152), not the opcode address (0x150) - 0x152 + 16 = 0x162, whose own bit 2 is 1");
}

static void test_btst_pcdi_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_pcdi_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, btst_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x00000152u, 0x7FFEu); /* displacement pushes the address out of bounds */
    cpu.pc = 0x00000150u;
    cpu.d[1] = 2u;
    memfault_fail_address(0x00008150u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the out-of-bounds destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged - pc is NOT advanced");
    memfault_reset();
}

static void test_btst_pcdi_does_not_misdecode_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_pcdi_does_not_misdecode_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, btst_al_opcode(1u)); /* R0253/R0254's own real AL shape */
    am_memory_write32(&memory, 0x00000162u, 0x00000170u);
    am_memory_write8(&memory, 0x00000170u, 0x00u);
    cpu.pc = 0x00000160u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the AL-shaped opcode still decodes through its OWN "
          "handler, not PCDI's");
    CHECK(cpu.pc == 0x00000166u, "pc advances by exactly 6, matching AL's own shape - not PCDI's 4");
}

static void test_btst_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, btst_pcix_opcode(0u));
    am_memory_write16(&memory, 0x00000172u, 0x2804u); /* index = D2, long, disp8 = 4 */
    am_memory_write8(&memory, 0x00000186u, 0x01u); /* bit 0 is 1 */
    cpu.pc = 0x00000170u;
    cpu.d[0] = 0u; /* bit number */
    cpu.d[2] = 0x00000010u; /* index register value: 16 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D0,(4,PC,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000174u, "pc advances by exactly 4 - opcode word plus brief extension word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** PC-RELATIVE BASE: the base is the address of the EXTENSION WORD "
          "ITSELF (0x172), not the opcode address (0x170) - 0x172 + D2(16) + disp8(4) = 0x186, whose own bit 0 "
          "is 1");
}

static void test_btst_pcix_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_pcix_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, btst_pcix_opcode(0u));
    am_memory_write16(&memory, 0x00000172u, 0x0000u); /* index = D0, word, disp8 = 0 */
    cpu.pc = 0x00000170u;
    cpu.d[0] = 0x00007FFEu; /* index value: ea = 0x172 + 0x7FFE = 0x8170 */
    memfault_fail_address(0x00008170u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the injected destination read failure propagates");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged - pc is NOT advanced");
    memfault_reset();
}

static void test_btst_pcix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_btst_pcix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000180u, btst_pcix_opcode(3u));
    am_memory_write16(&memory_a, 0x00000182u, 0x0002u);
    am_memory_write8(&memory_a, 0x00000184u, 0x08u);
    am_memory_write16(&memory_b, 0x00000180u, btst_pcix_opcode(3u));
    am_memory_write16(&memory_b, 0x00000182u, 0x0002u);
    am_memory_write8(&memory_b, 0x00000184u, 0x08u);
    cpu_a.pc = 0x00000180u;
    cpu_b.pc = 0x00000180u;
    cpu_a.d[3] = 3u;
    cpu_b.d[3] = 3u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0, "two identically-initialized instances produce identical "
          "results");
}

/* ===================== BTST #<data>,(d16,PC) / #<data>,(d8,PC,Xn) (PC-relative, immediate bit-number) (R0257) ===================== */

static void test_btst_imm_pcdi_uses_second_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_pcdi_uses_second_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, btst_imm_pcdi_opcode());
    am_memory_write16(&memory, 0x00000192u, 0x0002u); /* bit number = 2, read FIRST */
    am_memory_write16(&memory, 0x00000194u, 0x0010u); /* displacement = +16, read SECOND */
    am_memory_write8(&memory, 0x000001A4u, 0x04u); /* bit 2 is 1 */
    cpu.pc = 0x00000190u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #2,(16,PC) returns AM_OK");
    CHECK(cpu.pc == 0x00000196u, "pc advances by exactly 6 - opcode word + bit-number word + displacement word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** PC-RELATIVE BASE FOR THE IMMEDIATE FORM: the base is the address of "
          "the DISPLACEMENT extension word itself (0x194, the SECOND extension word - not 0x192, the first, "
          "which holds the bit number instead) - 0x194 + 16 = 0x1A4, whose own bit 2 is 1");
}

static void test_btst_imm_pcdi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_pcdi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_pcdi_opcode());
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before the displacement word is even read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_pcix_uses_second_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_pcix_uses_second_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, btst_imm_pcix_opcode());
    am_memory_write16(&memory, 0x000001B2u, 0x0000u); /* bit number = 0, read FIRST */
    am_memory_write16(&memory, 0x000001B4u, 0x2804u); /* index = D2, long, disp8 = 4, read SECOND */
    am_memory_write8(&memory, 0x000001C8u, 0x01u); /* bit 0 is 1 */
    cpu.pc = 0x000001B0u;
    cpu.d[2] = 0x00000010u; /* index register value: 16 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST #0,(4,PC,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001B6u, "pc advances by exactly 6 - opcode word + bit-number word + brief word");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "*** PC-RELATIVE BASE FOR THE IMMEDIATE FORM: the base is the address of "
          "the BRIEF extension word itself (0x1B4, the SECOND extension word) - 0x1B4 + D2(16) + disp8(4) = "
          "0x1C8, whose own bit 0 is 1");
}

static void test_btst_imm_pcix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_btst_imm_pcix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, btst_imm_pcix_opcode());
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the bit-number extension-word read fails first, before the brief word is even read");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_btst_imm_pcdi_does_not_misdecode_register_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_imm_pcdi_does_not_misdecode_register_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, btst_pcdi_opcode(1u)); /* R0257's own register form shape */
    am_memory_write16(&memory, 0x000001C2u, 0x0010u);
    am_memory_write8(&memory, 0x000001D2u, 0x00u);
    cpu.pc = 0x000001C0u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the register-form-shaped opcode still decodes "
          "through its OWN handler, not the immediate form's");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4, matching the register form's own shape - not the "
          "immediate form's 6");
}


/* ---------------------------------------------------------------- */
/* R0368: BTST Dn,#<data> - the dynamic BTST with an IMMEDIATE       */
/* destination. Legal for BTST alone among the bit instructions,     */
/* because BTST does not write its destination.                      */
/*                                                                   */
/* The operand is a BYTE, so the bit number is taken modulo 8, NOT   */
/* modulo 32 as in the register-destination form. That distinction   */
/* is what these tests exist to pin down: a modulo-32 implementation */
/* passes every small-bit-number case and fails only above 7.        */
/* ---------------------------------------------------------------- */

static void test_btst_dn_imm_reports_a_set_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_dn_imm_reports_a_set_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_BTST_DN_IMM_MATCH | (5u << 9)));
    am_memory_write16(&memory, 0x00000012u, 0x0088u); /* the MCL68 suite's own operand */
    cpu.pc = 0x00000010u;
    cpu.d[5] = 3u;                 /* bit 3 of 0x88 is 1 */
    cpu.sr = AM_CPU_SR_Z;          /* poisoned: must be cleared */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D5,#$88 returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is CLEAR: the tested bit was 1");
    CHECK(cpu.pc == 0x00000014u, "pc advanced past the immediate extension word");
}

static void test_btst_dn_imm_reports_a_clear_bit(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_dn_imm_reports_a_clear_bit\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_BTST_DN_IMM_MATCH | (5u << 9)));
    am_memory_write16(&memory, 0x00000012u, 0x0088u);
    cpu.pc = 0x00000010u;
    cpu.d[5] = 0u;                 /* bit 0 of 0x88 is 0 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D5,#$88 returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is SET: the tested bit was 0");
}

static void test_btst_dn_imm_takes_the_bit_number_modulo_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_dn_imm_takes_the_bit_number_modulo_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_BTST_DN_IMM_MATCH | (1u << 9)));
    am_memory_write16(&memory, 0x00000012u, 0x0001u); /* only bit 0 is set */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 24u;                /* 24 % 8 == 0; 24 % 32 == 24 */
    cpu.sr = AM_CPU_SR_Z;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D1,#$01 returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u,
          "bit number 24 wrapped to bit 0 (modulo 8, the BYTE rule), not to bit 24");
}

static void test_btst_dn_imm_uses_the_low_byte_of_the_extension_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_dn_imm_uses_the_low_byte_of_the_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_BTST_DN_IMM_MATCH | (2u << 9)));
    am_memory_write16(&memory, 0x00000012u, 0xFF00u); /* high byte all ones, low byte zero */
    cpu.pc = 0x00000010u;
    cpu.d[2] = 7u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D2,#$00 returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u,
          "Z set: the operand is the LOW byte of the extension word, the high byte is ignored");
}

static void test_btst_dn_imm_writes_no_other_flag_and_no_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t sr_before;

    printf("test_btst_dn_imm_writes_no_other_flag_and_no_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_BTST_DN_IMM_MATCH | (0u << 9)));
    am_memory_write16(&memory, 0x00000012u, 0x00FFu);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 1u;
    cpu.sr = (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C);
    sr_before = cpu.sr;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST D0,#$FF returns AM_OK");
    CHECK(cpu.d[0] == 1u, "the bit-number register is not modified");
    CHECK((cpu.sr & (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C))
          == (sr_before & (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_V | AM_CPU_SR_C)),
          "X, N, V and C are all untouched: BTST writes Z alone");
}

int main(void)
{
    printf("=== Aminds CPU Bit Manipulation verification "
           "(R0243: BTST Dn,Dn - register bit-number form, "
           "R0244: BTST #<data>,Dn - immediate bit-number form, "
           "R0253: BTST Dn,(An) - Memory <ea> destination form, "
           "R0257: BTST (d16,PC)/(d8,PC,Xn) - PC-relative control addressing) ===\n\n");

    test_btst_dn_imm_reports_a_set_bit();
    test_btst_dn_imm_reports_a_clear_bit();
    test_btst_dn_imm_takes_the_bit_number_modulo_eight();
    test_btst_dn_imm_uses_the_low_byte_of_the_extension_word();
    test_btst_dn_imm_writes_no_other_flag_and_no_register();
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

    test_btst_ai_returns_ok_and_advances_pc();
    test_btst_ai_sets_z_from_the_memory_byte_own_bit();
    test_btst_ai_bit_number_taken_modulo_8();
    test_btst_ai_does_not_affect_n_v_c_or_the_memory_byte();
    test_btst_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_btst_ai_targets_correct_registers_only();
    test_btst_ai_does_not_misdecode_dn_form_shaped_opcode();
    test_btst_ai_is_deterministic_across_instances();

    test_btst_pi_reads_and_postincrements();
    test_btst_pi_read_failure_does_not_increment_a0();
    test_btst_pd_predecrements_and_reads();
    test_btst_pd_read_failure_does_not_decrement_a0();
    test_btst_di_uses_an_plus_displacement();
    test_btst_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_ix_uses_an_plus_index_plus_disp8();
    test_btst_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_aw_uses_sign_extended_absolute_address();
    test_btst_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_al_uses_full_32_bit_absolute_address();
    test_btst_al_address_word_read_failure_leaves_cpu_completely_unchanged();

    test_btst_imm_ai_returns_ok_and_advances_pc_by_four();
    test_btst_imm_ai_sets_z_from_the_memory_byte_own_bit();
    test_btst_imm_ai_bit_number_taken_modulo_8();
    test_btst_imm_ai_does_not_affect_n_v_c_or_the_memory_byte();
    test_btst_imm_ai_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_ai_targets_correct_registers_only();
    test_btst_imm_ai_does_not_misdecode_register_form_or_dn_immediate_form();
    test_btst_imm_ai_is_deterministic_across_instances();

    test_btst_imm_pi_reads_and_postincrements();
    test_btst_imm_pi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_pd_predecrements_and_reads();
    test_btst_imm_pd_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_di_uses_an_plus_displacement();
    test_btst_imm_di_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_ix_uses_an_plus_index_plus_disp8();
    test_btst_imm_ix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_aw_uses_sign_extended_absolute_address();
    test_btst_imm_aw_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_al_uses_full_32_bit_absolute_address();
    test_btst_imm_al_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();

    test_btst_pcdi_uses_extension_word_address_as_base();
    test_btst_pcdi_source_read_failure_leaves_cpu_completely_unchanged();
    test_btst_pcdi_does_not_misdecode_al_shape();
    test_btst_pcix_uses_extension_word_address_as_base();
    test_btst_pcix_source_read_failure_leaves_cpu_completely_unchanged();
    test_btst_pcix_is_deterministic_across_instances();

    test_btst_imm_pcdi_uses_second_extension_word_address_as_base();
    test_btst_imm_pcdi_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_pcix_uses_second_extension_word_address_as_base();
    test_btst_imm_pcix_bit_number_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_btst_imm_pcdi_does_not_misdecode_register_form_shape();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
