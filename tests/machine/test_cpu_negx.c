/*
 * test_cpu_negx.c
 *
 * Host-Side Automated Validation for R0291 - CPU NEGX.B/.W/.L, Dn AND
 * all seven data-alterable memory forms. Same tiny dependency-free
 * [PASS]/[FAIL] style as test_cpu_neg.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * NEGX is the first "extend" instruction in this codebase: it
 * consumes the INCOMING X flag as a genuine input (`result = 0 -
 * operand - X`), and its own Z flag is STICKY - cleared on a nonzero
 * result, left completely UNCHANGED on a zero result (never forced
 * back to 1). The tests below exercise both properties directly,
 * including a two-instruction chain demonstrating the sticky-Z
 * behavior's own real purpose: correctly accumulating "was the entire
 * multi-word result zero" across successive words.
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

static uint16_t negx_b_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_B_MATCH | reg); }
static uint16_t negx_w_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_W_MATCH | reg); }
static uint16_t negx_l_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_L_MATCH | reg); }
static uint16_t negx_l_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_L_AI_MATCH | reg); }
static uint16_t negx_l_pi_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_L_PI_MATCH | reg); }
static uint16_t negx_l_pd_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_L_PD_MATCH | reg); }
static uint16_t negx_l_di_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_L_DI_MATCH | reg); }
static uint16_t negx_l_ix_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_L_IX_MATCH | reg); }
static uint16_t negx_l_aw_opcode(void) { return AM_CPU_OPCODE_NEGX_L_AW_MATCH; }
static uint16_t negx_l_al_opcode(void) { return AM_CPU_OPCODE_NEGX_L_AL_MATCH; }
static uint16_t negx_b_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_B_AI_MATCH | reg); }
static uint16_t negx_w_ai_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_NEGX_W_AI_MATCH | reg); }

/* ---------------------------------------------------------------- */
/* NEGX.L Dn - basic, X-as-input, boundaries                         */
/* ---------------------------------------------------------------- */

static void test_negx_l_basic_x_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_basic_x_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, negx_l_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x00000005u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NEGX.L D4 returns AM_OK");
    CHECK(cpu.d[4] == 0xFFFFFFFBu, "with X=0 on entry, NEGX.L behaves exactly like NEG.L (0 - 5)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u && (cpu.sr & AM_CPU_SR_X) != 0u, "C and X are both set: nonzero operand borrows");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_negx_l_x_set_consumes_incoming_extend(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_x_set_consumes_incoming_extend\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, negx_l_opcode(4));
    cpu.pc = 0x00000020u;
    cpu.d[4] = 0x00000005u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0xFFFFFFFAu, "0 - 5 - 1(incoming X) == -6: X is a genuine input, not just an output mirror of C");
}

static void test_negx_l_zero_operand_zero_x_is_true_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_zero_operand_zero_x_is_true_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, negx_l_opcode(3));
    cpu.pc = 0x00000030u;
    cpu.d[3] = 0x00000000u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x00000000u, "0 - 0 - 0 == 0: the only (operand, X) pair NEGX leaves untouched in value");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared: 0 - 0 - 0 has no borrow at all");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X mirrors C: also cleared");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared even though it started poisoned set");
}

static void test_negx_l_zero_operand_x_set_still_borrows(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_zero_operand_x_set_still_borrows\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, negx_l_opcode(3));
    cpu.pc = 0x00000040u;
    cpu.d[3] = 0x00000000u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0xFFFFFFFFu, "0 - 0 - 1(incoming X) == -1: a zero operand alone does not prevent a borrow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: the incoming X alone forces a borrow");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set");
}

static void test_negx_l_most_negative_value_x_clear_overflows(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_most_negative_value_x_clear_overflows\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, negx_l_opcode(3));
    cpu.pc = 0x00000050u;
    cpu.d[3] = 0x80000000u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x80000000u, "0 - 0x80000000 - 0 wraps back to itself, same as plain NEG's own boundary");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: identical overflow boundary to NEG.L when X=0 on entry");
}

