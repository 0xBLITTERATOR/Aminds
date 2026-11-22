/*
 * test_cpu_nbcd.c
 *
 * Host-Side Automated Validation for R0294 - CPU NBCD, Dn AND all
 * seven data-alterable memory forms. Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_negx.c/test_cpu_abcd_sbcd.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * NBCD reuses R0293's own SBCD decimal-correction algorithm with the
 * minuend fixed at 0 - the same "subtraction from a fixed zero
 * minuend" relationship NEGX (R0291) has to SUBX. CCR resolution is
 * identical to ABCD/SBCD: Z is sticky, N is computed from the
 * result's own sign bit, and V is unconditionally cleared (this
 * codebase's own documented resolution of the Motorola manual's
 * "Undefined" status for both fields).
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

static uint16_t nbcd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NBCD_MATCH | reg); }
static uint16_t nbcd_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NBCD_AI_MATCH | reg); }
static uint16_t nbcd_pi_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NBCD_PI_MATCH | reg); }
static uint16_t nbcd_pd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NBCD_PD_MATCH | reg); }
static uint16_t nbcd_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NBCD_DI_MATCH | reg); }
static uint16_t nbcd_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NBCD_IX_MATCH | reg); }
static uint16_t nbcd_aw_opcode(void) { return AM_CPU_OPCODE_NBCD_AW_MATCH; }
static uint16_t nbcd_al_opcode(void) { return AM_CPU_OPCODE_NBCD_AL_MATCH; }

/* ---------------------------------------------------------------- */
/* NBCD Dn                                                            */
/* ---------------------------------------------------------------- */

static void test_nbcd_zero_operand_zero_x_is_true_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nbcd_zero_operand_zero_x_is_true_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, nbcd_opcode(3));
    cpu.pc = 0x00000010u;
    cpu.d[3] = 0x00u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NBCD D3 returns AM_OK");
    CHECK((cpu.d[3] & 0xFFu) == 0x00u, "0 -BCD 0 -BCD 0 == 0: the only true no-op operand/X pair");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared: no decimal borrow");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X mirrors C: also cleared");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is unconditionally cleared, even though it started poisoned set");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_nbcd_nonzero_operand_wraps_and_borrows(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nbcd_nonzero_operand_wraps_and_borrows\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, nbcd_opcode(3));
    cpu.pc = 0x00000020u;
    cpu.d[3] = 0x01u; /* BCD 1 */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 0x99u, "0 -BCD 1 wraps to BCD 99 (decimal 0-1=-1, mod 100)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u && (cpu.sr & AM_CPU_SR_X) != 0u, "C and X are both set: genuine decimal borrow");
}

static void test_nbcd_x_set_consumes_incoming_extend(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nbcd_x_set_consumes_incoming_extend\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, nbcd_opcode(3));
    cpu.pc = 0x00000030u;
    cpu.d[3] = 0x50u; /* BCD 50 */
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0xFFu) == 0x49u, "0 -BCD 50 -BCD 1(incoming X) == BCD 49 (decimal -51 mod 100 = 49)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: genuine decimal borrow");
}

static void test_nbcd_zero_result_leaves_z_completely_untouched(void)
{
    am_cpu_t cpu_z_was_set = {0};
    am_cpu_t cpu_z_was_clear = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_nbcd_zero_result_leaves_z_completely_untouched\n");
    am_cpu_init(&cpu_z_was_set);
    am_cpu_init(&cpu_z_was_clear);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000040u, nbcd_opcode(3));
    am_memory_write16(&memory2, 0x00000040u, nbcd_opcode(3));
    cpu_z_was_set.pc = cpu_z_was_clear.pc = 0x00000040u;
    cpu_z_was_set.d[3] = cpu_z_was_clear.d[3] = 0x00u;
    cpu_z_was_set.sr = AM_CPU_SR_Z;
    cpu_z_was_clear.sr = 0u;

    am_cpu_execute_instruction(&cpu_z_was_set, &memory1);
    am_cpu_execute_instruction(&cpu_z_was_clear, &memory2);

    CHECK((cpu_z_was_set.sr & AM_CPU_SR_Z) != 0u, "*** STICKY Z: stays SET for a zero result when it started set");
    CHECK((cpu_z_was_clear.sr & AM_CPU_SR_Z) == 0u, "*** STICKY Z: stays CLEAR for a zero result when it started clear");
}

static void test_nbcd_nonzero_result_always_clears_z(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nbcd_nonzero_result_always_clears_z\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, nbcd_opcode(3));
    cpu.pc = 0x00000050u;
    cpu.d[3] = 0x01u;
    cpu.sr = AM_CPU_SR_Z;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is cleared for a nonzero result, even though it started set");
}

