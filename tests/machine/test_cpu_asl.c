/*
 * test_cpu_asl.c
 *
 * Host-Side Automated Validation for the ASL mnemonic: R0245 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ASL.L #<data>,Dn (quick-immediate count, `.L` size only) opens the
 * Shift/Rotate family. X = C = the last bit shifted out of the top;
 * V is set unless the top (data+1) bits of the ORIGINAL value are all
 * identical (the sign bit changed at some point during the shift) -
 * re-derived from Musashi's own `asl,32,s` handler, not assumed from
 * any prior arithmetic mnemonic's own CCR shape. Unlike ADDQ, V and C
 * CAN both be set together for ASL.
 *
 * R0249 extends this file in place with `ASL.L Dx,Dy` (register-count
 * form): the count comes from a Dn register's own low 6 bits
 * (`Dx & 0x3F`, range 0-63) instead of a fixed 1-8 quick immediate,
 * re-derived from Musashi's own `asl,32,r` handler. Genuinely new
 * three-way branch: `count == 0` leaves the destination completely
 * unchanged with C cleared and X left UNTOUCHED (the only case in the
 * whole Shift/Rotate family where a Shift instruction does not set
 * X = C together); `1 <= count < 32` reuses the quick-count form's own
 * proven formulas; `count >= 32` collapses the result to 0 with C/X
 * reduced to a single-bit test on the original value and V reduced to
 * a simple "original value was nonzero" test.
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

/* data: the real quick shift-count VALUE (1-8), not the raw 3-bit
 * field - a field value of 0 means 8, matching ADDQ's own R0225
 * convention exactly. */
static uint16_t asl_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (field << 9) | dst);
}

static void test_asl_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
}

static void test_asl_l_computes_basic_shift(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_computes_basic_shift\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, asl_l_opcode(3u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 5u; /* 5 << 3 = 40 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 40u, "D0 = 5 << 3 = 40");
}

static void test_asl_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 256u, "*** field value 0 means shift count 8: 1 << 8 = 256, matching ADDQ's own R0225 convention");
}

static void test_asl_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, asl_l_opcode(1u, 3u));
    cpu.pc = 0x00000040u;
    poison_registers(&cpu);
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = 5 << 1 = 10");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asl_l_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x40000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "0x40000000 << 1 = 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
}

static void test_asl_l_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "0x80000000 << 1 = 0 (the top bit shifts entirely out)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
}

static void test_asl_l_v_and_c_can_both_be_set_together(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_v_and_c_can_both_be_set_together\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 31 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "*** V is ALSO set: the sign changed from negative (0x80000000) to zero/non-negative during "
          "the shift - UNLIKE ADDQ, V and C CAN both be set together for ASL");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
}

static void test_asl_l_v_clear_when_sign_stable(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_v_clear_when_sign_stable\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000080u;
    cpu.d[0] = 0xC0000000u; /* top two bits both 1: sign stays negative throughout the single shift */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "0xC0000000 << 1 = 0x80000000 (still negative)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: the sign bit never changed during the shift");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 31 was 1");
}

static void test_asl_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asl_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_asl_l_does_not_misdecode_asr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_does_not_misdecode_asr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 8u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 4u, "an ASR-shaped opcode (bit 8 = 0) is decoded as ASR's own real effect (8 >> 1 = 4), "
          "not ASL's own left shift - ASL.L's mask never matches this opcode");
}

static void test_asl_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, asl_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000B0u, asl_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASL.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0249: ASL.L Dx,Dy (register-count form) */

static uint16_t asl_l_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_asl_l_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, asl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.L D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000000C2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK(cpu.d[0] == 10u, "D0 = 5 << 1 = 10, confirming the count comes from D1's own value, not a quick field");
}

