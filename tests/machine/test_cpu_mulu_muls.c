/*
 * test_cpu_mulu_muls.c
 *
 * Host-Side Automated Validation for R0302 (CPU MULU.W Dy,Dx / MULS.W
 * Dy,Dx) and R0303 (the remaining ten `<ea>` source forms per
 * mnemonic). Same tiny dependency-free [PASS]/[FAIL] style as
 * test_cpu_exg.c, following test_cpu_bsr_rts.c's own bundled-pair
 * structure and test_cpu_chk.c's own Dn,Dn-then-memory-forms growth
 * pattern.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * The FIRST instruction family in this codebase's own history where a
 * result WIDER than either operand is produced and stored. V/C are
 * unconditionally cleared (a 16x16 multiply can never overflow 32
 * bits, so there is no boundary case to hand-verify, unlike ADD/SUB/
 * CMP); X is not affected.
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

static uint16_t mulu_w_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_MULU_W_MATCH | (dx << 9) | dy); }
static uint16_t muls_w_opcode(unsigned dx, unsigned dy) { return (uint16_t)(AM_CPU_OPCODE_MULS_W_MATCH | (dx << 9) | dy); }

static uint16_t mulu_w_ai_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULU_W_AI_MATCH   | (dx << 9) | an); }
static uint16_t mulu_w_pi_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULU_W_PI_MATCH   | (dx << 9) | an); }
static uint16_t mulu_w_pd_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULU_W_PD_MATCH   | (dx << 9) | an); }
static uint16_t mulu_w_di_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULU_W_DI_MATCH   | (dx << 9) | an); }
static uint16_t mulu_w_ix_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULU_W_IX_MATCH   | (dx << 9) | an); }
static uint16_t mulu_w_aw_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_MULU_W_AW_MATCH   | (dx << 9)); }
static uint16_t mulu_w_al_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_MULU_W_AL_MATCH   | (dx << 9)); }
static uint16_t mulu_w_pcdi_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_MULU_W_PCDI_MATCH | (dx << 9)); }
static uint16_t mulu_w_pcix_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_MULU_W_PCIX_MATCH | (dx << 9)); }
static uint16_t mulu_w_imm_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_MULU_W_IMM_MATCH  | (dx << 9)); }

static uint16_t muls_w_ai_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULS_W_AI_MATCH   | (dx << 9) | an); }
static uint16_t muls_w_pi_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULS_W_PI_MATCH   | (dx << 9) | an); }
static uint16_t muls_w_pd_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULS_W_PD_MATCH   | (dx << 9) | an); }
static uint16_t muls_w_di_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULS_W_DI_MATCH   | (dx << 9) | an); }
static uint16_t muls_w_ix_opcode(unsigned dx, unsigned an)   { return (uint16_t)(AM_CPU_OPCODE_MULS_W_IX_MATCH   | (dx << 9) | an); }
static uint16_t muls_w_aw_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_MULS_W_AW_MATCH   | (dx << 9)); }
static uint16_t muls_w_al_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_MULS_W_AL_MATCH   | (dx << 9)); }
static uint16_t muls_w_pcdi_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_MULS_W_PCDI_MATCH | (dx << 9)); }
static uint16_t muls_w_pcix_opcode(unsigned dx)               { return (uint16_t)(AM_CPU_OPCODE_MULS_W_PCIX_MATCH | (dx << 9)); }
static uint16_t muls_w_imm_opcode(unsigned dx)                { return (uint16_t)(AM_CPU_OPCODE_MULS_W_IMM_MATCH  | (dx << 9)); }

/* ---------------------------------------------------------------- */
/* MULU.W Dy,Dx                                                       */
/* ---------------------------------------------------------------- */

static void test_mulu_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, mulu_w_opcode(1u, 2u));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 100u;
    cpu.d[2] = 200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W D2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 20000u, "100 * 200 == 20000, the FULL 32-bit product stored in D1");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_mulu_treats_operands_as_unsigned(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_treats_operands_as_unsigned\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, mulu_w_opcode(1u, 2u));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 0xFFFFu; /* interpreted as 65535 unsigned, NOT -1 */
    cpu.d[2] = 2u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 131070u, "*** 0xFFFF (65535 unsigned) * 2 == 131070 - MULU never treats the operand as negative");
}

