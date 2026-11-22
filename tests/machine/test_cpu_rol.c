/*
 * test_cpu_rol.c
 *
 * Host-Side Automated Validation for the ROL mnemonic: R0247 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ROL.L #<data>,Dn (quick-immediate count, `.L` size only) reuses
 * ASL/LSL's own table shape (`tt = 11`). Re-derived from Musashi's
 * own `rol,32,s` handler. X is NOT TOUCHED AT ALL - a genuinely new
 * fact for this project: every Shift instruction (ASL/ASR/LSL/LSR)
 * sets X = C together, but Rotate only ever affects C.
 *
 * R0251 extends this file in place with `ROL.L Dx,Dy` (register-count
 * form). GENUINELY DIFFERENT architecture from ASL/ASR/LSL/LSR's own
 * register-count form: only a TWO-way branch exists (`orig_shift ==
 * 0`: true no-op, C cleared; any other `orig_shift`: rotate by
 * `orig_shift & 0x1F`, since Rotate's own periodicity makes a full
 * multiple of 32 a value no-op). A subtle third state hides inside
 * the second branch: `orig_shift == 32` EXACTLY also produces a value
 * no-op, but C is FRESHLY RECOMPUTED there (from a single bit of the
 * ORIGINAL value), unlike `orig_shift == 0`'s own unconditional clear
 * - two inputs producing the IDENTICAL destination value can produce
 * DIFFERENT C outcomes. X remains untouched in both branches, matching
 * the quick-count form's own R0247 finding.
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

static uint16_t rol_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (field << 9) | dst);
}

static void test_rol_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, rol_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
    CHECK(cpu.d[0] == 2u, "D0 = rotate_left(1, 1) = 2, confirming the opcode built via the field=0 base MATCH "
          "decodes correctly");
}

static void test_rol_l_wraps_the_top_bit_around_to_the_bottom(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_wraps_the_top_bit_around_to_the_bottom\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, rol_l_opcode(1u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000001u,
          "*** ROTATION: bit 31 (1) wraps around to bit 0, giving 1 - UNLIKE ASL, which would "
          "shift this bit out and lose it entirely");
}

static void test_rol_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 0x000000FFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0000FF00u,
          "*** field value 0 means shift count 8: rotate_left(0xFF, 8) = 0xFF00, matching ASL's own R0245 convention");
}

static void test_rol_l_x_is_never_touched_regardless_of_carry(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t x_before;

    printf("test_rol_l_x_is_never_touched_regardless_of_carry\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, rol_l_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x80000000u; /* this rotation DOES set C */
    cpu.sr = 0u; /* X starts CLEAR */
    x_before = (uint16_t)(cpu.sr & AM_CPU_SR_X);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this rotation (bit 31 rotated out was 1)");
    CHECK((cpu.sr & AM_CPU_SR_X) == x_before,
          "*** X remains EXACTLY as it was before (clear) even though C was just set - "
          "UNLIKE every Shift instruction (ASL/ASR/LSL/LSR), Rotate never touches X at all");
}

static void test_rol_l_x_stays_set_when_it_was_set_beforehand(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_x_stays_set_when_it_was_set_beforehand\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, rol_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x00000001u; /* this rotation does NOT set C */
    cpu.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear this time (bit 31 rotated out was 0)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u,
          "*** X remains SET, even though C is now clear - X is completely independent of this "
          "instruction's own C computation");
}

static void test_rol_l_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, rol_l_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROL");
}

static void test_rol_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, rol_l_opcode(1u, 3u));
    cpu.pc = 0x00000070u;
    poison_registers(&cpu);
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = rotate_left(5, 1) = 10");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_rol_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_rol_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, rol_l_opcode(1u, 0u));
    cpu.pc = 0x00000080u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_rol_l_does_not_misdecode_ror_or_asl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_does_not_misdecode_ror_or_asl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000090u, (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 0x00000002u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "an ROR-shaped opcode (bit 8 = 0) is decoded as ROR's own real effect, "
          "not ROL's own left rotation");

    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0x80000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000000u, "an ASL-shaped opcode (tt = 00) still decodes as ASL's own real effect "
          "(the top bit is LOST, not rotated), not ROL's own handler - ROL.L's mask never matches this opcode");
}