static void test_asl_l_r_count_zero_leaves_destination_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_count_zero_leaves_destination_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, asl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 0u; /* count = 0 */
    cpu.d[0] = 0x80000000u;
    cpu.sr = AM_CPU_SR_X | AM_CPU_SR_C; /* poison X and C beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "*** count == 0: the destination is COMPLETELY UNCHANGED (impossible for the "
          "quick-count form, whose field is always 1-8)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is still freshly computed from the (unchanged) value");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is still freshly computed from the (unchanged) value");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEARED even though count == 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is CLEARED even though count == 0");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u,
          "*** X is left EXACTLY as it was (SET) - the ONLY case in the whole Shift/Rotate family where a Shift "
          "instruction does not set X = C together");
}

static void test_asl_l_r_count_32_collapses_result_with_carry_from_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_count_32_collapses_result_with_carry_from_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, asl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 32u;
    cpu.d[0] = 0x00000001u; /* bit 0 is 1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "*** count == 32: the result COLLAPSES to 0 - a range the quick-count form's "
          "own 1-8 field can never reach");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "C and X are set: at count == 32 exactly, they take bit 0 of the ORIGINAL value (which was 1)");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the original value was nonzero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set (result is 0)");
}

static void test_asl_l_r_count_32_with_bit_zero_clear_gives_carry_clear_but_v_still_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_count_32_with_bit_zero_clear_gives_carry_clear_but_v_still_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, asl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 32u;
    cpu.d[0] = 0x00000002u; /* bit 0 is 0, but the value is still nonzero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "result is still 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u,
          "*** C and X are CLEAR this time (bit 0 of the original value was 0)");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "*** V is STILL set - it depends only on \"original value nonzero\", not on bit 0 specifically, "
          "proving C/X and V use genuinely different tests at count >= 32");
}

static void test_asl_l_r_count_above_32_always_clears_carry_regardless_of_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_count_above_32_always_clears_carry_regardless_of_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, asl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 40u; /* count > 32 */
    cpu.d[0] = 0xFFFFFFFFu; /* bit 0 is 1, yet C must still be clear - only count == 32 exactly reads it */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "result is 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u,
          "*** C and X are CLEAR even though bit 0 of the original value was 1 - only count == 32 EXACTLY reads "
          "that bit; every larger count clears C/X unconditionally");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the original value was nonzero");
}

static void test_asl_l_r_count_register_is_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_count_register_is_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, asl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0x00000043u; /* 67 decimal; 67 & 0x3F = 3 */
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 8u,
          "*** D1 = 67 is masked to count = 67 & 0x3F = 3, giving 1 << 3 = 8 - proving the count register's own "
          "full 32-bit value is masked down to its low 6 bits, not used directly or masked to a narrower width");
}

static void test_asl_l_r_same_register_for_count_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_same_register_for_count_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, asl_l_r_opcode(3u, 3u));
    cpu.pc = 0x00000120u;
    cpu.d[3] = 2u; /* serves as BOTH the count (2) and the value being shifted (2) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 8u,
          "*** ASL.L D3,D3: the count (2) is read from D3's own ORIGINAL value BEFORE D3 is overwritten with the "
          "shift result (2 << 2 = 8) - proves the handler reads all inputs before writing any output");
}

static void test_asl_l_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, asl_l_r_opcode(1u, 3u));
    cpu.pc = 0x00000130u;
    poison_registers(&cpu);
    cpu.d[1] = 1u; /* count register: overridden to a valid small count */
    cpu.d[3] = 5u; /* destination register */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = 5 << 1 = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged by the shift");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asl_l_r_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asl_l_r_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, asl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_asl_l_r_does_not_misdecode_quick_form_or_asr_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_r_does_not_misdecode_quick_form_or_asr_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* the quick-count form's own real opcode (i = 0) must still decode as a quick shift, not read D1 as a count */
    am_memory_write16(&memory, 0x00000150u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000150u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u; /* if this were misread as a register-count opcode, the count would be 63, not 1 */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 10u, "a quick-count-shaped opcode (i = 0) is decoded as a quick shift by 1, not a "
          "register-count shift reading D1's own value - ASL.L Dn,Dn's own mask never matches this opcode");

    /* an ASR register-count-shaped opcode (d = 0) must decode as ASR, not ASL */
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_R_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x00000160u;
    cpu.d[0] = 8u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 4u, "an ASR register-count-shaped opcode (d = 0) is decoded as ASR's own real effect "
          "(8 >> 1 = 4), not ASL's own left shift");
}

