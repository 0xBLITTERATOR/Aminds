/*
 * test_cpu_asr.c
 *
 * Host-Side Automated Validation for the ASR mnemonic: R0245 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ASR.L #<data>,Dn (quick-immediate count, `.L` size only) mirrors
 * ASL's own R0245 shape. V is ALWAYS CLEAR (arithmetic right shift
 * can never overflow, confirmed via Musashi's own `asr,32,s`
 * handler). X = C = the last bit shifted out of the bottom - bit
 * (data-1) of the ORIGINAL value. The result is computed as an
 * explicit, portable sign-extending right shift.
 *
 * R0249 extends this file in place with `ASR.L Dx,Dy` (register-count
 * form), mirroring `test_cpu_asl.c`'s own R0249 battery. `count == 0`
 * leaves the destination completely unchanged with C cleared and X
 * left UNTOUCHED. For `count >= 32`, UNLIKE ASL (whose C/X depend on
 * count == 32 EXACTLY), ASR's own C/X depend only on the ORIGINAL
 * value's sign bit, for EVERY count >= 32 alike: the result collapses
 * to `0xFFFFFFFF` (negative) or `0` (non-negative), with C/X taking
 * that same sign bit's own value.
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

static uint16_t asr_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (field << 9) | dst);
}

static void test_asr_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 8u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
}

static void test_asr_l_computes_basic_shift(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_computes_basic_shift\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, asr_l_opcode(3u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 40u; /* 40 >> 3 = 5 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 5u, "D0 = 40 >> 3 = 5 (positive value, no sign-extension needed)");
}

static void test_asr_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 256u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u, "*** field value 0 means shift count 8: 256 >> 8 = 1, matching ASL's own R0245 convention");
}

static void test_asr_l_sign_extends_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_sign_extends_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x80000000u; /* the most negative 32-bit value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xC0000000u,
          "*** SIGN-EXTENSION: 0x80000000 >> 1 = 0xC0000000 - the vacated top bit is filled with the "
          "ORIGINAL sign bit (1), not zero");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the sign-extended result is still negative");
}

static void test_asr_l_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x80000001u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "*** V is ALWAYS CLEAR for ASR - arithmetic right shift can never overflow, unlike ASL");
}

static void test_asr_l_sets_carry_from_last_bit_shifted_out(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_sets_carry_from_last_bit_shifted_out\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x80000001u; /* bit 0 is set - the last bit shifted out for a 1-bit shift */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 0 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
}

static void test_asr_l_clears_carry_when_shifted_out_bit_is_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_clears_carry_when_shifted_out_bit_is_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x80000000u; /* bit 0 is clear */
    cpu.sr = (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X); /* poison C/X beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: bit 0 was 0");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X mirrors C");
}

static void test_asr_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, asr_l_opcode(1u, 3u));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);
    cpu.d[3] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 5u, "D3 = 10 >> 1 = 5");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asr_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asr_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 8u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_asr_l_does_not_misdecode_asl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_does_not_misdecode_asl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 8u, "an ASL-shaped opcode (bit 8 = 1) is decoded as ASL's own real effect (4 << 1 = 8), "
          "not ASR's own right shift - ASR.L's mask never matches this opcode");
}

static void test_asr_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, asr_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000B0u, asr_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[1] = 28u;
    cpu_b.d[1] = 28u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASR.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0249: ASR.L Dx,Dy (register-count form) */

static uint16_t asr_l_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_asr_l_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, asr_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 8u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.L D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000000C2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK(cpu.d[0] == 4u, "D0 = 8 >> 1 = 4, confirming the count comes from D1's own value, not a quick field");
}

static void test_asr_l_r_count_zero_leaves_destination_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_count_zero_leaves_destination_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, asr_l_r_opcode(1u, 0u));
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
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is CLEARED even though count == 0 (it is always clear for ASR anyway)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u,
          "*** X is left EXACTLY as it was (SET) - the ONLY case in the whole Shift/Rotate family where a Shift "
          "instruction does not set X = C together");
}

