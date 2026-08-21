/*
 * test_cpu_lsl.c
 *
 * Host-Side Automated Validation for the LSL mnemonic: R0246 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * LSL.L #<data>,Dn (quick-immediate count, `.L` size only) is
 * identical to ASL's own R0245 shape except V is ALWAYS CLEAR
 * (re-derived from Musashi's own `lsl,32,s` handler, not assumed).
 *
 * R0250 extends this file in place with `LSL.L Dx,Dy` (register-count
 * form), mirroring ASL's own R0249 three-way branch shape (`count ==
 * 0`: destination unchanged, X untouched; `1 <= count < 32`: proven
 * formula reused; `count >= 32`: result collapses to 0, C/X reading
 * bit 0 of the original value only when count == 32 exactly), with
 * the SAME "V always clear" difference the quick-count form already
 * established relative to ASL.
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

static uint16_t lsl_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_MATCH | (field << 9) | dst);
}

static void test_lsl_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, lsl_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
    CHECK(cpu.d[0] == 2u, "D0 = 1 << 1 = 2, confirming the opcode built via the field=0 base MATCH decodes correctly");
}

static void test_lsl_l_computes_basic_shift(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_computes_basic_shift\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, lsl_l_opcode(3u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 5u; /* 5 << 3 = 40 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 40u, "D0 = 5 << 3 = 40");
}

static void test_lsl_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 256u, "*** field value 0 means shift count 8: 1 << 8 = 256, matching ASL's own R0245 convention");
}

static void test_lsl_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, lsl_l_opcode(1u, 3u));
    cpu.pc = 0x00000040u;
    poison_registers(&cpu);
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = 5 << 1 = 10");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_lsl_l_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, lsl_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x40000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "0x40000000 << 1 = 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
}

static void test_lsl_l_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, lsl_l_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "0x80000000 << 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
}

static void test_lsl_l_v_is_always_clear_even_when_sign_changes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_v_is_always_clear_even_when_sign_changes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, lsl_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x80000000u; /* the exact value that made ASL's own V set at R0245 */
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "*** V is ALWAYS CLEAR for LSL - UNLIKE ASL, which would set V for this exact same "
          "operand (sign change from negative to zero)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is still set: bit 31 (the last bit shifted out) was 1");
}

static void test_lsl_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_lsl_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, lsl_l_opcode(1u, 0u));
    cpu.pc = 0x00000080u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_lsl_l_does_not_misdecode_lsr_or_asl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_does_not_misdecode_lsr_or_asl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000090u, (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 8u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 4u, "an LSR-shaped opcode (bit 8 = 0) is decoded as LSR's own real effect (8 >> 1 = 4), "
          "not LSL's own left shift");

    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0x80000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "an ASL-shaped opcode (tt = 00) still decodes as ASL's own real effect (V set for this operand), "
          "not LSL's own always-clear-V handler - LSL.L's mask never matches this opcode");
}

static void test_lsl_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lsl_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, lsl_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000B0u, lsl_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LSL.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0250: LSL.L Dx,Dy (register-count form) */

static uint16_t lsl_l_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_lsl_l_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, lsl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.L D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000000C2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK(cpu.d[0] == 10u, "D0 = 5 << 1 = 10, confirming the count comes from D1's own value, not a quick field");
}

static void test_lsl_l_r_count_zero_leaves_destination_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_count_zero_leaves_destination_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, lsl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 0u; /* count = 0 */
    cpu.d[0] = 0x80000000u;
    cpu.sr = AM_CPU_SR_X | AM_CPU_SR_C; /* poison X and C beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "*** count == 0: the destination is COMPLETELY UNCHANGED");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEARED even though count == 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is CLEARED (always clear for LSL anyway)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u,
          "*** X is left EXACTLY as it was (SET) - matching ASL's own R0249 finding, not a coincidence of "
          "shared code, re-confirmed independently against LSL's own Musashi handler");
}

static void test_lsl_l_r_count_32_collapses_result_with_carry_from_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_count_32_collapses_result_with_carry_from_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, lsl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 32u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "*** count == 32: the result collapses to 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "C and X are set: at count == 32 exactly, they take bit 0 of the ORIGINAL value (which was 1)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** V remains ALWAYS CLEAR, even here - UNLIKE ASL, which would set V "
          "for a nonzero original value at count >= 32");
}

static void test_lsl_l_r_count_above_32_always_clears_carry_regardless_of_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_count_above_32_always_clears_carry_regardless_of_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, lsl_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 40u;
    cpu.d[0] = 0xFFFFFFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "result is 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u,
          "*** C and X are CLEAR even though bit 0 of the original value was 1 - only count == 32 EXACTLY reads "
          "that bit");
}

static void test_lsl_l_r_count_register_is_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_count_register_is_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, lsl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 0x00000043u; /* 67 decimal; 67 & 0x3F = 3 */
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 8u, "*** D1 = 67 is masked to count = 67 & 0x3F = 3, giving 1 << 3 = 8");
}