static void test_asl_l_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_l_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, asl_l_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000170u, asl_l_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASL.L Dx,Dy with identical starting state are byte-for-byte identical");
}

/* R0258: ASL.B/.W #<data>,Dn (quick-count byte/word "second wave") */

static uint16_t asl_b_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_MATCH | (field << 9) | dst);
}
static uint16_t asl_w_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_MATCH | (field << 9) | dst);
}

static void test_asl_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, asl_b_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.B #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_asl_b_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, asl_b_opcode(1u, 0u));
    cpu.pc = 0x00000110u;
    cpu.d[0] = 0xDEADBE05u; /* low byte 0x05 = 5 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE0Au, "*** only the low byte is shifted (5 << 1 = 10 = 0x0A) - the upper 24 bits "
          "of D0 are completely preserved");
}

static void test_asl_b_data_eight_clears_the_entire_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_data_eight_clears_the_entire_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0xFFFFFF01u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "*** field value 0 means shift count 8: shifting an 8-bit value by its "
          "own full width (8) clears it entirely - 1 << 8, masked to 8 bits, is 0");
    CHECK((cpu.d[0] & 0xFFFFFF00u) == 0xFFFFFF00u, "the upper 24 bits are unaffected");
}

static void test_asl_b_data_eight_sets_v_whenever_original_nonzero_even_if_uniform(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_data_eight_sets_v_whenever_original_nonzero_even_if_uniform\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0x000000FFu; /* uniform: all eight bits are 1 - "top bits all identical" would say V clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "*** GENUINE BYTE-WIDTH BOUNDARY: at data == 8 == width, the sign "
          "changes on the FINAL shift step regardless of whether the original byte's own bits were all "
          "identical (0xFF here) - confirmed against Musashi's own asl,8,s,. handler, which carries an "
          "explicit `shift < 8` guard disabling the ordinary all-ones exemption exactly at this boundary");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: the last bit shifted out (original bit 7, which was 1) was 1");
}

static void test_asl_b_sets_n_for_negative_byte_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_sets_n_for_negative_byte_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, asl_b_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0x00000040u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x80u, "0x40 << 1 = 0x80");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result (bit 7 of the BYTE, not bit 31)");
}

static void test_asl_b_v_and_c_can_both_be_set_together(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_v_and_c_can_both_be_set_together\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, asl_b_opcode(1u, 0u));
    cpu.pc = 0x00000150u;
    cpu.d[0] = 0x00000080u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 7 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is also set: the sign changed from negative to zero during the shift");
}

static void test_asl_b_does_not_misdecode_asl_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_does_not_misdecode_asl_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, asl_w_opcode(1u, 0u)); /* R0258's own real ASL.W shape */
    cpu.pc = 0x00000160u;
    cpu.d[0] = 0x0000BEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00007DDEu, "the ASL.W-shaped opcode still decodes through its OWN handler (16-bit "
          "shift), not ASL.B's own 8-bit one");
}

static void test_asl_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, asl_b_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x00000170u, asl_b_opcode(2u, 1u));
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASL.B #<data>,Dn with identical starting state are byte-for-byte identical");
}

static void test_asl_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, asl_w_opcode(1u, 0u));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000182u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_asl_w_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, asl_w_opcode(1u, 0u));
    cpu.pc = 0x00000190u;
    cpu.d[0] = 0xDEAD0005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD000Au, "*** only the low word is shifted (5 << 1 = 10 = 0x0A) - the upper 16 bits "
          "of D0 are completely preserved");
}

static void test_asl_w_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0100u, "field value 0 means shift count 8: 1 << 8 = 0x100 - width (16) "
          "comfortably exceeds quick-count's own max data (8), so this is an ordinary case, not a boundary");
}

static void test_asl_w_sets_n_for_negative_word_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_sets_n_for_negative_word_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, asl_w_opcode(1u, 0u));
    cpu.pc = 0x000001B0u;
    cpu.d[0] = 0x00004000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x8000u, "0x4000 << 1 = 0x8000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result (bit 15 of the WORD, not bit 31)");
}