static void test_asr_l_r_count_32_or_more_collapses_to_all_ones_for_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_count_32_or_more_collapses_to_all_ones_for_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, asr_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 32u;
    cpu.d[0] = 0x80000001u; /* negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xFFFFFFFFu,
          "*** count >= 32, original value NEGATIVE: the sign bit propagates all the way through, giving "
          "0xFFFFFFFF - a range the quick-count form's own 1-8 field can never reach");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X), "C and X both take the sign bit's own value (1)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set (result is all-ones, negative)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V remains always clear");
}

static void test_asr_l_r_count_32_or_more_collapses_to_zero_for_nonnegative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_count_32_or_more_collapses_to_zero_for_nonnegative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, asr_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 32u;
    cpu.d[0] = 0x7FFFFFFFu; /* non-negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u,
          "*** count >= 32, original value NON-NEGATIVE: the result collapses to 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u, "C and X both take the sign bit's own value (0)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set (result is 0)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V remains always clear");
}

static void test_asr_l_r_c_and_x_depend_only_on_sign_for_every_count_above_32_alike(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_c_and_x_depend_only_on_sign_for_every_count_above_32_alike\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, asr_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 40u; /* count > 32, UNLIKE ASL this is NOT special-cased differently from count == 32 */
    cpu.d[0] = 0x80000000u; /* negative, bit 0 is 0 - proves C/X do NOT read bit 0 the way ASL's own count == 32 does */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xFFFFFFFFu, "result collapses to all-ones (sign propagated)");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "*** C and X are SET even though count (40) is not exactly 32 and bit 0 of the original value was 0 - "
          "UNLIKE ASL, ASR's own C/X for count >= 32 depend ONLY on the sign bit, for every count alike");
}

static void test_asr_l_r_count_register_is_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_count_register_is_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, asr_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0x00000043u; /* 67 decimal; 67 & 0x3F = 3 */
    cpu.d[0] = 8u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u,
          "*** D1 = 67 is masked to count = 67 & 0x3F = 3, giving 8 >> 3 = 1 - proving the count register's own "
          "full 32-bit value is masked down to its low 6 bits, not used directly or masked to a narrower width");
}

static void test_asr_l_r_same_register_for_count_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_same_register_for_count_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, asr_l_r_opcode(3u, 3u));
    cpu.pc = 0x00000120u;
    cpu.d[3] = 0x80000002u; /* count = 2 (low 6 bits), value = 0x80000002 (negative) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0xE0000000u,
          "*** ASR.L D3,D3: the count (2) is read from D3's own ORIGINAL value BEFORE D3 is overwritten with the "
          "shift result (sign-extended 0x80000002 >> 2 = 0xE0000000) - proves the handler reads all inputs "
          "before writing any output");
}

static void test_asr_l_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, asr_l_r_opcode(1u, 3u));
    cpu.pc = 0x00000130u;
    poison_registers(&cpu);
    cpu.d[1] = 1u; /* count register: overridden to a valid small count */
    cpu.d[3] = 10u; /* destination register */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 5u, "D3 = 10 >> 1 = 5");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged by the shift");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asr_l_r_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asr_l_r_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, asr_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[1] = 1u;
    cpu.d[0] = 8u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_asr_l_r_does_not_misdecode_quick_form_or_asl_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_r_does_not_misdecode_quick_form_or_asl_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* the quick-count form's own real opcode (i = 0) must still decode as a quick shift, not read D1 as a count */
    am_memory_write16(&memory, 0x00000150u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000150u;
    cpu.d[0] = 8u;
    cpu.d[1] = 63u; /* if this were misread as a register-count opcode, the count would be 63, not 1 */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 4u, "a quick-count-shaped opcode (i = 0) is decoded as a quick shift by 1, not a "
          "register-count shift reading D1's own value - ASR.L Dn,Dn's own mask never matches this opcode");

    /* an ASL register-count-shaped opcode (d = 1) must decode as ASL, not ASR */
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_R_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x00000160u;
    cpu.d[0] = 4u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 8u, "an ASL register-count-shaped opcode (d = 1) is decoded as ASL's own real effect "
          "(4 << 1 = 8), not ASR's own right shift");
}