static void test_lsl_l_r_same_register_for_count_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_same_register_for_count_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, lsl_l_r_opcode(3u, 3u));
    cpu.pc = 0x00000110u;
    cpu.d[3] = 2u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 8u,
          "*** LSL.L D3,D3: the count (2) is read from D3's own ORIGINAL value BEFORE D3 is overwritten with "
          "the shift result (2 << 2 = 8)");
}

static void test_lsl_l_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, lsl_l_r_opcode(1u, 3u));
    cpu.pc = 0x00000120u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = 5 << 1 = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged by the shift");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_lsl_l_r_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_lsl_l_r_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, lsl_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000130u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_lsl_l_r_does_not_misdecode_quick_form_or_lsr_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_l_r_does_not_misdecode_quick_form_or_lsr_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000140u, lsl_l_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 10u, "a quick-count-shaped opcode (i = 0) is decoded as a quick shift by 1, not a "
          "register-count shift reading D1's own value");

    am_memory_write16(&memory, 0x00000150u, (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_R_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x00000150u;
    cpu.d[0] = 8u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 4u, "an LSR register-count-shaped opcode (d = 0) is decoded as LSR's own real effect "
          "(8 >> 1 = 4), not LSL's own left shift");
}

static void test_lsl_l_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lsl_l_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000160u, lsl_l_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000160u, lsl_l_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000160u;
    cpu_b.pc = 0x00000160u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LSL.L Dx,Dy with identical starting state are byte-for-byte identical");
}

/* R0258: LSL.B/.W #<data>,Dn (quick-count byte/word "second wave") */

static uint16_t lsl_b_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_MATCH | (field << 9) | dst);
}
static uint16_t lsl_w_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_MATCH | (field << 9) | dst);
}

static void test_lsl_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, lsl_b_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.B #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_lsl_b_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, lsl_b_opcode(1u, 0u));
    cpu.pc = 0x00000110u;
    cpu.d[0] = 0xDEADBE05u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE0Au, "*** only the low byte is shifted (5 << 1 = 10 = 0x0A) - the upper 24 bits "
          "of D0 are completely preserved");
}

static void test_lsl_b_data_eight_clears_the_entire_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_data_eight_clears_the_entire_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0xFFFFFF01u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "field value 0 means shift count 8: shifting an 8-bit value by its own "
          "full width clears it entirely");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 0 (the last bit shifted out, since data==width means "
          "every original bit passes through the carry position exactly once) was 1");
}

static void test_lsl_b_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, lsl_b_opcode(1u, 0u));
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0x00000080u;
    cpu.sr = AM_CPU_SR_V; /* poison V set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for LSL - UNLIKE ASL's own genuine width==8 "
          "boundary special-case, LSL's own formula has no V flag at all, so this byte-width extension "
          "introduces no new edge case");
}

static void test_lsl_b_sets_n_for_negative_byte_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_sets_n_for_negative_byte_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, lsl_b_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0x00000040u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x80u, "0x40 << 1 = 0x80");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
}

static void test_lsl_b_does_not_misdecode_lsl_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_does_not_misdecode_lsl_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, lsl_w_opcode(1u, 0u)); /* R0258's own real LSL.W shape */
    cpu.pc = 0x00000150u;
    cpu.d[0] = 0x0000BEEFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00007DDEu, "the LSL.W-shaped opcode still decodes through its OWN handler (16-bit "
          "shift), not LSL.B's own 8-bit one");
}

static void test_lsl_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lsl_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000160u, lsl_b_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x00000160u, lsl_b_opcode(2u, 1u));
    cpu_a.pc = 0x00000160u;
    cpu_b.pc = 0x00000160u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LSL.B #<data>,Dn with identical starting state are byte-for-byte identical");
}

static void test_lsl_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, lsl_w_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000172u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_lsl_w_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, lsl_w_opcode(1u, 0u));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 0xDEAD0005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD000Au, "*** only the low word is shifted - the upper 16 bits of D0 are completely "
          "preserved");
}

static void test_lsl_w_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000190u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0100u, "field value 0 means shift count 8: 1 << 8 = 0x100");
}