static void test_asl_w_v_and_c_can_both_be_set_together(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_v_and_c_can_both_be_set_together\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, asl_w_opcode(1u, 0u));
    cpu.pc = 0x000001C0u;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 15 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is also set: the sign changed from negative to zero during the shift");
}

static void test_asl_w_does_not_misdecode_asl_l_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_does_not_misdecode_asl_l_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, asl_l_opcode(1u, 0u)); /* R0245's own real ASL.L shape */
    cpu.pc = 0x000001D0u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "the ASL.L-shaped opcode still decodes through its OWN handler (32-bit "
          "shift), not ASL.W's own 16-bit one");
}

static void test_asl_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001E0u, asl_w_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000001E0u, asl_w_opcode(2u, 1u));
    cpu_a.pc = 0x000001E0u;
    cpu_b.pc = 0x000001E0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASL.W #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0259: ASL.B/.W Dx,Dy (register-count byte/word "second wave") */

static uint16_t asl_b_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_R_MATCH | (count_reg << 9) | dst);
}
static uint16_t asl_w_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_asl_b_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, asl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 1u;
    cpu.d[0] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.B D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK((cpu.d[0] & 0xFFu) == 10u, "D0 low byte = 5 << 1 = 10, confirming the count comes from D1's own value");
}

static void test_asl_b_r_count_zero_leaves_destination_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_count_zero_leaves_destination_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, asl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xDEADBE80u;
    cpu.sr = AM_CPU_SR_X | AM_CPU_SR_C;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE80u, "*** count == 0: the destination is COMPLETELY UNCHANGED, upper bits included");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEARED even though count == 0");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "*** X is left EXACTLY as it was (SET)");
}

static void test_asl_b_r_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, asl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEADBE05u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE0Au, "*** only the low byte is shifted - the upper 24 bits of D0 are completely "
          "preserved");
}

static void test_asl_b_r_count_eight_collapses_with_carry_from_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_count_eight_collapses_with_carry_from_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, asl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 8u; /* count == width for .B - unreachable via quick-count's own 1-8 field */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "*** count == 8 (== width): the result COLLAPSES to 0 - the "
          "register-count form's own 0-63 range reaches this boundary trivially, unlike quick-count's own "
          "1-8 field");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "C and X are set: at count == 8 exactly, they take bit 0 of the ORIGINAL value (which was 1)");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the original value was nonzero");
}

static void test_asl_b_r_count_above_eight_always_clears_carry_regardless_of_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_count_above_eight_always_clears_carry_regardless_of_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, asl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 20u; /* count > width */
    cpu.d[0] = 0x000000FFu; /* bit 0 is 1, yet C must still be clear - only count == 8 exactly reads it */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "result is 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u,
          "*** C and X are CLEAR even though bit 0 of the original value was 1 - only count == 8 EXACTLY reads "
          "that bit");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the original value was nonzero");
}

static void test_asl_b_r_count_register_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_count_register_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, asl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 0x00000043u; /* 67 decimal; 67 & 0x3F = 3 */
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 8u, "*** D1 = 67 is masked to count = 67 & 0x3F = 3, giving 1 << 3 = 8 - the "
          "SAME 6-bit mask as the .L form (R0249), unnarrowed for the byte destination");
}

static void test_asl_b_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, asl_b_r_opcode(1u, 3u));
    cpu.pc = 0x00000260u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 10u, "D3 low byte = 5 << 1 = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asl_b_r_does_not_misdecode_quick_form_or_asl_w_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_b_r_does_not_misdecode_quick_form_or_asl_w_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000270u, asl_b_opcode(1u, 0u));
    cpu.pc = 0x00000270u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u; /* if misread as register-count, count would be 63, not 1 */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 10u, "a quick-count-shaped opcode (i = 0) still decodes as a quick shift by 1, "
          "not a register-count shift reading D1's own value");

    am_memory_write16(&memory, 0x00000280u, asl_w_r_opcode(1u, 0u)); /* R0259's own real ASL.W Dx,Dy shape */
    cpu.pc = 0x00000280u;
    cpu.d[0] = 0x0000BEEFu;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00007DDEu, "the ASL.W Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(16-bit shift), not ASL.B's own 8-bit one");
}