static void test_asr_l_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_l_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, asr_l_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000170u, asr_l_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 28u;
    cpu_b.d[2] = 28u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASR.L Dx,Dy with identical starting state are byte-for-byte identical");
}

/* R0258: ASR.B/.W #<data>,Dn (quick-count byte/word "second wave") */

static uint16_t asr_b_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_MATCH | (field << 9) | dst);
}
static uint16_t asr_w_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_MATCH | (field << 9) | dst);
}

static void test_asr_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, asr_b_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[0] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.B #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_asr_b_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, asr_b_opcode(1u, 0u));
    cpu.pc = 0x00000110u;
    cpu.d[0] = 0xDEADBE08u; /* low byte 0x08 = 8 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE04u, "*** only the low byte is shifted (8 >> 1 = 4) - the upper 24 bits of D0 "
          "are completely preserved");
}

static void test_asr_b_sign_extends_within_the_byte_at_full_width(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_sign_extends_within_the_byte_at_full_width\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0xFFFFFF80u; /* negative byte 0x80 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0xFFu, "*** field value 0 means shift count 8 - at width == data == 8, ASR's "
          "own sign-fill formula (unlike ASL's own V-flag formula) needs no special-casing: shifting a "
          "negative byte by its own full width correctly fills it entirely with 1s (0xFF)");
    CHECK((cpu.d[0] & 0xFFFFFF00u) == 0xFFFFFF00u, "the upper 24 bits are unaffected");
}

static void test_asr_b_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, asr_b_opcode(1u, 0u));
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0x00000080u;
    cpu.sr = AM_CPU_SR_V; /* poison V set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ASR - an arithmetic right shift can never "
          "overflow");
}

static void test_asr_b_sets_c_and_x_from_last_bit_shifted_out(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_sets_c_and_x_from_last_bit_shifted_out\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, asr_b_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0x00000003u; /* bit 0 = 1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 0 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
}

static void test_asr_b_does_not_misdecode_asr_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_does_not_misdecode_asr_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, asr_w_opcode(1u, 0u)); /* R0258's own real ASR.W shape */
    cpu.pc = 0x00000150u;
    cpu.d[0] = 0x0000FF00u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0000FF80u, "the ASR.W-shaped opcode still decodes through its OWN handler (16-bit "
          "arithmetic shift, sign-extended: 0xFF00 >> 1 = 0xFF80), not ASR.B's own 8-bit one");
}

static void test_asr_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000160u, asr_b_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x00000160u, asr_b_opcode(2u, 1u));
    cpu_a.pc = 0x00000160u;
    cpu_b.pc = 0x00000160u;
    cpu_a.d[1] = 9u;
    cpu_b.d[1] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASR.B #<data>,Dn with identical starting state are byte-for-byte identical");
}

static void test_asr_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, asr_w_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000172u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_asr_w_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, asr_w_opcode(1u, 0u));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 0xDEAD0008u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0004u, "*** only the low word is shifted (8 >> 1 = 4) - the upper 16 bits of D0 "
          "are completely preserved");
}

static void test_asr_w_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000190u;
    cpu.d[0] = 0x00008000u; /* negative word */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0xFF80u, "field value 0 means shift count 8: 0x8000 >> 8 sign-extended = "
          "0xFF80 - width (16) comfortably exceeds quick-count's own max data (8), so this is an ordinary "
          "case, not a boundary");
}