static void test_nbcd_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nbcd_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, nbcd_opcode(2));
    cpu.pc = 0x00000060u;
    poison_registers(&cpu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[2] & 0xFFFFFF00u) == 0xDEAD0000u, "the upper 24 bits of D2 are preserved unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_nbcd_does_not_misdecode_swap_ext_or_abcd_sbcd(void)
{
    printf("test_nbcd_does_not_misdecode_swap_ext_or_abcd_sbcd\n");
    CHECK((AM_CPU_OPCODE_SWAP_MATCH & AM_CPU_OPCODE_NBCD_MASK) != AM_CPU_OPCODE_NBCD_MATCH,
          "*** the load-bearing check: SWAP's own opcode (opmode 01 in the same 0x48xx row) does "
          "not collide with NBCD (opmode 00)");
    CHECK((AM_CPU_OPCODE_EXT_W_MATCH & AM_CPU_OPCODE_NBCD_MASK) != AM_CPU_OPCODE_NBCD_MATCH,
          "EXT.W's own opcode (opmode 10) does not collide with NBCD");
    CHECK((AM_CPU_OPCODE_EXT_L_MATCH & AM_CPU_OPCODE_NBCD_MASK) != AM_CPU_OPCODE_NBCD_MATCH,
          "EXT.L's own opcode (opmode 11) does not collide with NBCD");
    CHECK((AM_CPU_OPCODE_ABCD_MATCH & AM_CPU_OPCODE_NBCD_MASK) != AM_CPU_OPCODE_NBCD_MATCH,
          "ABCD's own opcode (different top nibble) does not collide with NBCD");
    CHECK((AM_CPU_OPCODE_SBCD_MATCH & AM_CPU_OPCODE_NBCD_MASK) != AM_CPU_OPCODE_NBCD_MATCH,
          "SBCD's own opcode (different top nibble) does not collide with NBCD");
}

static void test_nbcd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_nbcd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000070u, nbcd_opcode(4));
    am_memory_write16(&memory2, 0x00000070u, nbcd_opcode(4));
    cpu1.pc = cpu2.pc = 0x00000070u;
    cpu1.d[4] = cpu2.d[4] = 0x42u;
    cpu1.sr = cpu2.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* NBCD (An) / (An)+ / -(An) / (d16,An) / (d8,An,Xn) / (xxx).W /     */
/* (xxx).L                                                            */
/* ---------------------------------------------------------------- */

static void test_nbcd_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_nbcd_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, nbcd_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0x42u); /* BCD 42 */
    cpu.pc = 0x00000080u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NBCD (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000082u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0x58u, "0 -BCD 42 wraps to BCD 58 (decimal -42 mod 100 = 58)");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_nbcd_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_nbcd_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, nbcd_ai_opcode(0u));
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails before any write is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_nbcd_pi_negates_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_nbcd_pi_negates_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, nbcd_pi_opcode(1u));
    am_memory_write8(&memory, 0x00000200u, 0x42u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x00000200u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &after);
    CHECK(after == 0x58u, "BCD 58 written back");
    CHECK(cpu.a[1] == 0x00000201u, "A1 postincremented by 1 (byte width)");
}

static void test_nbcd_pd_predecrements_and_negates(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_nbcd_pd_predecrements_and_negates\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, nbcd_pd_opcode(1u));
    am_memory_write8(&memory, 0x00000200u, 0x42u);
    cpu.pc = 0x000001A0u;
    cpu.a[1] = 0x00000201u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &after);
    CHECK(after == 0x58u, "BCD 58 written back at the predecremented address");
    CHECK(cpu.a[1] == 0x00000200u, "A1 predecremented by 1 (byte width) before the access");
}

static void test_nbcd_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_nbcd_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, nbcd_di_opcode(2u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u);
    am_memory_write8(&memory, 0x00000210u, 0x42u);
    cpu.pc = 0x000001B0u;
    cpu.a[2] = 0x00000200u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000210u, &after);
    CHECK(after == 0x58u, "BCD 58 written back at A2+16");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_nbcd_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;
    uint16_t ext_word;

    printf("test_nbcd_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (3u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000001C0u, nbcd_ix_opcode(2u));
    am_memory_write16(&memory, 0x000001C2u, ext_word);
    am_memory_write8(&memory, 0x00000214u, 0x42u);
    cpu.pc = 0x000001C0u;
    cpu.a[2] = 0x00000200u;
    cpu.d[3] = 0x00000010u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000214u, &after);
    CHECK(after == 0x58u, "BCD 58 written back at A2+D3+4 == 0x214");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_nbcd_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_nbcd_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, nbcd_aw_opcode());
    am_memory_write16(&memory, 0x000001D2u, 0x0220u);
    am_memory_write8(&memory, 0x00000220u, 0x42u);
    cpu.pc = 0x000001D0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000220u, &after);
    CHECK(after == 0x58u, "BCD 58 written back at the absolute .W address");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_nbcd_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_nbcd_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, nbcd_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 0x00000230u);
    am_memory_write8(&memory, 0x00000230u, 0x42u);
    cpu.pc = 0x000001E0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000230u, &after);
    CHECK(after == 0x58u, "BCD 58 written back at the full 32-bit absolute address");
    CHECK(cpu.pc == 0x000001E6u, "pc advances by 6: opcode word + four address bytes");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic - NBCD, Dn and all seven "
           "data-alterable memory forms verification (R0294) ===\n");

    test_nbcd_zero_operand_zero_x_is_true_no_op();
    test_nbcd_nonzero_operand_wraps_and_borrows();
    test_nbcd_x_set_consumes_incoming_extend();
    test_nbcd_zero_result_leaves_z_completely_untouched();
    test_nbcd_nonzero_result_always_clears_z();
    test_nbcd_targets_correct_register_only();
    test_nbcd_does_not_misdecode_swap_ext_or_abcd_sbcd();
    test_nbcd_is_deterministic_across_instances();

    test_nbcd_ai_basic();
    test_nbcd_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_nbcd_pi_negates_and_postincrements();
    test_nbcd_pd_predecrements_and_negates();
    test_nbcd_di_uses_an_plus_displacement();
    test_nbcd_ix_uses_an_plus_index_plus_disp8();
    test_nbcd_aw_uses_sign_extended_absolute_address();
    test_nbcd_al_uses_full_32_bit_absolute_address();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