static void test_asl_b_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_b_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000290u, asl_b_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000290u, asl_b_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000290u;
    cpu_b.pc = 0x00000290u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASL.B Dx,Dy with identical starting state are byte-for-byte identical");
}

static void test_asl_w_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, asl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000002A2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK((cpu.d[0] & 0xFFFFu) == 10u, "D0 low word = 5 << 1 = 10");
}

static void test_asl_w_r_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_r_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, asl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEAD0005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD000Au, "*** only the low word is shifted - the upper 16 bits of D0 are completely "
          "preserved");
}

static void test_asl_w_r_count_sixteen_collapses_with_carry_from_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_r_count_sixteen_collapses_with_carry_from_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, asl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 16u; /* count == width for .W */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0000u, "*** count == 16 (== width): the result COLLAPSES to 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "C and X are set: at count == 16 exactly, they take bit 0 of the ORIGINAL value (which was 1)");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the original value was nonzero");
}

static void test_asl_w_r_count_above_sixteen_always_clears_carry_regardless_of_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_r_count_above_sixteen_always_clears_carry_regardless_of_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, asl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 40u;
    cpu.d[0] = 0x0000FFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0000u, "result is 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u,
          "*** C and X are CLEAR even though bit 0 of the original value was 1 - only count == 16 EXACTLY reads "
          "that bit");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: the original value was nonzero");
}

static void test_asl_w_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, asl_w_r_opcode(1u, 3u));
    cpu.pc = 0x000002E0u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFFFu) == 10u, "D3 low word = 5 << 1 = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asl_w_r_does_not_misdecode_quick_form_or_asl_l_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_w_r_does_not_misdecode_quick_form_or_asl_l_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000002F0u, asl_w_opcode(1u, 0u));
    cpu.pc = 0x000002F0u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 10u, "a quick-count-shaped opcode (i = 0) still decodes as a quick shift by 1, "
          "not a register-count shift reading D1's own value");

    am_memory_write16(&memory, 0x00000300u, asl_l_r_opcode(1u, 0u)); /* R0249's own real ASL.L Dx,Dy shape */
    cpu.pc = 0x00000300u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000000u, "the ASL.L Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(32-bit shift), not ASL.W's own 16-bit one");
}

static void test_asl_w_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_w_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000310u, asl_w_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000310u, asl_w_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000310u;
    cpu_b.pc = 0x00000310u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASL.W Dx,Dy with identical starting state are byte-for-byte identical");
}

/* ===================== ASL.W <ea> memory forms (R0275) ===================== */

static uint16_t asl_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASL_W_AI_MATCH | reg_an); }
static uint16_t asl_w_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASL_W_PI_MATCH | reg_an); }
static uint16_t asl_w_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASL_W_PD_MATCH | reg_an); }
static uint16_t asl_w_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASL_W_DI_MATCH | reg_an); }
static uint16_t asl_w_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASL_W_IX_MATCH | reg_an); }
static uint16_t asl_w_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ASL_W_AW_MATCH; }
static uint16_t asl_w_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ASL_W_AL_MATCH; }

static void test_asl_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, asl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no ea extension word for (An)");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10, written back to the SAME address");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_asl_w_ai_v_and_c_can_both_be_set_together(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_ai_v_and_c_can_both_be_set_together\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, asl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0x0000u, "0x8000 << 1 = 0 (masked to 16 bits)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 15 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "*** V is also set: the sign changed from negative to zero during "
          "the shift, same as the Dn-only forms (R0245)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
}

static void test_asl_w_ai_v_clear_when_sign_stable(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_ai_v_clear_when_sign_stable\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, asl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0xC000u); /* top two bits both 1: sign stays negative */
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0x8000u, "0xC000 << 1 = 0x8000 (still negative)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: the sign bit never changed during the shift");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 15 was 1");
}