static void test_asr_w_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, asr_w_opcode(1u, 0u));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 0x00008000u;
    cpu.sr = AM_CPU_SR_V; /* poison V set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ASR");
}

static void test_asr_w_does_not_misdecode_asr_l_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_does_not_misdecode_asr_l_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, asr_l_opcode(1u, 0u)); /* R0245's own real ASR.L shape */
    cpu.pc = 0x000001B0u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xC0000000u, "the ASR.L-shaped opcode still decodes through its OWN handler (32-bit "
          "shift), not ASR.W's own 16-bit one");
}

static void test_asr_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001C0u, asr_w_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000001C0u, asr_w_opcode(2u, 1u));
    cpu_a.pc = 0x000001C0u;
    cpu_b.pc = 0x000001C0u;
    cpu_a.d[1] = 9u;
    cpu_b.d[1] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASR.W #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0259: ASR.B/.W Dx,Dy (register-count byte/word "second wave") */

static uint16_t asr_b_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_R_MATCH | (count_reg << 9) | dst);
}
static uint16_t asr_w_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_asr_b_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 1u;
    cpu.d[0] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.B D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK((cpu.d[0] & 0xFFu) == 1u, "D0 low byte = 2 >> 1 = 1");
}

static void test_asr_b_r_count_zero_leaves_destination_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_count_zero_leaves_destination_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xDEADBE80u;
    cpu.sr = AM_CPU_SR_X | AM_CPU_SR_C;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE80u, "*** count == 0: the destination is COMPLETELY UNCHANGED");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEARED even though count == 0");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "*** X is left EXACTLY as it was (SET)");
}

static void test_asr_b_r_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEADBE08u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE04u, "*** only the low byte is shifted - the upper 24 bits of D0 are completely "
          "preserved");
}

static void test_asr_b_r_count_at_width_and_beyond_agree_when_negative(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_count_at_width_and_beyond_agree_when_negative\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000230u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 8u; /* count == width */
    cpu.d[0] = 0x00000080u; /* negative byte */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0xFFu, "count == 8 (== width): sign-fills to 0xFF");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X), "C and X are SET (sign was negative)");

    am_memory_write16(&memory, 0x00000240u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 30u; /* count >> width */
    cpu.d[0] = 0x00000080u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0xFFu, "*** count == 30 (far beyond width) gives the IDENTICAL result to "
          "count == 8 - UNLIKE ASL/LSL/LSR, ASR's own collapse branch is NOT gated on count == width exactly");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "*** C and X are STILL SET at count == 30 - unconditional on the original sign alone, not on the "
          "exact count, confirmed against Musashi's own asr,8,r,. handler");
}

static void test_asr_b_r_count_at_width_and_beyond_agree_when_positive(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_count_at_width_and_beyond_agree_when_positive\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000250u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 8u;
    cpu.d[0] = 0x0000007Fu; /* positive byte */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "count == 8 (== width): zero-fills to 0x00");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u, "C and X are CLEAR (sign was positive)");

    am_memory_write16(&memory, 0x00000260u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000260u;
    cpu.d[1] = 30u;
    cpu.d[0] = 0x0000007Fu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "count == 30 gives the same result as count == 8");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u, "C and X remain CLEAR at count == 30 too");
}

static void test_asr_b_r_count_register_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_count_register_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, asr_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000270u;
    cpu.d[1] = 0x00000043u; /* 67 & 0x3F = 3 */
    cpu.d[0] = 0x00000008u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 1u, "*** D1 = 67 is masked to count = 3, giving 8 >> 3 = 1");
}

static void test_asr_b_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, asr_b_r_opcode(1u, 3u));
    cpu.pc = 0x00000280u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 5u, "D3 low byte = 10 >> 1 = 5");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asr_b_r_does_not_misdecode_quick_form_or_asr_w_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_b_r_does_not_misdecode_quick_form_or_asr_w_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000290u, asr_b_opcode(1u, 0u));
    cpu.pc = 0x00000290u;
    cpu.d[0] = 8u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 4u, "a quick-count-shaped opcode still decodes as a quick shift by 1");

    am_memory_write16(&memory, 0x000002A0u, asr_w_r_opcode(1u, 0u)); /* R0259's own real ASR.W Dx,Dy shape */
    cpu.pc = 0x000002A0u;
    cpu.d[0] = 0x0000FF00u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x0000FF80u, "the ASR.W Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(16-bit sign-extending shift), not ASR.B's own 8-bit one");
}