static void test_rol_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rol_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, rol_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000B0u, rol_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROL.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0251: ROL.L Dx,Dy (register-count form) */

static uint16_t rol_l_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_rol_l_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, rol_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.L D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000000C2u, "pc advances by exactly 2 - no extension word for the register-count form");
    CHECK(cpu.d[0] == 2u, "D0 = rotate_left(1, 1) = 2, confirming the count comes from D1's own value");
}

static void test_rol_l_r_orig_shift_zero_vs_32_diverge_in_c_despite_identical_destination_value(void)
{
    am_cpu_t cpu_zero = {0};
    am_cpu_t cpu_32 = {0};
    am_memory_t memory_zero = {0};
    am_memory_t memory_32 = {0};

    printf("test_rol_l_r_orig_shift_zero_vs_32_diverge_in_c_despite_identical_destination_value\n");
    am_cpu_init(&cpu_zero);
    am_memory_init(&memory_zero);
    am_memory_write16(&memory_zero, 0x000000D0u, rol_l_r_opcode(1u, 0u));
    cpu_zero.pc = 0x000000D0u;
    cpu_zero.d[1] = 0u; /* orig_shift = 0: a TRUE no-op */
    cpu_zero.d[0] = 1u;
    cpu_zero.sr = AM_CPU_SR_C; /* poison C beforehand */

    am_cpu_execute_instruction(&cpu_zero, &memory_zero);

    CHECK(cpu_zero.d[0] == 1u, "orig_shift == 0: the destination is unchanged");
    CHECK((cpu_zero.sr & AM_CPU_SR_C) == 0u, "orig_shift == 0: C is unconditionally CLEARED");

    am_cpu_init(&cpu_32);
    am_memory_init(&memory_32);
    am_memory_write16(&memory_32, 0x000000E0u, rol_l_r_opcode(1u, 0u));
    cpu_32.pc = 0x000000E0u;
    cpu_32.d[1] = 32u; /* orig_shift = 32: also a VALUE no-op, but NOT the same case */
    cpu_32.d[0] = 1u; /* the SAME destination value as the orig_shift == 0 case above */

    am_cpu_execute_instruction(&cpu_32, &memory_32);

    CHECK(cpu_32.d[0] == 1u, "*** orig_shift == 32: the destination is ALSO unchanged - IDENTICAL to the "
          "orig_shift == 0 case's own resulting value");
    CHECK((cpu_32.sr & AM_CPU_SR_C) != 0u,
          "*** yet C is SET here (bit 0 of the original value, which is 1) - proving orig_shift == 0 and "
          "orig_shift == 32 are genuinely DIFFERENT cases that merely happen to produce the same destination "
          "value, not the same case reached two ways");
}

static void test_rol_l_r_wraps_around_for_effective_shift_in_1_31(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_r_wraps_around_for_effective_shift_in_1_31\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, rol_l_r_opcode(1u, 0u));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 8u, "D0 = rotate_left(1, 3) = 8");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: bit 29 (the bit rotated out for a 3-bit rotation) was 0");
}

static void test_rol_l_r_count_register_masked_and_then_reduced_modulo_32(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_r_count_register_masked_and_then_reduced_modulo_32\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, rol_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 100u; /* 100 & 0x3F = 36 (outer mask), then 36 & 0x1F = 4 (periodicity reduction) */
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 16u,
          "*** D1 = 100 is masked to orig_shift = 100 & 0x3F = 36, then reduced to effective_shift = 36 & 0x1F "
          "= 4, giving rotate_left(1, 4) = 16 - both maskings demonstrated together");
}