static void test_asl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_asl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, asl_w_ai_opcode(0u));
    cpu.pc = 0x00000130u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced");
    memfault_reset();
}

static void test_asl_w_ai_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_asl_w_ai_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, asl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 1u);
    am_memory_write8(&memory, 0x000002FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000302u, 0xBBu);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002FFu, &before_byte);
    am_memory_read8(&memory, 0x00000302u, &after_byte);
    CHECK(before_byte == 0xAAu, "the byte immediately before the target word is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target word is untouched");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0x00000300u && cpu.a[1] == 0xBEEF0001u, "A0 and every other A register are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asl_w_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asl_w_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, asl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 1u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged by "
          "ASL.W (An)");
}

static void test_asl_w_ai_does_not_misdecode_asr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_ai_does_not_misdecode_asr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_ASR_W_AI_MATCH | 0u));
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x00000160u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 4u, "an ASR-shaped opcode (direction bit = 0) is decoded as ASR's own real effect "
          "(8 >> 1 = 4), not ASL's own left shift - the two adjacent direction bits never collide");
}

static void test_asl_w_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_w_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, asl_w_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000170u, asl_w_ai_opcode(0u));
    am_memory_write16(&memory_a, 0x00000300u, 7u);
    am_memory_write16(&memory_b, 0x00000300u, 7u);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed ASL.W (An) with identical starting state are byte-for-byte identical");
}

/* ===================== ASL.W remaining forms - one basic test each ===================== */

static void test_asl_w_pi_shifts_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_pi_shifts_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, asl_w_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W (A0)+ returns AM_OK");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
    CHECK(cpu.a[0] == 0x00000302u, "A0 IS postincremented by 2 (word size)");
}

static void test_asl_w_pd_predecrements_and_shifts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_pd_predecrements_and_shifts\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, asl_w_pd_opcode(0u));
    am_memory_write16(&memory, 0x000002FEu, 5u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W -(A0) returns AM_OK");
    am_memory_read16(&memory, 0x000002FEu, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
    CHECK(cpu.a[0] == 0x000002FEu, "A0 IS predecremented by 2 (word size) BEFORE the read");
}

static void test_asl_w_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, asl_w_di_opcode(0u));
    am_memory_write16(&memory, 0x000001A2u, 0x0010u); /* ea displacement: right after the opcode word */
    am_memory_write16(&memory, 0x00000310u, 5u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001A4u, "pc advances by exactly 4 - opcode + 2-byte displacement");
    am_memory_read16(&memory, 0x00000310u, &after);
    CHECK(after == 10u, "address = A0(0x300) + 16 = 0x310, mem(5) << 1 = 10");
}

static void test_asl_w_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, asl_w_ix_opcode(0u));
    am_memory_write16(&memory, 0x000001B2u, 0x2004u);
    am_memory_write16(&memory, 0x00000314u, 5u);
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000314u, &after);
    CHECK(after == 10u, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, mem(5) << 1 = 10");
}

static void test_asl_w_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, asl_w_aw_opcode());
    am_memory_write16(&memory, 0x000001C2u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x000001C0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
}