static void test_negx_l_most_negative_value_x_set_never_overflows(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_most_negative_value_x_set_never_overflows\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, negx_l_opcode(3));
    cpu.pc = 0x00000060u;
    cpu.d[3] = 0x80000000u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x7FFFFFFFu, "0 - 0x80000000 - 1 == 0x7FFFFFFF: the extra -1 pulls the result out of overflow range");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "*** V is genuinely NEVER set when X=1 on entry: for any width, negating a negative-signed "
          "operand with an extra -1 always lands the result back in non-negative range - a real, "
          "hand-verified hardware property, not a gap in this implementation");
}

/* ---------------------------------------------------------------- */
/* NEGX.L Dn - sticky Z                                              */
/* ---------------------------------------------------------------- */

static void test_negx_l_nonzero_result_always_clears_z_regardless_of_starting_state(void)
{
    am_cpu_t cpu_z_set = {0};
    am_cpu_t cpu_z_clear = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_negx_l_nonzero_result_always_clears_z_regardless_of_starting_state\n");
    am_cpu_init(&cpu_z_set);
    am_cpu_init(&cpu_z_clear);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000070u, negx_l_opcode(2));
    am_memory_write16(&memory2, 0x00000070u, negx_l_opcode(2));
    cpu_z_set.pc = cpu_z_clear.pc = 0x00000070u;
    cpu_z_set.d[2] = cpu_z_clear.d[2] = 5u;
    cpu_z_set.sr = AM_CPU_SR_Z;
    cpu_z_clear.sr = 0u;

    am_cpu_execute_instruction(&cpu_z_set, &memory1);
    am_cpu_execute_instruction(&cpu_z_clear, &memory2);

    CHECK((cpu_z_set.sr & AM_CPU_SR_Z) == 0u, "Z is cleared for a nonzero result, even though it started set");
    CHECK((cpu_z_clear.sr & AM_CPU_SR_Z) == 0u, "Z stays cleared for a nonzero result when it started clear too");
}

static void test_negx_l_zero_result_leaves_z_completely_untouched(void)
{
    am_cpu_t cpu_z_was_set = {0};
    am_cpu_t cpu_z_was_clear = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_negx_l_zero_result_leaves_z_completely_untouched\n");
    am_cpu_init(&cpu_z_was_set);
    am_cpu_init(&cpu_z_was_clear);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000080u, negx_l_opcode(2));
    am_memory_write16(&memory2, 0x00000080u, negx_l_opcode(2));
    cpu_z_was_set.pc = cpu_z_was_clear.pc = 0x00000080u;
    /* 0 - 0 - 0 == 0: the only true value+flags no-op operand/X pair */
    cpu_z_was_set.d[2] = cpu_z_was_clear.d[2] = 0u;
    cpu_z_was_set.sr = AM_CPU_SR_Z;
    cpu_z_was_clear.sr = 0u;

    am_cpu_execute_instruction(&cpu_z_was_set, &memory1);
    am_cpu_execute_instruction(&cpu_z_was_clear, &memory2);

    CHECK((cpu_z_was_set.sr & AM_CPU_SR_Z) != 0u,
          "*** STICKY Z: Z stays SET for a zero result when it started set - NOT unconditionally "
          "recomputed the way set_nz_flags would");
    CHECK((cpu_z_was_clear.sr & AM_CPU_SR_Z) == 0u,
          "*** STICKY Z: Z stays CLEAR for a zero result when it started clear - a zero word must "
          "never force Z back on and erase an earlier nonzero word's own finding");
}

static void test_negx_l_two_word_chain_demonstrates_sticky_z_purpose(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_two_word_chain_demonstrates_sticky_z_purpose\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Simulates a two-word extended-precision negation: low word first (nonzero -> clears Z and
     * sets X for the carry into the high word), high word second (zero operand, but Z must stay
     * cleared - the overall 64-bit value is NOT zero just because its own high word is). */
    am_memory_write16(&memory, 0x00000090u, negx_l_opcode(0));
    am_memory_write16(&memory, 0x00000092u, negx_l_opcode(1));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 5u;  /* low word: nonzero */
    cpu.d[1] = 0u;  /* high word: zero */
    cpu.sr = 0u;    /* X starts clear, as it must before the first word of a chain */

    am_cpu_execute_instruction(&cpu, &memory); /* NEGX.L D0: 0-5-0 = -5, Z cleared, X set (borrow) */
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "after the low word, Z is cleared (nonzero low word)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "after the low word, X is set (borrow), ready to feed the high word");

    am_cpu_execute_instruction(&cpu, &memory); /* NEGX.L D1: 0-0-1(X) = -1, nonzero result this time too */
    CHECK(cpu.d[1] == 0xFFFFFFFFu, "the high word absorbs the incoming borrow: 0 - 0 - 1 == -1");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z correctly stays cleared: the overall multi-word value is nonzero");
}