static void test_rol_l_r_x_is_never_touched_in_either_branch(void)
{
    am_cpu_t cpu_c_set = {0};
    am_cpu_t cpu_c_clear = {0};
    am_memory_t memory_c_set = {0};
    am_memory_t memory_c_clear = {0};

    printf("test_rol_l_r_x_is_never_touched_in_either_branch\n");
    am_cpu_init(&cpu_c_set);
    am_memory_init(&memory_c_set);
    am_memory_write16(&memory_c_set, 0x00000110u, rol_l_r_opcode(1u, 0u));
    cpu_c_set.pc = 0x00000110u;
    cpu_c_set.d[1] = 1u;
    cpu_c_set.d[0] = 0x80000000u; /* this rotation DOES set C */
    cpu_c_set.sr = 0u; /* X starts CLEAR */

    am_cpu_execute_instruction(&cpu_c_set, &memory_c_set);

    CHECK((cpu_c_set.sr & AM_CPU_SR_C) != 0u, "C IS set by this rotation");
    CHECK((cpu_c_set.sr & AM_CPU_SR_X) == 0u, "*** X remains CLEAR even though C was just set");

    am_cpu_init(&cpu_c_clear);
    am_memory_init(&memory_c_clear);
    am_memory_write16(&memory_c_clear, 0x00000120u, rol_l_r_opcode(1u, 0u));
    cpu_c_clear.pc = 0x00000120u;
    cpu_c_clear.d[1] = 1u;
    cpu_c_clear.d[0] = 0x00000001u; /* this rotation does NOT set C */
    cpu_c_clear.sr = AM_CPU_SR_X; /* X starts SET */

    am_cpu_execute_instruction(&cpu_c_clear, &memory_c_clear);

    CHECK((cpu_c_clear.sr & AM_CPU_SR_C) == 0u, "C is clear this time");
    CHECK((cpu_c_clear.sr & AM_CPU_SR_X) != 0u, "*** X remains SET, even though C is now clear");
}

static void test_rol_l_r_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_r_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, rol_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000130u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x80000000u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROL's register-count form too");
}

static void test_rol_l_r_same_register_for_count_and_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_r_same_register_for_count_and_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, rol_l_r_opcode(3u, 3u));
    cpu.pc = 0x00000140u;
    cpu.d[3] = 3u; /* serves as BOTH the count (3) and the value being rotated (3) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 24u,
          "*** ROL.L D3,D3: the count (3) is read from D3's own ORIGINAL value BEFORE D3 is overwritten with "
          "the rotation result (rotate_left(3, 3) = 24)");
}

static void test_rol_l_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, rol_l_r_opcode(1u, 3u));
    cpu.pc = 0x00000150u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = rotate_left(5, 1) = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged by the rotation");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_rol_l_r_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_rol_l_r_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, rol_l_r_opcode(1u, 0u));
    cpu.pc = 0x00000160u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_rol_l_r_does_not_misdecode_quick_form_or_ror_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_l_r_does_not_misdecode_quick_form_or_ror_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000170u, rol_l_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 1u;
    cpu.d[1] = 63u; /* if this were misread as a register-count opcode, orig_shift would be 63, not 1 */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 2u, "a quick-count-shaped opcode (i = 0) is decoded as a quick rotate by 1, not a "
          "register-count rotate reading D1's own value");

    am_memory_write16(&memory, 0x00000180u, (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_R_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 0x00000002u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "a ROR register-count-shaped opcode (d = 0) is decoded as ROR's own real "
          "effect, not ROL's own left rotation");
}

static void test_rol_l_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rol_l_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000190u, rol_l_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000190u, rol_l_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000190u;
    cpu_b.pc = 0x00000190u;
    cpu_a.d[1] = 5u;
    cpu_b.d[1] = 5u;
    cpu_a.d[2] = 7u;
    cpu_b.d[2] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROL.L Dx,Dy with identical starting state are byte-for-byte identical");
}

/* R0258: ROL.B/.W #<data>,Dn (quick-count byte/word "second wave") */

static uint16_t rol_b_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_MATCH | (field << 9) | dst);
}
static uint16_t rol_w_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_MATCH | (field << 9) | dst);
}