static void test_asr_b_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_b_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000002B0u, asr_b_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x000002B0u, asr_b_r_opcode(1u, 2u));
    cpu_a.pc = 0x000002B0u;
    cpu_b.pc = 0x000002B0u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 9u;
    cpu_b.d[2] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASR.B Dx,Dy with identical starting state are byte-for-byte identical");
}

static void test_asr_w_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, asr_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000002C2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK((cpu.d[0] & 0xFFFFu) == 1u, "D0 low word = 2 >> 1 = 1");
}

static void test_asr_w_r_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_r_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, asr_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEAD0008u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0004u, "*** only the low word is shifted - the upper 16 bits of D0 are completely "
          "preserved");
}

static void test_asr_w_r_count_at_width_and_beyond_agree_when_negative(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_r_count_at_width_and_beyond_agree_when_negative\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000002E0u, asr_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002E0u;
    cpu.d[1] = 16u; /* count == width for .W */
    cpu.d[0] = 0x00008000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 0xFFFFu, "count == 16 (== width): sign-fills to 0xFFFF");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X), "C and X are SET");

    am_memory_write16(&memory, 0x000002F0u, asr_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002F0u;
    cpu.d[1] = 50u;
    cpu.d[0] = 0x00008000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 0xFFFFu, "*** count == 50 gives the IDENTICAL result to count == 16");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X), "C and X are STILL SET at count == 50");
}

static void test_asr_w_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, asr_w_r_opcode(1u, 3u));
    cpu.pc = 0x00000300u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFFFu) == 5u, "D3 low word = 10 >> 1 = 5");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asr_w_r_does_not_misdecode_quick_form_or_asr_l_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_r_does_not_misdecode_quick_form_or_asr_l_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000310u, asr_w_opcode(1u, 0u));
    cpu.pc = 0x00000310u;
    cpu.d[0] = 8u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 4u, "a quick-count-shaped opcode still decodes as a quick shift by 1");

    am_memory_write16(&memory, 0x00000320u, asr_l_r_opcode(1u, 0u)); /* R0249's own real ASR.L Dx,Dy shape */
    cpu.pc = 0x00000320u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0xC0000000u, "the ASR.L Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(32-bit shift), not ASR.W's own 16-bit one");
}

static void test_asr_w_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_w_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000330u, asr_w_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000330u, asr_w_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000330u;
    cpu_b.pc = 0x00000330u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 9u;
    cpu_b.d[2] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASR.W Dx,Dy with identical starting state are byte-for-byte identical");
}

/* ===================== ASR.W <ea> memory forms (R0275) ===================== */

static uint16_t asr_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASR_W_AI_MATCH | reg_an); }
static uint16_t asr_w_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASR_W_PI_MATCH | reg_an); }
static uint16_t asr_w_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASR_W_PD_MATCH | reg_an); }
static uint16_t asr_w_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASR_W_DI_MATCH | reg_an); }
static uint16_t asr_w_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ASR_W_IX_MATCH | reg_an); }
static uint16_t asr_w_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ASR_W_AW_MATCH; }
static uint16_t asr_w_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ASR_W_AL_MATCH; }

static void test_asr_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, asr_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no ea extension word for (An)");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 4u, "mem(8) >> 1 = 4, written back to the SAME address");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_asr_w_ai_sign_extends_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_ai_sign_extends_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, asr_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0xC000u, "*** 0x8000 >> 1 sign-extends to 0xC000, same as the Dn-only forms (R0245)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the result is still negative");
}