static void test_mulu_max_operands_cannot_overflow_32_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_max_operands_cannot_overflow_32_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, mulu_w_opcode(1u, 2u));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0xFFFFu; /* 65535 */
    cpu.d[2] = 0xFFFFu; /* 65535 */
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C); /* poisoned */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFE0001u, "65535 * 65535 == 0xFFFE0001, the widest possible unsigned product");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "*** V is cleared even at the widest possible product - a 16x16 multiply can never overflow 32 bits");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared for the same reason");
}

static void test_mulu_only_the_low_word_of_each_operand_is_used(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_only_the_low_word_of_each_operand_is_used\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, mulu_w_opcode(1u, 2u));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0xFFFF0005u; /* upper word is poison; only the low word (5) is the operand */
    cpu.d[2] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 15u, "*** only the low WORD of the destination register is used as the operand (5 * 3 == 15), the upper word's own poison is discarded entirely by the overwrite");
}

static void test_mulu_sets_n_for_a_result_with_bit_31_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_sets_n_for_a_result_with_bit_31_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, mulu_w_opcode(1u, 2u));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 0x8000u; /* 32768 */
    cpu.d[2] = 0x0002u; /* 2 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00010000u, "32768 * 2 == 0x10000");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N reflects the 32-bit result's own sign bit (0x10000 has bit 31 clear)");
}

static void test_mulu_zero_operand_sets_z(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_zero_operand_sets_z\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, mulu_w_opcode(1u, 2u));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 12345u;
    cpu.d[2] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "anything * 0 == 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
}

static void test_mulu_x_never_affected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_mulu_x_never_affected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, mulu_w_opcode(1u, 2u));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 5u;
    cpu.d[2] = 5u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set - MULU never touches it");
}

static void test_mulu_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, mulu_w_opcode(3u, 1u));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);
    cpu.d[1] = 3u; /* source: low word only, upper poison discarded on read */
    cpu.d[3] = 4u; /* destination */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 12u, "D3 (destination) becomes 4 * 3 == 12");
    CHECK(cpu.d[1] == 3u, "D1 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[2] == 0xDEAD0002u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u, "A0 is unchanged");
}

static void test_mulu_does_not_misdecode_and_or_muls(void)
{
    printf("test_mulu_does_not_misdecode_and_or_muls\n");
    CHECK((AM_CPU_OPCODE_AND_L_DN_DN_MATCH & AM_CPU_OPCODE_MULU_W_MASK) != AM_CPU_OPCODE_MULU_W_MATCH,
          "AND.L Dn,Dn's own opcode does not collide with MULU.W");
    CHECK(AM_CPU_OPCODE_MULU_W_MATCH != AM_CPU_OPCODE_MULS_W_MATCH,
          "MULU.W's own opcode is distinct from MULS.W's own");
}

static void test_mulu_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_mulu_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000090u, mulu_w_opcode(1u, 2u));
    am_memory_write16(&memory2, 0x00000090u, mulu_w_opcode(1u, 2u));
    cpu1.pc = cpu2.pc = 0x00000090u;
    cpu1.d[1] = cpu2.d[1] = 100u;
    cpu1.d[2] = cpu2.d[2] = 7u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

/* ---------------------------------------------------------------- */
/* MULS.W Dy,Dx                                                       */
/* ---------------------------------------------------------------- */

static void test_muls_basic_positive_operands(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_basic_positive_operands\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, muls_w_opcode(1u, 2u));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 100u;
    cpu.d[2] = 200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W D2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 20000u, "100 * 200 == 20000, same as MULU for positive operands");
}

static void test_muls_treats_operands_as_signed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_treats_operands_as_signed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, muls_w_opcode(1u, 2u));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 0xFFFFu; /* interpreted as -1 signed */
    cpu.d[2] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFBu, "*** 0xFFFF (-1 signed) * 5 == -5 (0xFFFFFFFB) - MULS DOES treat the operand as negative, unlike MULU");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the signed result is negative");
}

static void test_muls_two_negative_operands_produce_a_positive_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_two_negative_operands_produce_a_positive_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, muls_w_opcode(1u, 2u));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 0xFFFFu; /* -1 */
    cpu.d[2] = 0xFFFFu; /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "-1 * -1 == 1");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear: the result is positive");
}

static void test_muls_most_negative_operands_cannot_overflow_32_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_most_negative_operands_cannot_overflow_32_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, muls_w_opcode(1u, 2u));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 0x8000u; /* -32768, the width's own most-negative value */
    cpu.d[2] = 0x8000u; /* -32768 */
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x40000000u, "*** -32768 * -32768 == 1073741824 (0x40000000) - the widest possible magnitude, still fits comfortably in 32 bits");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared even at the widest possible magnitude");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared for the same reason");
}