static void test_rol_b_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, rol_b_opcode(1u, 0u));
    cpu.pc = 0x00000100u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.B #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_rol_b_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, rol_b_opcode(1u, 0u));
    cpu.pc = 0x00000110u;
    cpu.d[0] = 0xDEADBE80u; /* low byte 0x80 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE01u, "*** only the low byte rotates (0x80 rol 1 = 0x01, wrapping WITHIN the "
          "byte) - the upper 24 bits of D0 are completely preserved, not rotated into");
}

static void test_rol_b_data_eight_is_a_value_no_op_with_c_freshly_recomputed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_data_eight_is_a_value_no_op_with_c_freshly_recomputed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0xFFFFFF83u; /* low byte 0x83: bit 0 = 1 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x83u, "*** field value 0 means shift count 8: rotating an 8-bit value by its "
          "own full width is a VALUE no-op (every bit returns to its own original position) - mirroring the "
          "REGISTER-count form's own R0251 finding at count == 32, restated here for the quick-count form's "
          "own width==data==8 boundary");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "*** C is FRESHLY RECOMPUTED (not cleared): it reflects the ORIGINAL "
          "bit 0 (1, the bit that rotates through the carry position on the very last of the eight single-bit "
          "steps), not a blanket clear-on-no-op rule");
}

static void test_rol_b_leaves_x_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_leaves_x_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, rol_b_opcode(1u, 0u));
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0x00000080u; /* would set C */
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 7 rotated out was 1");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is left UNTOUCHED (still clear) even though C is set - unlike the "
          "Shift mnemonics, ROL never mirrors C into X");
}

static void test_rol_b_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, rol_b_opcode(1u, 0u));
    cpu.pc = 0x00000140u;
    cpu.d[0] = 0x00000080u;
    cpu.sr = AM_CPU_SR_V; /* poison V set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is always clear for ROL");
}

static void test_rol_b_does_not_misdecode_rol_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_does_not_misdecode_rol_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, rol_w_opcode(1u, 0u)); /* R0258's own real ROL.W shape */
    cpu.pc = 0x00000150u;
    cpu.d[0] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000001u, "the ROL.W-shaped opcode still decodes through its OWN handler (16-bit "
          "rotate), not ROL.B's own 8-bit one");
}

static void test_rol_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rol_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000160u, rol_b_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x00000160u, rol_b_opcode(2u, 1u));
    cpu_a.pc = 0x00000160u;
    cpu_b.pc = 0x00000160u;
    cpu_a.d[1] = 9u;
    cpu_b.d[1] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROL.B #<data>,Dn with identical starting state are byte-for-byte identical");
}

static void test_rol_w_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, rol_w_opcode(1u, 0u));
    cpu.pc = 0x00000170u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000172u, "pc advances by exactly 2 - no extension word for the quick-count form");
}

static void test_rol_w_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, rol_w_opcode(1u, 0u));
    cpu.pc = 0x00000180u;
    cpu.d[0] = 0xDEAD8000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0001u, "*** only the low word rotates (0x8000 rol 1 = 0x0001, wrapping WITHIN "
          "the word) - the upper 16 bits of D0 are completely preserved");
}

static void test_rol_w_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000190u;
    cpu.d[0] = 0x00000101u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFFFu) == 0x0101u, "field value 0 means shift count 8: 0x0101 rol 8 = 0x0101 - "
          "width (16) comfortably exceeds quick-count's own max data (8), so this is an ordinary case, not "
          "the byte form's own width==data boundary");
}

static void test_rol_w_leaves_x_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_leaves_x_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, rol_w_opcode(1u, 0u));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 0x00008000u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 15 rotated out was 1");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is left UNTOUCHED even though C is set");
}

static void test_rol_w_does_not_misdecode_rol_l_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_does_not_misdecode_rol_l_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, rol_l_opcode(1u, 0u)); /* R0247's own real ROL.L shape */
    cpu.pc = 0x000001B0u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000001u, "the ROL.L-shaped opcode still decodes through its OWN handler (32-bit "
          "rotate), not ROL.W's own 16-bit one");
}

static void test_rol_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rol_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001C0u, rol_w_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000001C0u, rol_w_opcode(2u, 1u));
    cpu_a.pc = 0x000001C0u;
    cpu_b.pc = 0x000001C0u;
    cpu_a.d[1] = 9u;
    cpu_b.d[1] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROL.W #<data>,Dn with identical starting state are byte-for-byte identical");
}

/* R0259: ROL.B/.W Dx,Dy (register-count byte/word "second wave") */

static uint16_t rol_b_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_R_MATCH | (count_reg << 9) | dst);
}
static uint16_t rol_w_r_opcode(unsigned count_reg, unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_R_MATCH | (count_reg << 9) | dst);
}