static void test_asr_w_ai_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_w_ai_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, asr_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_V;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** V is ALWAYS CLEAR - arithmetic right shift can never overflow, "
          "same as the Dn-only forms (R0245)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: bit 0 (the last bit shifted out) was 0");
}

static void test_asr_w_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_asr_w_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, asr_w_ai_opcode(0u));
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

static void test_asr_w_ai_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_asr_w_ai_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, asr_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 8u);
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

static void test_asr_w_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asr_w_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, asr_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged by "
          "ASR.W (An)");
}

static void test_asr_w_ai_does_not_misdecode_asl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_ai_does_not_misdecode_asl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_ASL_W_AI_MATCH | 0u));
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x00000160u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "an ASL-shaped opcode (direction bit = 1) is decoded as ASL's own real effect "
          "(5 << 1 = 10), not ASR's own right shift - the two adjacent direction bits never collide");
}

static void test_asr_w_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_w_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, asr_w_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000170u, asr_w_ai_opcode(0u));
    am_memory_write16(&memory_a, 0x00000300u, 8u);
    am_memory_write16(&memory_b, 0x00000300u, 8u);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed ASR.W (An) with identical starting state are byte-for-byte identical");
}

/* ===================== ASR.W remaining forms - one basic test each ===================== */

static void test_asr_w_pi_shifts_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_pi_shifts_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, asr_w_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W (A0)+ returns AM_OK");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 4u, "mem(8) >> 1 = 4");
    CHECK(cpu.a[0] == 0x00000302u, "A0 IS postincremented by 2 (word size)");
}

static void test_asr_w_pd_predecrements_and_shifts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_pd_predecrements_and_shifts\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, asr_w_pd_opcode(0u));
    am_memory_write16(&memory, 0x000002FEu, 8u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W -(A0) returns AM_OK");
    am_memory_read16(&memory, 0x000002FEu, &after);
    CHECK(after == 4u, "mem(8) >> 1 = 4");
    CHECK(cpu.a[0] == 0x000002FEu, "A0 IS predecremented by 2 (word size) BEFORE the read");
}

static void test_asr_w_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, asr_w_di_opcode(0u));
    am_memory_write16(&memory, 0x000001A2u, 0x0010u); /* ea displacement: right after the opcode word */
    am_memory_write16(&memory, 0x00000310u, 8u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001A4u, "pc advances by exactly 4 - opcode + 2-byte displacement");
    am_memory_read16(&memory, 0x00000310u, &after);
    CHECK(after == 4u, "address = A0(0x300) + 16 = 0x310, mem(8) >> 1 = 4");
}

static void test_asr_w_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, asr_w_ix_opcode(0u));
    am_memory_write16(&memory, 0x000001B2u, 0x2004u);
    am_memory_write16(&memory, 0x00000314u, 8u);
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000314u, &after);
    CHECK(after == 4u, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, mem(8) >> 1 = 4");
}

static void test_asr_w_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, asr_w_aw_opcode());
    am_memory_write16(&memory, 0x000001C2u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x000001C0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 4u, "mem(8) >> 1 = 4");
}