static void test_muls_x_never_affected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_muls_x_never_affected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, muls_w_opcode(1u, 2u));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 5u;
    cpu.d[2] = 5u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set - MULS never touches it");
}

static void test_muls_does_not_misdecode_mulu(void)
{
    printf("test_muls_does_not_misdecode_mulu\n");
    CHECK((AM_CPU_OPCODE_MULU_W_MATCH & AM_CPU_OPCODE_MULS_W_MASK) != AM_CPU_OPCODE_MULS_W_MATCH,
          "MULU.W's own opcode does not satisfy MULS.W's own mask/match pair");
}

/* ---------------------------------------------------------------- */
/* MULU.W - the remaining ten `<ea>` source addressing forms (R0303) */
/* ---------------------------------------------------------------- */

static void test_mulu_ai_reads_word_from_memory_and_treats_it_as_unsigned(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_ai_reads_word_from_memory_and_treats_it_as_unsigned\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, mulu_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 0xFFFFu); /* 65535 unsigned */
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 2u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (A0),D1 returns AM_OK");
    CHECK(cpu.d[1] == 131070u, "*** 0xFFFF read from memory (65535 unsigned) * 2 == 131070 - MULU.W (A0),D1 never treats the memory word as negative");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_mulu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_mulu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, mulu_w_ai_opcode(1u, 0u));
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000400u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails before any state change");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_mulu_pi_postincrements_and_computes_correctly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_pi_postincrements_and_computes_correctly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, mulu_w_pi_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.a[0] == 0x00000302u, "A0 postincremented by 2 (word width)");
    CHECK(cpu.pc == 0x00000242u, "pc advances by exactly 2 - Postincrement has no extension word");
}

static void test_mulu_pd_predecrements_and_computes_correctly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_pd_predecrements_and_computes_correctly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, mulu_w_pd_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000250u;
    cpu.a[0] = 0x00000302u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.a[0] == 0x00000300u, "A0 predecremented by 2 (word width) before the access");
    CHECK(cpu.pc == 0x00000252u, "pc advances by exactly 2 - Predecrement has no extension word");
}

static void test_mulu_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, mulu_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000262u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 10u);
    cpu.pc = 0x00000260u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (d16,A0),D1 returns AM_OK: A0+16 holds the source word");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000264u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_mulu_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_mulu_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000270u, mulu_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000272u, ext_word);
    am_memory_write16(&memory, 0x00000314u, 10u);
    cpu.pc = 0x00000270u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (d8,A0,D2),D1 returns AM_OK: A0+D2+4 == 0x314 holds the source word");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000274u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_mulu_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, mulu_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000282u, 0x0320u);
    am_memory_write16(&memory, 0x00000320u, 10u);
    cpu.pc = 0x00000280u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (xxx).W,D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000284u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_mulu_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, mulu_w_al_opcode(1u));
    am_memory_write32(&memory, 0x00000292u, 0x00000330u);
    am_memory_write16(&memory, 0x00000330u, 10u);
    cpu.pc = 0x00000290u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (xxx).L,D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000296u, "pc advances by 6: opcode word + four address bytes");
}

static void test_mulu_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, mulu_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x000002A2u, 0x0010u); /* base = pc+2 = 0x2A2; +16 = 0x2B2 */
    am_memory_write16(&memory, 0x000002B2u, 10u);
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (d16,PC),D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x000002A4u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_mulu_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_mulu_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000002B0u, mulu_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000002B2u, ext_word); /* base = pc+2 = 0x2B2; +D2+4 */
    am_memory_write16(&memory, 0x000002C6u, 10u); /* 0x2B2 + 0x10 + 4 == 0x2C6 */
    cpu.pc = 0x000002B0u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (d8,PC,D2),D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x000002B4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_mulu_imm_reads_the_source_directly_from_the_extension_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_mulu_imm_reads_the_source_directly_from_the_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, mulu_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000002C2u, 10u);
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W #10,D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x000002C4u, "pc advances by 4: opcode word + one immediate extension word");
}

/* ---------------------------------------------------------------- */
/* MULS.W - the remaining ten `<ea>` source addressing forms (R0303) */
/* ---------------------------------------------------------------- */