static void test_rol_b_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, rol_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.B D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - no extension word for the register-count form");
}

static void test_rol_b_r_orig_shift_zero_leaves_destination_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_orig_shift_zero_leaves_destination_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, rol_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 0u;
    cpu.d[0] = 0xDEADBE80u;
    cpu.sr = AM_CPU_SR_C;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE80u, "*** orig_shift == 0: the destination is COMPLETELY UNCHANGED");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is CLEARED at orig_shift == 0");
}

static void test_rol_b_r_preserves_upper_24_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_preserves_upper_24_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, rol_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEADBE80u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEADBE01u, "*** only the low byte rotates (0x80 rol 1 = 0x01) - the upper 24 bits of "
          "D0 are completely preserved");
}

static void test_rol_b_r_effective_shift_zero_reachable_at_multiple_orig_shift_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_effective_shift_zero_reachable_at_multiple_orig_shift_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000230u, rol_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 8u; /* orig_shift = 8: 8 & 0x07 = 0 */
    cpu.d[0] = 0x00000083u; /* bit 0 = 1 */
    cpu.sr = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0x83u, "*** orig_shift == 8 (8 & 7 == 0): a VALUE no-op, mirroring the "
          "quick-count form's own R0258 finding at this same width");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is FRESHLY RECOMPUTED from the original bit 0 (1), not cleared");

    am_memory_write16(&memory, 0x00000240u, rol_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 40u; /* orig_shift = 40: 40 & 0x07 = 0 too - a SECOND, DISTINCT orig_shift value hitting the */
    cpu.d[0] = 0x00000082u; /* SAME effective_shift == 0 case, unlike the .L form's own single such value (32) */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 0x82u, "*** orig_shift == 40 (40 & 7 == 0 too): ALSO a value no-op - the "
          "register-count form's own wide 0-63 range hits this boundary at SEVERAL distinct orig_shift values "
          "for a narrow width, unlike the .L form's own single value (32)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is freshly recomputed from THIS operand's own bit 0 (0) - clear "
          "this time, confirming it is not simply carried over from the previous call");
}

static void test_rol_b_r_leaves_x_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_leaves_x_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, rol_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0x00000080u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 7 rotated out was 1");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is left UNTOUCHED even though C is set");
}

static void test_rol_b_r_count_register_masked_to_six_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_count_register_masked_to_six_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, rol_b_r_opcode(1u, 0u));
    cpu.pc = 0x00000260u;
    cpu.d[1] = 0x00000043u; /* 67 & 0x3F = 3 */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0xFFu) == 0x08u, "*** D1 = 67 is masked to orig_shift = 3, then reduced to "
          "effective_shift = 3 & 7 = 3, giving 1 rol 3 = 8");
}

static void test_rol_b_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, rol_b_r_opcode(1u, 3u));
    cpu.pc = 0x00000270u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 10u, "D3 low byte = 5 rol 1 = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_rol_b_r_does_not_misdecode_quick_form_or_rol_w_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_b_r_does_not_misdecode_quick_form_or_rol_w_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000280u, rol_b_opcode(1u, 0u));
    cpu.pc = 0x00000280u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFu) == 10u, "a quick-count-shaped opcode still decodes as a quick rotate by 1");

    am_memory_write16(&memory, 0x00000290u, rol_w_r_opcode(1u, 0u)); /* R0259's own real ROL.W Dx,Dy shape */
    cpu.pc = 0x00000290u;
    cpu.d[0] = 0x00008000u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "the ROL.W Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(16-bit rotate), not ROL.B's own 8-bit one");
}

static void test_rol_b_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rol_b_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000002A0u, rol_b_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x000002A0u, rol_b_r_opcode(1u, 2u));
    cpu_a.pc = 0x000002A0u;
    cpu_b.pc = 0x000002A0u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 9u;
    cpu_b.d[2] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROL.B Dx,Dy with identical starting state are byte-for-byte identical");
}

static void test_rol_w_r_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_r_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, rol_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002B0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W D1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x000002B2u, "pc advances by exactly 2 - no extension word for the register-count form");
}