static void test_asl_w_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asl_w_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, asl_w_al_opcode());
    am_memory_write32(&memory, 0x000001D2u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.W ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001D6u, "pc advances by exactly 6 - opcode + 4-byte absolute address");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0245: ASL.L #<data>,Dn quick-count; R0249: ASL.L Dx,Dy register-count; "
           "R0258: ASL.B/.W #<data>,Dn quick-count; R0259: ASL.B/.W Dx,Dy register-count; "
           "R0275: ASL.W <ea>) ===\n\n");

    test_asl_l_returns_ok_and_advances_pc();
    test_asl_l_computes_basic_shift();
    test_asl_l_data_field_zero_means_eight();
    test_asl_l_targets_correct_register_only();
    test_asl_l_sets_n_for_negative_result();
    test_asl_l_sets_z_for_exact_zero_result();
    test_asl_l_v_and_c_can_both_be_set_together();
    test_asl_l_v_clear_when_sign_stable();
    test_asl_l_leaves_system_byte_unaffected();
    test_asl_l_does_not_misdecode_asr_shaped_opcode();
    test_asl_l_is_deterministic_across_instances();

    test_asl_l_r_returns_ok_and_advances_pc();
    test_asl_l_r_count_zero_leaves_destination_completely_unchanged();
    test_asl_l_r_count_32_collapses_result_with_carry_from_bit_zero();
    test_asl_l_r_count_32_with_bit_zero_clear_gives_carry_clear_but_v_still_set();
    test_asl_l_r_count_above_32_always_clears_carry_regardless_of_bit_zero();
    test_asl_l_r_count_register_is_masked_to_six_bits();
    test_asl_l_r_same_register_for_count_and_destination();
    test_asl_l_r_targets_correct_registers_only();
    test_asl_l_r_leaves_system_byte_unaffected();
    test_asl_l_r_does_not_misdecode_quick_form_or_asr_r_shaped_opcode();
    test_asl_l_r_is_deterministic_across_instances();

    test_asl_b_returns_ok_and_advances_pc();
    test_asl_b_preserves_upper_24_bits_of_destination();
    test_asl_b_data_eight_clears_the_entire_byte();
    test_asl_b_data_eight_sets_v_whenever_original_nonzero_even_if_uniform();
    test_asl_b_sets_n_for_negative_byte_result();
    test_asl_b_v_and_c_can_both_be_set_together();
    test_asl_b_does_not_misdecode_asl_w_shaped_opcode();
    test_asl_b_is_deterministic_across_instances();

    test_asl_w_returns_ok_and_advances_pc();
    test_asl_w_preserves_upper_16_bits_of_destination();
    test_asl_w_data_field_zero_means_eight();
    test_asl_w_sets_n_for_negative_word_result();
    test_asl_w_v_and_c_can_both_be_set_together();
    test_asl_w_does_not_misdecode_asl_l_shaped_opcode();
    test_asl_w_is_deterministic_across_instances();

    test_asl_b_r_returns_ok_and_advances_pc();
    test_asl_b_r_count_zero_leaves_destination_completely_unchanged();
    test_asl_b_r_preserves_upper_24_bits_of_destination();
    test_asl_b_r_count_eight_collapses_with_carry_from_bit_zero();
    test_asl_b_r_count_above_eight_always_clears_carry_regardless_of_bit_zero();
    test_asl_b_r_count_register_masked_to_six_bits();
    test_asl_b_r_targets_correct_registers_only();
    test_asl_b_r_does_not_misdecode_quick_form_or_asl_w_r_shaped_opcode();
    test_asl_b_r_is_deterministic_across_instances();

    test_asl_w_r_returns_ok_and_advances_pc();
    test_asl_w_r_preserves_upper_16_bits_of_destination();
    test_asl_w_r_count_sixteen_collapses_with_carry_from_bit_zero();
    test_asl_w_r_count_above_sixteen_always_clears_carry_regardless_of_bit_zero();
    test_asl_w_r_targets_correct_registers_only();
    test_asl_w_r_does_not_misdecode_quick_form_or_asl_l_r_shaped_opcode();
    test_asl_w_r_is_deterministic_across_instances();

    test_asl_w_ai_basic();
    test_asl_w_ai_v_and_c_can_both_be_set_together();
    test_asl_w_ai_v_clear_when_sign_stable();
    test_asl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_asl_w_ai_targets_correct_memory_only();
    test_asl_w_ai_leaves_system_byte_unaffected();
    test_asl_w_ai_does_not_misdecode_asr_shaped_opcode();
    test_asl_w_ai_is_deterministic_across_instances();
    test_asl_w_pi_shifts_and_postincrements();
    test_asl_w_pd_predecrements_and_shifts();
    test_asl_w_di_uses_an_plus_displacement();
    test_asl_w_ix_uses_an_plus_index_plus_disp8();
    test_asl_w_aw_uses_sign_extended_absolute_address();
    test_asl_w_al_uses_full_32_bit_absolute_address();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