static void test_asr_w_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_asr_w_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, asr_w_al_opcode());
    am_memory_write32(&memory, 0x000001D2u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.W ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001D6u, "pc advances by exactly 6 - opcode + 4-byte absolute address");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 4u, "mem(8) >> 1 = 4");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0245: ASR.L #<data>,Dn quick-count; R0249: ASR.L Dx,Dy register-count; "
           "R0258: ASR.B/.W #<data>,Dn quick-count; R0259: ASR.B/.W Dx,Dy register-count; "
           "R0275: ASR.W <ea>) ===\n\n");

    test_asr_l_returns_ok_and_advances_pc();
    test_asr_l_computes_basic_shift();
    test_asr_l_data_field_zero_means_eight();
    test_asr_l_sign_extends_negative_value();
    test_asr_l_v_is_always_clear();
    test_asr_l_sets_carry_from_last_bit_shifted_out();
    test_asr_l_clears_carry_when_shifted_out_bit_is_zero();
    test_asr_l_targets_correct_register_only();
    test_asr_l_leaves_system_byte_unaffected();
    test_asr_l_does_not_misdecode_asl_shaped_opcode();
    test_asr_l_is_deterministic_across_instances();

    test_asr_l_r_returns_ok_and_advances_pc();
    test_asr_l_r_count_zero_leaves_destination_completely_unchanged();
    test_asr_l_r_count_32_or_more_collapses_to_all_ones_for_negative_value();
    test_asr_l_r_count_32_or_more_collapses_to_zero_for_nonnegative_value();
    test_asr_l_r_c_and_x_depend_only_on_sign_for_every_count_above_32_alike();
    test_asr_l_r_count_register_is_masked_to_six_bits();
    test_asr_l_r_same_register_for_count_and_destination();
    test_asr_l_r_targets_correct_registers_only();
    test_asr_l_r_leaves_system_byte_unaffected();
    test_asr_l_r_does_not_misdecode_quick_form_or_asl_r_shaped_opcode();
    test_asr_l_r_is_deterministic_across_instances();

    test_asr_b_returns_ok_and_advances_pc();
    test_asr_b_preserves_upper_24_bits_of_destination();
    test_asr_b_sign_extends_within_the_byte_at_full_width();
    test_asr_b_v_is_always_clear();
    test_asr_b_sets_c_and_x_from_last_bit_shifted_out();
    test_asr_b_does_not_misdecode_asr_w_shaped_opcode();
    test_asr_b_is_deterministic_across_instances();

    test_asr_w_returns_ok_and_advances_pc();
    test_asr_w_preserves_upper_16_bits_of_destination();
    test_asr_w_data_field_zero_means_eight();
    test_asr_w_v_is_always_clear();
    test_asr_w_does_not_misdecode_asr_l_shaped_opcode();
    test_asr_w_is_deterministic_across_instances();

    test_asr_b_r_returns_ok_and_advances_pc();
    test_asr_b_r_count_zero_leaves_destination_completely_unchanged();
    test_asr_b_r_preserves_upper_24_bits_of_destination();
    test_asr_b_r_count_at_width_and_beyond_agree_when_negative();
    test_asr_b_r_count_at_width_and_beyond_agree_when_positive();
    test_asr_b_r_count_register_masked_to_six_bits();
    test_asr_b_r_targets_correct_registers_only();
    test_asr_b_r_does_not_misdecode_quick_form_or_asr_w_r_shaped_opcode();
    test_asr_b_r_is_deterministic_across_instances();

    test_asr_w_r_returns_ok_and_advances_pc();
    test_asr_w_r_preserves_upper_16_bits_of_destination();
    test_asr_w_r_count_at_width_and_beyond_agree_when_negative();
    test_asr_w_r_targets_correct_registers_only();
    test_asr_w_r_does_not_misdecode_quick_form_or_asr_l_r_shaped_opcode();
    test_asr_w_r_is_deterministic_across_instances();

    test_asr_w_ai_basic();
    test_asr_w_ai_sign_extends_negative_value();
    test_asr_w_ai_v_is_always_clear();
    test_asr_w_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_asr_w_ai_targets_correct_memory_only();
    test_asr_w_ai_leaves_system_byte_unaffected();
    test_asr_w_ai_does_not_misdecode_asl_shaped_opcode();
    test_asr_w_ai_is_deterministic_across_instances();
    test_asr_w_pi_shifts_and_postincrements();
    test_asr_w_pd_predecrements_and_shifts();
    test_asr_w_di_uses_an_plus_displacement();
    test_asr_w_ix_uses_an_plus_index_plus_disp8();
    test_asr_w_aw_uses_sign_extended_absolute_address();
    test_asr_w_al_uses_full_32_bit_absolute_address();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