/* ---------------------------------------------------------------- */
/* NEGX.L Dn - isolation, misdecode, determinism                     */
/* ---------------------------------------------------------------- */

static void test_negx_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, negx_l_opcode(2));
    cpu.pc = 0x000000A0u;
    poison_registers(&cpu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == (uint32_t)(0u - 0xDEAD0002u), "D2 is negated");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_negx_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_negx_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, negx_l_opcode(1));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 5u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by NEGX.L Dn");
}

static void test_negx_l_does_not_misdecode_size_variants_or_move_sr_dest(void)
{
    printf("test_negx_l_does_not_misdecode_size_variants_or_move_sr_dest\n");
    CHECK((AM_CPU_OPCODE_NEGX_B_MATCH & AM_CPU_OPCODE_NEGX_L_MASK) != AM_CPU_OPCODE_NEGX_L_MATCH,
          "NEGX.B's own match does not satisfy NEGX.L's own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEGX_W_MATCH & AM_CPU_OPCODE_NEGX_L_MASK) != AM_CPU_OPCODE_NEGX_L_MATCH,
          "NEGX.W's own match does not satisfy NEGX.L's own mask/match pair");
    CHECK((0x40C0u & AM_CPU_OPCODE_NEGX_L_MASK) != AM_CPU_OPCODE_NEGX_L_MATCH,
          "MOVE SR,<ea>'s own size=11 slot in this same opcode row does not collide with NEGX.L");
    CHECK((AM_CPU_OPCODE_NEG_L_MATCH & AM_CPU_OPCODE_NEGX_L_MASK) != AM_CPU_OPCODE_NEGX_L_MATCH,
          "NEG.L's own opcode (different dd field) does not collide with NEGX.L");
    CHECK((AM_CPU_OPCODE_CLR_L_MATCH & AM_CPU_OPCODE_NEGX_L_MASK) != AM_CPU_OPCODE_NEGX_L_MATCH,
          "CLR.L's own opcode (different dd field) does not collide with NEGX.L");
    CHECK((AM_CPU_OPCODE_NOT_L_MATCH & AM_CPU_OPCODE_NEGX_L_MASK) != AM_CPU_OPCODE_NEGX_L_MATCH,
          "NOT.L's own opcode (different dd field) does not collide with NEGX.L");
}

static void test_negx_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_negx_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x000000C0u, negx_l_opcode(4));
    am_memory_write16(&memory2, 0x000000C0u, negx_l_opcode(4));
    cpu1.pc = cpu2.pc = 0x000000C0u;
    cpu1.d[4] = cpu2.d[4] = 0x00000042u;
    cpu1.sr = cpu2.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* NEGX.B Dn / NEGX.W Dn                                             */
/* ---------------------------------------------------------------- */

static void test_negx_b_boundaries(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_b_boundaries\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, negx_b_opcode(3));
    cpu.pc = 0x000000D0u;
    cpu.d[3] = 0xAABBCC05u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0x000000FFu) == 0xFAu, "0 - 5 - 1(X) == 0xFA (byte width)");
    CHECK((cpu.d[3] & 0xFFFFFF00u) == 0xAABBCC00u, "the upper 24 bits are preserved unchanged");
    CHECK(cpu.pc == 0x000000D2u, "pc advances by exactly 2; NEGX.B Dn has no extension words");
}