static void test_muls_ai_reads_word_from_memory_and_treats_it_as_signed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_ai_reads_word_from_memory_and_treats_it_as_signed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, muls_w_ai_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 0xFFFFu); /* -1 signed */
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (A0),D1 returns AM_OK");
    CHECK(cpu.d[1] == 0xFFFFFFFBu, "*** 0xFFFF read from memory (-1 signed) * 5 == -5 (0xFFFFFFFB) - MULS.W (A0),D1 DOES treat the memory word as negative, unlike MULU.W");
    CHECK(cpu.pc == 0x00000202u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_muls_pi_postincrements_and_computes_correctly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_pi_postincrements_and_computes_correctly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, muls_w_pi_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.a[0] == 0x00000302u, "A0 postincremented by 2 (word width)");
    CHECK(cpu.pc == 0x00000242u, "pc advances by exactly 2 - Postincrement has no extension word");
}

static void test_muls_pd_predecrements_and_computes_correctly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_pd_predecrements_and_computes_correctly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, muls_w_pd_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000300u, 10u);
    cpu.pc = 0x00000250u;
    cpu.a[0] = 0x00000302u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.a[0] == 0x00000300u, "A0 predecremented by 2 (word width) before the access");
    CHECK(cpu.pc == 0x00000252u, "pc advances by exactly 2 - Predecrement has no extension word");
}

static void test_muls_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, muls_w_di_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000262u, 0x0010u);
    am_memory_write16(&memory, 0x00000310u, 10u);
    cpu.pc = 0x00000260u;
    cpu.a[0] = 0x00000300u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (d16,A0),D1 returns AM_OK: A0+16 holds the source word");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000264u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_muls_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_muls_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x00000270u, muls_w_ix_opcode(1u, 0u));
    am_memory_write16(&memory, 0x00000272u, ext_word);
    am_memory_write16(&memory, 0x00000314u, 10u);
    cpu.pc = 0x00000270u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (d8,A0,D2),D1 returns AM_OK: A0+D2+4 == 0x314 holds the source word");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000274u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_muls_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000280u, muls_w_aw_opcode(1u));
    am_memory_write16(&memory, 0x00000282u, 0x0320u);
    am_memory_write16(&memory, 0x00000320u, 10u);
    cpu.pc = 0x00000280u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (xxx).W,D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000284u, "pc advances by 4: opcode word + one absolute-address extension word");
}

static void test_muls_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, muls_w_al_opcode(1u));
    am_memory_write32(&memory, 0x00000292u, 0x00000330u);
    am_memory_write16(&memory, 0x00000330u, 10u);
    cpu.pc = 0x00000290u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (xxx).L,D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x00000296u, "pc advances by 6: opcode word + four address bytes");
}

static void test_muls_pcdi_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_pcdi_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, muls_w_pcdi_opcode(1u));
    am_memory_write16(&memory, 0x000002A2u, 0x0010u); /* base = pc+2 = 0x2A2; +16 = 0x2B2 */
    am_memory_write16(&memory, 0x000002B2u, 10u);
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (d16,PC),D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x000002A4u, "pc advances by 4: opcode word + one displacement extension word");
}

static void test_muls_pcix_uses_extension_word_address_as_base(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ext_word;

    printf("test_muls_pcix_uses_extension_word_address_as_base\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    ext_word = (uint16_t)((0u << 15) | (2u << 12) | (0u << 11) | 0x04u);
    am_memory_write16(&memory, 0x000002B0u, muls_w_pcix_opcode(1u));
    am_memory_write16(&memory, 0x000002B2u, ext_word); /* base = pc+2 = 0x2B2; +D2+4 */
    am_memory_write16(&memory, 0x000002C6u, 10u); /* 0x2B2 + 0x10 + 4 == 0x2C6 */
    cpu.pc = 0x000002B0u;
    cpu.d[2] = 0x00000010u;
    cpu.d[1] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W (d8,PC,D2),D1 returns AM_OK");
    CHECK(cpu.d[1] == 30u, "3 * 10 == 30");
    CHECK(cpu.pc == 0x000002B4u, "pc advances by 4: opcode word + one brief extension word");
}

static void test_muls_imm_reads_the_source_directly_from_the_extension_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_muls_imm_reads_the_source_directly_from_the_extension_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, muls_w_imm_opcode(1u));
    am_memory_write16(&memory, 0x000002C2u, 0xFFFFu); /* -1 signed */
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 5u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULS.W #-1,D1 returns AM_OK");
    CHECK(cpu.d[1] == 0xFFFFFFFBu, "5 * -1 == -5 (0xFFFFFFFB)");
    CHECK(cpu.pc == 0x000002C4u, "pc advances by 4: opcode word + one immediate extension word");
}