static void test_rol_w_r_preserves_upper_16_bits_of_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_r_preserves_upper_16_bits_of_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, rol_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 1u;
    cpu.d[0] = 0xDEAD8000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0001u, "*** only the low word rotates (0x8000 rol 1 = 0x0001) - the upper 16 bits "
          "of D0 are completely preserved");
}

static void test_rol_w_r_effective_shift_zero_reachable_at_multiple_orig_shift_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_r_effective_shift_zero_reachable_at_multiple_orig_shift_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x000002D0u, rol_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002D0u;
    cpu.d[1] = 16u; /* orig_shift = 16: 16 & 0x0F = 0 */
    cpu.d[0] = 0x00000103u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 0x0103u, "*** orig_shift == 16 (== width): a VALUE no-op");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is freshly recomputed from the original bit 0 (1)");

    am_memory_write16(&memory, 0x000002E0u, rol_w_r_opcode(1u, 0u));
    cpu.pc = 0x000002E0u;
    cpu.d[1] = 48u; /* orig_shift = 48: 48 & 0x0F = 0 too */
    cpu.d[0] = 0x00000102u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 0x0102u, "*** orig_shift == 48 ALSO gives effective_shift == 0 - another "
          "distinct value beyond the width-boundary one");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is freshly recomputed from THIS operand's own bit 0 (0)");
}

static void test_rol_w_r_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_r_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, rol_w_r_opcode(1u, 3u));
    cpu.pc = 0x000002F0u;
    poison_registers(&cpu);
    cpu.d[1] = 1u;
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFFFu) == 10u, "D3 low word = 5 rol 1 = 10");
    CHECK(cpu.d[1] == 1u, "the count-source register D1 is itself unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_rol_w_r_does_not_misdecode_quick_form_or_rol_l_r_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_r_does_not_misdecode_quick_form_or_rol_l_r_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000300u, rol_w_opcode(1u, 0u));
    cpu.pc = 0x00000300u;
    cpu.d[0] = 5u;
    cpu.d[1] = 63u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.d[0] & 0xFFFFu) == 10u, "a quick-count-shaped opcode still decodes as a quick rotate by 1");

    am_memory_write16(&memory, 0x00000310u, rol_l_r_opcode(1u, 0u)); /* R0251's own real ROL.L Dx,Dy shape */
    cpu.pc = 0x00000310u;
    cpu.d[0] = 0x80000000u;
    cpu.d[1] = 1u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[0] == 0x00000001u, "the ROL.L Dx,Dy-shaped opcode still decodes through its OWN handler "
          "(32-bit rotate), not ROL.W's own 16-bit one");
}

static void test_rol_w_r_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rol_w_r_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000320u, rol_w_r_opcode(1u, 2u));
    am_memory_write16(&memory_b, 0x00000320u, rol_w_r_opcode(1u, 2u));
    cpu_a.pc = 0x00000320u;
    cpu_b.pc = 0x00000320u;
    cpu_a.d[1] = 3u;
    cpu_b.d[1] = 3u;
    cpu_a.d[2] = 9u;
    cpu_b.d[2] = 9u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ROL.W Dx,Dy with identical starting state are byte-for-byte identical");
}

/* ===================== ROL.W <ea> memory forms (R0277) ===================== */

static uint16_t rol_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ROL_W_AI_MATCH | reg_an); }
static uint16_t rol_w_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ROL_W_PI_MATCH | reg_an); }
static uint16_t rol_w_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ROL_W_PD_MATCH | reg_an); }
static uint16_t rol_w_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ROL_W_DI_MATCH | reg_an); }
static uint16_t rol_w_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ROL_W_IX_MATCH | reg_an); }
static uint16_t rol_w_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ROL_W_AW_MATCH; }
static uint16_t rol_w_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ROL_W_AL_MATCH; }

static void test_rol_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, rol_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8001u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - no ea extension word for (An)");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0x0003u, "*** 0x8001 rotated left 1 wraps bit 15 around to bit 0: 0x0003, written back "
          "to the SAME address");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_rol_w_ai_x_is_never_touched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_rol_w_ai_x_is_never_touched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, rol_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8001u); /* would set C if X mirrored it */
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = 0u; /* X starts CLEAR */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set (bit 15 was 1)");
    CHECK((cpu.sr & bit_x) == 0u, "*** X stays CLEAR even though C was just set - rotate NEVER touches X, "
          "same as the Dn-only forms (R0247)");
}