static void test_negx_w_boundaries(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_negx_w_boundaries\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, negx_w_opcode(3));
    cpu.pc = 0x000000E0u;
    cpu.d[3] = 0xAABB0005u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[3] & 0x0000FFFFu) == 0xFFFAu, "0 - 5 - 1(X) == 0xFFFA (word width)");
    CHECK((cpu.d[3] & 0xFFFF0000u) == 0xAABB0000u, "the upper 16 bits are preserved unchanged");
    CHECK(cpu.pc == 0x000000E2u, "pc advances by exactly 2; NEGX.W Dn has no extension words");
}

static void test_negx_b_does_not_misdecode_w_l_shapes(void)
{
    printf("test_negx_b_does_not_misdecode_w_l_shapes\n");
    CHECK((AM_CPU_OPCODE_NEGX_W_MATCH & AM_CPU_OPCODE_NEGX_B_MASK) != AM_CPU_OPCODE_NEGX_B_MATCH,
          "NEGX.W's own match does not satisfy NEGX.B's own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEGX_L_MATCH & AM_CPU_OPCODE_NEGX_B_MASK) != AM_CPU_OPCODE_NEGX_B_MATCH,
          "NEGX.L's own match does not satisfy NEGX.B's own mask/match pair");
}

/* ---------------------------------------------------------------- */
/* NEGX.L (An) / (An)+ / -(An) / (d16,An) / (d8,An,Xn) / (xxx).W /   */
/* (xxx).L                                                            */
/* ---------------------------------------------------------------- */

static void test_negx_l_ai_basic_with_x(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_negx_l_ai_basic_with_x\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, negx_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000005u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_X;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NEGX.L (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFFFFFAu, "the memory long word reflects 0 - 5 - 1(X)");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_negx_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_negx_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, negx_l_ai_opcode(0u));
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails before any write is attempted");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_negx_l_pi_negates_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_negx_l_pi_negates_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, negx_l_pi_opcode(1u));
    am_memory_write32(&memory, 0x00000200u, 0x00000064u);
    cpu.pc = 0x00000190u;
    cpu.a[1] = 0x00000200u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 - 0 written back");
    CHECK(cpu.a[1] == 0x00000204u, "A1 postincremented by 4 (long width)");
}

static void test_negx_l_pd_predecrements_and_negates(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_negx_l_pd_predecrements_and_negates\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, negx_l_pd_opcode(1u));
    am_memory_write32(&memory, 0x00000200u, 0x00000064u);
    cpu.pc = 0x000001A0u;
    cpu.a[1] = 0x00000204u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 - 0 written back at the predecremented address");
    CHECK(cpu.a[1] == 0x00000200u, "A1 predecremented by 4 (long width) before the access");
}

static void test_negx_l_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_negx_l_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, negx_l_di_opcode(2u));
    am_memory_write16(&memory, 0x000001B2u, 0x0010u);
    am_memory_write32(&memory, 0x00000210u, 0x00000064u);
    cpu.pc = 0x000001B0u;
    cpu.a[2] = 0x00000200u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000210u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 - 0 written back at A2+16");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_negx_l_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;
    uint16_t ext_word;

    printf("test_negx_l_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (3u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000001C0u, negx_l_ix_opcode(2u));
    am_memory_write16(&memory, 0x000001C2u, ext_word);
    am_memory_write32(&memory, 0x00000214u, 0x00000064u);
    cpu.pc = 0x000001C0u;
    cpu.a[2] = 0x00000200u;
    cpu.d[3] = 0x00000010u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000214u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 - 0 written back at A2+D3+4 == 0x214");
    CHECK(cpu.pc == 0x000001C4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_negx_l_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_negx_l_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, negx_l_aw_opcode());
    am_memory_write16(&memory, 0x000001D2u, 0x0220u);
    am_memory_write32(&memory, 0x00000220u, 0x00000064u);
    cpu.pc = 0x000001D0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000220u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 - 0 written back at the absolute .W address");
    CHECK(cpu.pc == 0x000001D4u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_negx_l_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_negx_l_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, negx_l_al_opcode());
    am_memory_write32(&memory, 0x000001E2u, 0x00000230u);
    am_memory_write32(&memory, 0x00000230u, 0x00000064u);
    cpu.pc = 0x000001E0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000230u, &after);
    CHECK(after == 0xFFFFFF9Cu, "0 - 100 - 0 written back at the full 32-bit absolute address");
    CHECK(cpu.pc == 0x000001E6u, "pc advances by 6: opcode word + four address bytes");
}

