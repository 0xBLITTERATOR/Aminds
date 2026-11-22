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

/* ===================== LSL.W <ea> memory forms (R0276) ===================== */

static uint16_t lsl_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_LSL_W_AI_MATCH | reg_an); }
static uint16_t lsl_w_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_LSL_W_PI_MATCH | reg_an); }
static uint16_t lsl_w_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_LSL_W_PD_MATCH | reg_an); }
static uint16_t lsl_w_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_LSL_W_DI_MATCH | reg_an); }
static uint16_t lsl_w_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_LSL_W_IX_MATCH | reg_an); }
static uint16_t lsl_w_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_LSL_W_AW_MATCH; }
static uint16_t lsl_w_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_LSL_W_AL_MATCH; }

static void test_lsl_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, lsl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no ea extension word for (An)");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10, written back to the SAME address");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_lsl_w_ai_v_is_always_clear_even_when_sign_changes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_ai_v_is_always_clear_even_when_sign_changes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, lsl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_V;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0x0000u, "0x8000 << 1 = 0 (masked to 16 bits)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** V is ALWAYS CLEAR even though the sign changed from negative "
          "to zero, unlike ASL's own computed formula, same as the Dn-only forms (R0246)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 15 (the last bit shifted out) was 1");
}

static void test_lsl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_lsl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, lsl_w_ai_opcode(0u));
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

static void test_lsl_w_ai_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_lsl_w_ai_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, lsl_w_ai_opcode(0u));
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

static void test_lsl_w_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_lsl_w_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, lsl_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 1u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged by "
          "LSL.W (An)");
}

static void test_lsl_w_ai_does_not_misdecode_lsr_or_asl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_ai_does_not_misdecode_lsr_or_asl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_LSR_W_AI_MATCH | 0u));
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x00000160u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 4u, "an LSR-shaped opcode (direction bit = 0) is decoded as LSR's own real effect "
          "(8 >> 1 = 4), not LSL's own left shift");

    am_memory_write16(&memory, 0x00000170u, (uint16_t)(AM_CPU_OPCODE_ASL_W_AI_MATCH | 0u));
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x00000170u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_V; /* poison V: if this were misdecoded as LSL (V always clear), V would clear too */
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "an ASL-shaped opcode (type field = 00) is decoded as ASL's own real effect "
          "(5 << 1 = 10), not LSL's own type-01 form - the two adjacent type fields never collide");
}

static void test_lsl_w_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_lsl_w_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000180u, lsl_w_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000180u, lsl_w_ai_opcode(0u));
    am_memory_write16(&memory_a, 0x00000300u, 7u);
    am_memory_write16(&memory_b, 0x00000300u, 7u);
    cpu_a.pc = 0x00000180u;
    cpu_b.pc = 0x00000180u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed LSL.W (An) with identical starting state are byte-for-byte identical");
}

/* ===================== LSL.W remaining forms - one basic test each ===================== */

static void test_lsl_w_pi_shifts_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_pi_shifts_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, lsl_w_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W (A0)+ returns AM_OK");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
    CHECK(cpu.a[0] == 0x00000302u, "A0 IS postincremented by 2 (word size)");
}

static void test_lsl_w_pd_predecrements_and_shifts(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_pd_predecrements_and_shifts\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, lsl_w_pd_opcode(0u));
    am_memory_write16(&memory, 0x000002FEu, 5u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W -(A0) returns AM_OK");
    am_memory_read16(&memory, 0x000002FEu, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
    CHECK(cpu.a[0] == 0x000002FEu, "A0 IS predecremented by 2 (word size) BEFORE the read");
}

static void test_lsl_w_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, lsl_w_di_opcode(0u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 5u);
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4 - opcode + 2-byte displacement");
    am_memory_read16(&memory, 0x00000310u, &after);
    CHECK(after == 10u, "address = A0(0x300) + 16 = 0x310, mem(5) << 1 = 10");
}

static void test_lsl_w_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, lsl_w_ix_opcode(0u));
    am_memory_write16(&memory, 0x000001C2u, 0x2004u);
    am_memory_write16(&memory, 0x00000314u, 5u);
    cpu.pc = 0x000001C0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000314u, &after);
    CHECK(after == 10u, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, mem(5) << 1 = 10");
}

static void test_lsl_w_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, lsl_w_aw_opcode());
    am_memory_write16(&memory, 0x000001D2u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
}

static void test_lsl_w_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_lsl_w_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, lsl_w_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x000001E0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LSL.W ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001E6u, "pc advances by exactly 6 - opcode + 4-byte absolute address");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "mem(5) << 1 = 10");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0246: LSL.L #<data>,Dn quick-count; R0250: LSL.L Dx,Dy register-count; "
           "R0258: LSL.B/.W #<data>,Dn quick-count; R0259: LSL.B/.W Dx,Dy register-count; "
           "R0276: LSL.W <ea>) ===\n\n");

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

    test_lsl_w_ai_basic();
    test_lsl_w_ai_v_is_always_clear_even_when_sign_changes();
    test_lsl_w_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_lsl_w_ai_targets_correct_memory_only();
    test_lsl_w_ai_leaves_system_byte_unaffected();
    test_lsl_w_ai_does_not_misdecode_lsr_or_asl_shaped_opcode();
    test_lsl_w_ai_is_deterministic_across_instances();
    test_lsl_w_pi_shifts_and_postincrements();
    test_lsl_w_pd_predecrements_and_shifts();
    test_lsl_w_di_uses_an_plus_displacement();
    test_lsl_w_ix_uses_an_plus_index_plus_disp8();
    test_lsl_w_aw_uses_sign_extended_absolute_address();
    test_lsl_w_al_uses_full_32_bit_absolute_address();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