static void test_rol_w_ai_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rol_w_ai_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, rol_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_V;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** V is ALWAYS CLEAR, same as the Dn-only forms (R0247)");
}

static void test_rol_w_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_rol_w_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, rol_w_ai_opcode(0u));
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

static void test_rol_w_ai_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_rol_w_ai_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, rol_w_ai_opcode(0u));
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

static void test_rol_w_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_rol_w_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, rol_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 1u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged by "
          "ROL.W (An)");
}

static void test_rol_w_ai_does_not_misdecode_ror_or_asl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_ai_does_not_misdecode_ror_or_asl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_ROR_W_AI_MATCH | 0u));
    am_memory_write16(&memory, 0x00000300u, 8u);
    cpu.pc = 0x00000160u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 4u, "a ROR-shaped opcode (direction bit = 0) is decoded as ROR's own real effect "
          "(8 >> 1 = 4), not ROL's own left rotate");

    am_memory_write16(&memory, 0x00000170u, (uint16_t)(AM_CPU_OPCODE_ASL_W_AI_MATCH | 0u));
    am_memory_write16(&memory, 0x00000300u, 0x8000u);
    cpu.pc = 0x00000170u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0x0000u, "an ASL-shaped opcode (type field = 00) is decoded as ASL's own real effect "
          "(0x8000 << 1 masked = 0), not ROL's own type-11 rotate - the two adjacent type fields never "
          "collide");
}

static void test_rol_w_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rol_w_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000180u, rol_w_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000180u, rol_w_ai_opcode(0u));
    am_memory_write16(&memory_a, 0x00000300u, 7u);
    am_memory_write16(&memory_b, 0x00000300u, 7u);
    cpu_a.pc = 0x00000180u;
    cpu_b.pc = 0x00000180u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed ROL.W (An) with identical starting state are byte-for-byte identical");
}

/* ===================== ROL.W remaining forms - one basic test each ===================== */

static void test_rol_w_pi_rotates_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_pi_rotates_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, rol_w_pi_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W (A0)+ returns AM_OK");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "5 rotated left 1 = 10");
    CHECK(cpu.a[0] == 0x00000302u, "A0 IS postincremented by 2 (word size)");
}

static void test_rol_w_pd_predecrements_and_rotates(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_pd_predecrements_and_rotates\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, rol_w_pd_opcode(0u));
    am_memory_write16(&memory, 0x000002FEu, 5u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W -(A0) returns AM_OK");
    am_memory_read16(&memory, 0x000002FEu, &after);
    CHECK(after == 10u, "5 rotated left 1 = 10");
    CHECK(cpu.a[0] == 0x000002FEu, "A0 IS predecremented by 2 (word size) BEFORE the read");
}

static void test_rol_w_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, rol_w_di_opcode(0u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 5u);
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4 - opcode + 2-byte displacement");
    am_memory_read16(&memory, 0x00000310u, &after);
    CHECK(after == 10u, "address = A0(0x300) + 16 = 0x310, 5 rotated left 1 = 10");
}

static void test_rol_w_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, rol_w_ix_opcode(0u));
    am_memory_write16(&memory, 0x000001C2u, 0x2004u);
    am_memory_write16(&memory, 0x00000314u, 5u);
    cpu.pc = 0x000001C0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000314u, &after);
    CHECK(after == 10u, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, 5 rotated left 1 = 10");
}

static void test_rol_w_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, rol_w_aw_opcode());
    am_memory_write16(&memory, 0x000001D2u, 0x0300u);
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "5 rotated left 1 = 10");
}