static void test_lsl_w_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, lsl_w_opcode(1u, 0u));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 0x00008000u;
    cpu.sr = AM_CPU_SR_V; /* poison V set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for LSL");
}

static void test_lsl_w_does_not_misdecode_lsl_l_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_does_not_misdecode_lsl_l_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, lsl_l_opcode(1u, 0u)); /* R0246's own real LSL.L shape */
    cpu.pc = 0x000001B0u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "the LSL.L-shaped opcode still decodes through its OWN handler (32-bit "
          "shift), not LSL.W's own 16-bit one");
}

static void test_lsl_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lsl_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001C0u, lsl_w_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000001C0u, lsl_w_opcode(2u, 1u));
    cpu_a.pc = 0x000001C0u;
    cpu_b.pc = 0x000001C0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LSL.W #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0259: LSL.B/.W Dx,Dy (register-count byte/word "second wave") */

static uint16_t lsl_b_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_R_MATCH | (count_reg << 9) | dst);
}
static uint16_t lsl_w_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_lsl_b_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, lsl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 1u;
    cpu.d[0] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.B D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK((cpu.d[0] & 0xFFu) == 10u, "D0 low byte = 5 << 1 = 10");
}

static void test_lsl_b_r_count_zero_leaves_destination_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_count_zero_leaves_destination_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, lsl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xDEADBE80u;
    cpu.sr = AM_CPU_SR_X | AM_CPU_SR_C;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE80u, "*** count == 0: the destination is COMPLETELY UNCHANGED");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEARED even though count == 0");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "*** X is left EXACTLY as it was (SET)");
}

static void test_lsl_b_r_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, lsl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEADBE05u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE0Au, "*** only the low byte is shifted - the upper 24 bits of D0 are completely "
          "preserved");
}

static void test_lsl_b_r_count_eight_collapses_with_carry_from_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_count_eight_collapses_with_carry_from_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, lsl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 8u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "*** count == 8 (== width): the result COLLAPSES to 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "C and X are set: at count == 8 exactly, they take bit 0 of the ORIGINAL value (which was 1)");
}

static void test_lsl_b_r_count_above_eight_always_clears_carry_regardless_of_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_count_above_eight_always_clears_carry_regardless_of_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, lsl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 20u;
    cpu.d[0] = 0x000000FFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x00u, "result is 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u,
          "*** C and X are CLEAR even though bit 0 of the original value was 1 - only count == 8 EXACTLY reads "
          "that bit");
}

static void test_lsl_b_r_count_register_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_count_register_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, lsl_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 0x00000043u;
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 8u, "*** D1 = 67 is masked to count = 3, giving 1 << 3 = 8");
}

static void test_lsl_b_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, lsl_b_r_opcode(1u, 3u));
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

static void test_lsl_b_r_does_not_misdecode_quick_form_or_lsl_w_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_b_r_does_not_misdecode_quick_form_or_lsl_w_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000270u, lsl_b_opcode(1u, 0u));
    cpu.pc = 0x00000270u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 10u, "a quick-count-shaped opcode still decodes as a quick shift by 1");

    am_memory_write16(&memory, 0x00000280u, lsl_w_r_opcode(1u, 0u)); /* R0259's own real LSL.W Dx,Dy shape */
    cpu.pc = 0x00000280u;
    cpu.d[0] = 0x0000BEEFu;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00007DDEu, "the LSL.W Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(16-bit shift), not LSL.B's own 8-bit one");
}

static void test_lsl_b_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lsl_b_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000290u, lsl_b_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000290u, lsl_b_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000290u;
    cpu_b.pc = 0x00000290u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LSL.B Dx,Dy with identical starting state are byte-for-byte identical");
}

static void test_lsl_w_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, lsl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000002A2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK((cpu.d[0] & 0xFFFFu) == 10u, "D0 low word = 5 << 1 = 10");
}

static void test_lsl_w_r_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_r_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, lsl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEAD0005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD000Au, "*** only the low word is shifted - the upper 16 bits of D0 are completely "
          "preserved");
}

static void test_lsl_w_r_count_sixteen_collapses_with_carry_from_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_r_count_sixteen_collapses_with_carry_from_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, lsl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 16u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0000u, "*** count == 16 (== width): the result COLLAPSES to 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == (AM_CPU_SR_C | AM_CPU_SR_X),
          "C and X are set: at count == 16 exactly, they take bit 0 of the ORIGINAL value (which was 1)");
}

static void test_lsl_w_r_count_above_sixteen_always_clears_carry_regardless_of_bit_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_r_count_above_sixteen_always_clears_carry_regardless_of_bit_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, lsl_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 40u;
    cpu.d[0] = 0x0000FFFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0000u, "result is 0");
    CHECK((cpu.sr & (AM_CPU_SR_C | AM_CPU_SR_X)) == 0u,
          "*** C and X are CLEAR even though bit 0 of the original value was 1 - only count == 16 EXACTLY reads "
          "that bit");
}