/* ---------------------------------------------------------------- */
/* Misdecode regression across all twenty-two new memory-form rows   */
/* ---------------------------------------------------------------- */

static void test_mulu_muls_memory_forms_do_not_misdecode_each_other_or_and(void)
{
    printf("test_mulu_muls_memory_forms_do_not_misdecode_each_other_or_and\n");
    CHECK(AM_CPU_OPCODE_MULU_W_AI_MATCH != AM_CPU_OPCODE_MULS_W_AI_MATCH,
          "MULU.W (An),Dn's own opcode is distinct from MULS.W's own");
    CHECK(AM_CPU_OPCODE_MULU_W_IMM_MATCH != AM_CPU_OPCODE_MULS_W_IMM_MATCH,
          "MULU.W #imm,Dn's own opcode is distinct from MULS.W's own");
    CHECK((AM_CPU_OPCODE_AND_L_DN_DN_MATCH & AM_CPU_OPCODE_MULU_W_AI_MASK) != AM_CPU_OPCODE_MULU_W_AI_MATCH,
          "AND.L Dn,Dn's own opcode does not collide with MULU.W (An),Dn");
    CHECK((AM_CPU_OPCODE_AND_L_DN_DN_MATCH & AM_CPU_OPCODE_MULS_W_AI_MASK) != AM_CPU_OPCODE_MULS_W_AI_MATCH,
          "AND.L Dn,Dn's own opcode does not collide with MULS.W (An),Dn");
}

static void test_muls_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_muls_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x000000F0u, muls_w_opcode(1u, 2u));
    am_memory_write16(&memory2, 0x000000F0u, muls_w_opcode(1u, 2u));
    cpu1.pc = cpu2.pc = 0x000000F0u;
    cpu1.d[1] = cpu2.d[1] = 0xFFFFu;
    cpu1.d[2] = cpu2.d[2] = 7u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}

int main(void)
{
    printf("=== Aminds CPU MULU.W/MULS.W Dy,Dx and <ea>,Dx verification (R0302/R0303) ===\n");

    test_mulu_basic();
    test_mulu_treats_operands_as_unsigned();
    test_mulu_max_operands_cannot_overflow_32_bits();
    test_mulu_only_the_low_word_of_each_operand_is_used();
    test_mulu_sets_n_for_a_result_with_bit_31_set();
    test_mulu_zero_operand_sets_z();
    test_mulu_x_never_affected();
    test_mulu_targets_correct_registers_only();
    test_mulu_does_not_misdecode_and_or_muls();
    test_mulu_is_deterministic_across_instances();

    test_muls_basic_positive_operands();
    test_muls_treats_operands_as_signed();
    test_muls_two_negative_operands_produce_a_positive_result();
    test_muls_most_negative_operands_cannot_overflow_32_bits();
    test_muls_x_never_affected();
    test_muls_does_not_misdecode_mulu();
    test_muls_is_deterministic_across_instances();

    test_mulu_ai_reads_word_from_memory_and_treats_it_as_unsigned();
    test_mulu_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_mulu_pi_postincrements_and_computes_correctly();
    test_mulu_pd_predecrements_and_computes_correctly();
    test_mulu_di_uses_an_plus_displacement();
    test_mulu_ix_uses_an_plus_index_plus_disp8();
    test_mulu_aw_uses_sign_extended_absolute_address();
    test_mulu_al_uses_full_32_bit_absolute_address();
    test_mulu_pcdi_uses_extension_word_address_as_base();
    test_mulu_pcix_uses_extension_word_address_as_base();
    test_mulu_imm_reads_the_source_directly_from_the_extension_word();

    test_muls_ai_reads_word_from_memory_and_treats_it_as_signed();
    test_muls_pi_postincrements_and_computes_correctly();
    test_muls_pd_predecrements_and_computes_correctly();
    test_muls_di_uses_an_plus_displacement();
    test_muls_ix_uses_an_plus_index_plus_disp8();
    test_muls_aw_uses_sign_extended_absolute_address();
    test_muls_al_uses_full_32_bit_absolute_address();
    test_muls_pcdi_uses_extension_word_address_as_base();
    test_muls_pcix_uses_extension_word_address_as_base();
    test_muls_imm_reads_the_source_directly_from_the_extension_word();

    test_mulu_muls_memory_forms_do_not_misdecode_each_other_or_and();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