static void test_rol_w_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_rol_w_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, rol_w_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 0x00000300u);
    am_memory_write16(&memory, 0x00000300u, 5u);
    cpu.pc = 0x000001E0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ROL.W ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001E6u, "pc advances by exactly 6 - opcode + 4-byte absolute address");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 10u, "5 rotated left 1 = 10");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0247: ROL.L #<data>,Dn quick-count; R0251: ROL.L Dx,Dy register-count; "
           "R0258: ROL.B/.W #<data>,Dn quick-count; R0259: ROL.B/.W Dx,Dy register-count; "
           "R0277: ROL.W <ea>) ===\n\n");

    test_rol_l_returns_ok_and_advances_pc();
    test_rol_l_wraps_the_top_bit_around_to_the_bottom();
    test_rol_l_data_field_zero_means_eight();
    test_rol_l_x_is_never_touched_regardless_of_carry();
    test_rol_l_x_stays_set_when_it_was_set_beforehand();
    test_rol_l_v_is_always_clear();
    test_rol_l_targets_correct_register_only();
    test_rol_l_leaves_system_byte_unaffected();
    test_rol_l_does_not_misdecode_ror_or_asl_shaped_opcode();
    test_rol_l_is_deterministic_across_instances();

    test_rol_l_r_returns_ok_and_advances_pc();
    test_rol_l_r_orig_shift_zero_vs_32_diverge_in_c_despite_identical_destination_value();
    test_rol_l_r_wraps_around_for_effective_shift_in_1_31();
    test_rol_l_r_count_register_masked_and_then_reduced_modulo_32();
    test_rol_l_r_x_is_never_touched_in_either_branch();
    test_rol_l_r_v_is_always_clear();
    test_rol_l_r_same_register_for_count_and_destination();
    test_rol_l_r_targets_correct_registers_only();
    test_rol_l_r_leaves_system_byte_unaffected();
    test_rol_l_r_does_not_misdecode_quick_form_or_ror_r_shaped_opcode();
    test_rol_l_r_is_deterministic_across_instances();

    test_rol_b_returns_ok_and_advances_pc();
    test_rol_b_preserves_upper_24_bits_of_destination();
    test_rol_b_data_eight_is_a_value_no_op_with_c_freshly_recomputed();
    test_rol_b_leaves_x_untouched();
    test_rol_b_v_is_always_clear();
    test_rol_b_does_not_misdecode_rol_w_shaped_opcode();
    test_rol_b_is_deterministic_across_instances();

    test_rol_w_returns_ok_and_advances_pc();
    test_rol_w_preserves_upper_16_bits_of_destination();
    test_rol_w_data_field_zero_means_eight();
    test_rol_w_leaves_x_untouched();
    test_rol_w_does_not_misdecode_rol_l_shaped_opcode();
    test_rol_w_is_deterministic_across_instances();

    test_rol_b_r_returns_ok_and_advances_pc();
    test_rol_b_r_orig_shift_zero_leaves_destination_completely_unchanged();
    test_rol_b_r_preserves_upper_24_bits_of_destination();
    test_rol_b_r_effective_shift_zero_reachable_at_multiple_orig_shift_values();
    test_rol_b_r_leaves_x_untouched();
    test_rol_b_r_count_register_masked_to_six_bits();
    test_rol_b_r_targets_correct_registers_only();
    test_rol_b_r_does_not_misdecode_quick_form_or_rol_w_r_shaped_opcode();
    test_rol_b_r_is_deterministic_across_instances();

    test_rol_w_r_returns_ok_and_advances_pc();
    test_rol_w_r_preserves_upper_16_bits_of_destination();
    test_rol_w_r_effective_shift_zero_reachable_at_multiple_orig_shift_values();
    test_rol_w_r_targets_correct_registers_only();
    test_rol_w_r_does_not_misdecode_quick_form_or_rol_l_r_shaped_opcode();
    test_rol_w_r_is_deterministic_across_instances();

    test_rol_w_ai_basic();
    test_rol_w_ai_x_is_never_touched();
    test_rol_w_ai_v_is_always_clear();
    test_rol_w_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_rol_w_ai_targets_correct_memory_only();
    test_rol_w_ai_leaves_system_byte_unaffected();
    test_rol_w_ai_does_not_misdecode_ror_or_asl_shaped_opcode();
    test_rol_w_ai_is_deterministic_across_instances();
    test_rol_w_pi_rotates_and_postincrements();
    test_rol_w_pd_predecrements_and_rotates();
    test_rol_w_di_uses_an_plus_displacement();
    test_rol_w_ix_uses_an_plus_index_plus_disp8();
    test_rol_w_aw_uses_sign_extended_absolute_address();
    test_rol_w_al_uses_full_32_bit_absolute_address();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