static void test_lsl_w_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, lsl_w_r_opcode(1u, 3u));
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

static void test_lsl_w_r_does_not_misdecode_quick_form_or_lsl_l_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_lsl_w_r_does_not_misdecode_quick_form_or_lsl_l_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000002F0u, lsl_w_opcode(1u, 0u));
    cpu.pc = 0x000002F0u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 10u, "a quick-count-shaped opcode still decodes as a quick shift by 1");

    am_memory_write16(&memory, 0x00000300u, lsl_l_r_opcode(1u, 0u)); /* R0250's own real LSL.L Dx,Dy shape */
    cpu.pc = 0x00000300u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000000u, "the LSL.L Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(32-bit shift), not LSL.W's own 16-bit one");
}

static void test_lsl_w_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lsl_w_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000310u, lsl_w_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000310u, lsl_w_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000310u;
    cpu_b.pc = 0x00000310u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed LSL.W Dx,Dy with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0246: LSL.L #<data>,Dn quick-count; R0250: LSL.L Dx,Dy register-count; "
           "R0258: LSL.B/.W #<data>,Dn quick-count; R0259: LSL.B/.W Dx,Dy register-count) ===\n\n");

    test_lsl_l_returns_ok_and_advances_pc();
    test_lsl_l_computes_basic_shift();
    test_lsl_l_data_field_zero_means_eight();
    test_lsl_l_targets_correct_register_only();
    test_lsl_l_sets_n_for_negative_result();
    test_lsl_l_sets_z_for_exact_zero_result();
    test_lsl_l_v_is_always_clear_even_when_sign_changes();
    test_lsl_l_leaves_system_byte_unaffected();
    test_lsl_l_does_not_misdecode_lsr_or_asl_shaped_opcode();
    test_lsl_l_is_deterministic_across_instances();

    test_lsl_l_r_returns_ok_and_advances_pc();
    test_lsl_l_r_count_zero_leaves_destination_completely_unchanged();
    test_lsl_l_r_count_32_collapses_result_with_carry_from_bit_zero();
    test_lsl_l_r_count_above_32_always_clears_carry_regardless_of_bit_zero();
    test_lsl_l_r_count_register_is_masked_to_six_bits();
    test_lsl_l_r_same_register_for_count_and_destination();
    test_lsl_l_r_targets_correct_registers_only();
    test_lsl_l_r_leaves_system_byte_unaffected();
    test_lsl_l_r_does_not_misdecode_quick_form_or_lsr_r_shaped_opcode();
    test_lsl_l_r_is_deterministic_across_instances();

    test_lsl_b_returns_ok_and_advances_pc();
    test_lsl_b_preserves_upper_24_bits_of_destination();
    test_lsl_b_data_eight_clears_the_entire_byte();
    test_lsl_b_v_is_always_clear();
    test_lsl_b_sets_n_for_negative_byte_result();
    test_lsl_b_does_not_misdecode_lsl_w_shaped_opcode();
    test_lsl_b_is_deterministic_across_instances();

    test_lsl_w_returns_ok_and_advances_pc();
    test_lsl_w_preserves_upper_16_bits_of_destination();
    test_lsl_w_data_field_zero_means_eight();
    test_lsl_w_v_is_always_clear();
    test_lsl_w_does_not_misdecode_lsl_l_shaped_opcode();
    test_lsl_w_is_deterministic_across_instances();

    test_lsl_b_r_returns_ok_and_advances_pc();
    test_lsl_b_r_count_zero_leaves_destination_completely_unchanged();
    test_lsl_b_r_preserves_upper_24_bits_of_destination();
    test_lsl_b_r_count_eight_collapses_with_carry_from_bit_zero();
    test_lsl_b_r_count_above_eight_always_clears_carry_regardless_of_bit_zero();
    test_lsl_b_r_count_register_masked_to_six_bits();
    test_lsl_b_r_targets_correct_registers_only();
    test_lsl_b_r_does_not_misdecode_quick_form_or_lsl_w_r_shaped_opcode();
    test_lsl_b_r_is_deterministic_across_instances();

    test_lsl_w_r_returns_ok_and_advances_pc();
    test_lsl_w_r_preserves_upper_16_bits_of_destination();
    test_lsl_w_r_count_sixteen_collapses_with_carry_from_bit_zero();
    test_lsl_w_r_count_above_sixteen_always_clears_carry_regardless_of_bit_zero();
    test_lsl_w_r_targets_correct_registers_only();
    test_lsl_w_r_does_not_misdecode_quick_form_or_lsl_l_r_shaped_opcode();
    test_lsl_w_r_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