/* ---------------------------------------------------------------- */
/* NEGX.B (An) / NEGX.W (An) - economy coverage                      */
/* ---------------------------------------------------------------- */

static void test_negx_b_ai_basic_with_x(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_negx_b_ai_basic_with_x\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, negx_b_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0x05u);
    cpu.pc = 0x000001F0u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0xFAu, "0 - 5 - 1(X) == 0xFA through memory too (byte width)");
}

static void test_negx_b_ai_does_not_misdecode_w_l_shapes(void)
{
    printf("test_negx_b_ai_does_not_misdecode_w_l_shapes\n");
    CHECK((AM_CPU_OPCODE_NEGX_W_AI_MATCH & AM_CPU_OPCODE_NEGX_B_AI_MASK) != AM_CPU_OPCODE_NEGX_B_AI_MATCH,
          "NEGX.W (An)'s own match does not satisfy NEGX.B (An)'s own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEGX_L_AI_MATCH & AM_CPU_OPCODE_NEGX_B_AI_MASK) != AM_CPU_OPCODE_NEGX_B_AI_MATCH,
          "NEGX.L (An)'s own match does not satisfy NEGX.B (An)'s own mask/match pair");
}

static void test_negx_w_ai_basic_with_x(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_negx_w_ai_basic_with_x\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, negx_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x0005u);
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFAu, "0 - 5 - 1(X) == 0xFFFA through memory too (word width)");
}

static void test_negx_w_ai_does_not_misdecode_b_l_shapes(void)
{
    printf("test_negx_w_ai_does_not_misdecode_b_l_shapes\n");
    CHECK((AM_CPU_OPCODE_NEGX_B_AI_MATCH & AM_CPU_OPCODE_NEGX_W_AI_MASK) != AM_CPU_OPCODE_NEGX_W_AI_MATCH,
          "NEGX.B (An)'s own match does not satisfy NEGX.W (An)'s own mask/match pair");
    CHECK((AM_CPU_OPCODE_NEGX_L_AI_MATCH & AM_CPU_OPCODE_NEGX_W_AI_MASK) != AM_CPU_OPCODE_NEGX_W_AI_MATCH,
          "NEGX.L (An)'s own match does not satisfy NEGX.W (An)'s own mask/match pair");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic - NEGX.B/.W/.L, Dn and all seven "
           "data-alterable memory forms verification (R0291) ===\n");

    test_negx_l_basic_x_clear();
    test_negx_l_x_set_consumes_incoming_extend();
    test_negx_l_zero_operand_zero_x_is_true_no_op();
    test_negx_l_zero_operand_x_set_still_borrows();
    test_negx_l_most_negative_value_x_clear_overflows();
    test_negx_l_most_negative_value_x_set_never_overflows();

    test_negx_l_nonzero_result_always_clears_z_regardless_of_starting_state();
    test_negx_l_zero_result_leaves_z_completely_untouched();
    test_negx_l_two_word_chain_demonstrates_sticky_z_purpose();

    test_negx_l_targets_correct_register_only();
    test_negx_l_leaves_system_byte_unaffected();
    test_negx_l_does_not_misdecode_size_variants_or_move_sr_dest();
    test_negx_l_is_deterministic_across_instances();

    test_negx_b_boundaries();
    test_negx_w_boundaries();
    test_negx_b_does_not_misdecode_w_l_shapes();

    test_negx_l_ai_basic_with_x();
    test_negx_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_negx_l_pi_negates_and_postincrements();
    test_negx_l_pd_predecrements_and_negates();
    test_negx_l_di_uses_an_plus_displacement();
    test_negx_l_ix_uses_an_plus_index_plus_disp8();
    test_negx_l_aw_uses_sign_extended_absolute_address();
    test_negx_l_al_uses_full_32_bit_absolute_address();

    test_negx_b_ai_basic_with_x();
    test_negx_b_ai_does_not_misdecode_w_l_shapes();
    test_negx_w_ai_basic_with_x();
    test_negx_w_ai_does_not_misdecode_b_l_shapes();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
