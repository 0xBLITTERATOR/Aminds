/*
 * test_cpu_not.c
 *
 * Host-Side Automated Validation for R0006 - CPU Register-Direct
 * Instructions (NOT.L). Same tiny dependency-free [PASS]/[FAIL] style
 * as test_cpu_moveq.c. NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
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

#define OPCODE_NOT_W_D3 ((uint16_t)(0x4640u | 3u)) /* NOT.W D3 */
#define OPCODE_NOT_B_D3 ((uint16_t)(0x4600u | 3u)) /* NOT.B D3 */
/* NOT.L (A0) - memory destination, mode field = 001 instead of 000. */
#define OPCODE_NOT_L_A0_INDIRECT ((uint16_t)(AM_CPU_OPCODE_NOT_L_MATCH | 0x0008u))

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

static uint16_t not_l_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_NOT_L_MATCH | reg);
}

static uint16_t not_b_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_NOT_B_MATCH | reg);
}

static uint16_t not_w_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_NOT_W_MATCH | reg);
}

static void test_not_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, not_l_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x00000000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L D4 returns AM_OK");
    CHECK(cpu.d[4] == 0xFFFFFFFFu, "D4's bits are all complemented");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_not_l_complements_all_bits(void)
{
    static const struct { uint32_t input; uint32_t expected; } cases[] = {
        { 0x00000000u, 0xFFFFFFFFu },
        { 0xFFFFFFFFu, 0x00000000u },
        { 0xAAAAAAAAu, 0x55555555u },
        { 0x80000000u, 0x7FFFFFFFu },
    };
    size_t i;

    printf("test_not_l_complements_all_bits\n");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000020u, not_l_opcode(2));
        cpu.pc = 0x00000020u;
        cpu.d[2] = cases[i].input;

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK(cpu.d[2] == cases[i].expected,
              "NOT.L produces the genuine bitwise complement, not e.g. arithmetic negation");
    }
}

static void test_not_l_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, not_l_opcode(5));
    cpu.pc = 0x00000030u;
    cpu.d[5] = 0x7FFFFFFFu; /* complement is 0x80000000, N=1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the complemented result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_not_l_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, not_l_opcode(5));
    cpu.pc = 0x00000040u;
    cpu.d[5] = 0xFFFFFFFFu; /* complement is 0x00000000, Z=1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the complemented result is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_not_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, not_l_opcode(2));
    cpu.pc = 0x00000050u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == (uint32_t)~0xDEAD0002u, "D2 is complemented");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_not_l_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, not_l_opcode(1));
    cpu.pc = 0x00000060u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_not_l_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_not_l_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, not_l_opcode(0));
    cpu.pc = 0x00000070u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_not_l_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_not_l_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, not_l_opcode(0));
    cpu.pc = 0x00000080u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_not_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_not_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, not_l_opcode(6));
    cpu.pc = 0x00000090u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by NOT.L");
}

static void test_not_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_not_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000A0u, not_l_opcode(3));
    am_memory_write16(&memory_b, 0x000000A0u, not_l_opcode(3));
    cpu_a.pc = 0x000000A0u;
    cpu_b.pc = 0x000000A0u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed NOT.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_not_l_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_not_l_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = not_l_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x000000B0u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x000000B0u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x000000B0u + 8u, "pc advances by exactly 2*N after N NOT.L");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction NOT.L sequence twice is reproducible");
}

static void test_not_l_does_not_misdecode_size_variants(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    /* As of R0104, NOT.W and NOT.B are genuinely implemented (their
     * own dedicated test sections below cover them exhaustively) - this
     * legacy R0006 regression test is updated, not deleted, to confirm
     * these adjacent size variants decode to THEIR OWN real effect,
     * not to NOT.L's, rather than continuing to assert the now-obsolete
     * R0006-era "not yet implemented" rejection. */
    printf("test_not_l_does_not_misdecode_size_variants\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, OPCODE_NOT_W_D3);
    cpu.pc = 0x000000C0u;
    cpu.d[3] = 0x12340000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "NOT.W (adjacent size variant) decodes to its own real effect, not NOT.L's");
    CHECK(cpu.d[3] == 0x1234FFFFu, "only D3's own low word is complemented, per NOT.W's own real effect");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, OPCODE_NOT_B_D3);
    cpu.pc = 0x000000D0u;
    cpu.d[3] = 0x12345600u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "NOT.B (adjacent size variant) decodes to its own real effect, not NOT.L's");
    CHECK(cpu.d[3] == 0x123456FFu, "only D3's own low byte is complemented, per NOT.B's own real effect");
}

static void test_not_l_does_not_misdecode_memory_destination_form(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_not_l_does_not_misdecode_memory_destination_form\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, OPCODE_NOT_L_A0_INDIRECT);
    cpu.pc = 0x000000E0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK
              && cpu.ssp == before.ssp - 6u,
          "NOT.L (A0) - a memory-destination form (mode field != 0) - is rejected, "
          "not misdecoded as the Dn-direct form");
    CHECK(memcmp(before.d, cpu.d, sizeof(cpu.d)) == 0
              && memcmp(before.a, cpu.a, sizeof(cpu.a)) == 0,
              "*** R0402: no data or address register moved. The whole-CPU comparison this "
          "replaced cannot hold any more - ADR-0021 raises Illegal Instruction, which "
          "necessarily writes pc, sr and ssp. What the test is FOR survives: the "
          "encoding is not misdecoded as something that would have written a register");
}

/* ===================== NOT.B Dn (R0104) ===================== */

static void test_not_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, not_b_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345600u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.B D4 returns AM_OK");
    CHECK(cpu.d[4] == 0x123456FFu, "D4's low byte is complemented - upper 24 bits untouched");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_not_b_complements_all_bits(void)
{
    static const struct { uint32_t input; uint8_t expected; } cases[] = {
        { 0x00000000u, 0xFFu },
        { 0x000000FFu, 0x00u },
        { 0x000000AAu, 0x55u },
        { 0x00000080u, 0x7Fu },
    };
    size_t i;

    printf("test_not_b_complements_all_bits\n");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000020u, not_b_opcode(2));
        cpu.pc = 0x00000020u;
        cpu.d[2] = cases[i].input;

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK((cpu.d[2] & 0x000000FFu) == cases[i].expected,
              "NOT.B produces the genuine bitwise complement of the low byte only");
    }
}

static void test_not_b_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_b_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, not_b_opcode(5));
    cpu.pc = 0x00000030u;
    cpu.d[5] = 0x0000007Fu; /* complement is 0x80, N=1 at byte width */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the complemented byte result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_not_b_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_b_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, not_b_opcode(5));
    cpu.pc = 0x00000040u;
    cpu.d[5] = 0x000000FFu; /* complement is 0x00, Z=1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the complemented byte result is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_not_b_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_b_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, not_b_opcode(2));
    cpu.pc = 0x00000050u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[2] & 0x000000FFu) == (uint8_t)~0x02u, "D2's low byte is complemented");
    CHECK((cpu.d[2] & 0xFFFFFF00u) == 0xDEAD0000u, "D2's own upper 24 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_not_b_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_b_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, not_b_opcode(1));
    cpu.pc = 0x00000060u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_not_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_not_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, not_b_opcode(6));
    cpu.pc = 0x00000090u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by NOT.B");
}

static void test_not_b_does_not_misdecode_l_w_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_b_does_not_misdecode_l_w_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, not_l_opcode(3));
    cpu.pc = 0x000000C0u;
    cpu.d[3] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0xFFFFFFFFu, "NOT.L (size field 10) still decodes to its own real effect, unaffected by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, not_w_opcode(3));
    cpu.pc = 0x000000D0u;
    cpu.d[3] = 0x12340000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x1234FFFFu, "NOT.W (size field 01) still decodes to its own real effect, unaffected by this Release's own new size-00 row");
}

static void test_not_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_not_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000E0u, not_b_opcode(3));
    am_memory_write16(&memory_b, 0x000000E0u, not_b_opcode(3));
    cpu_a.pc = 0x000000E0u;
    cpu_b.pc = 0x000000E0u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed NOT.B with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== NOT.W Dn (R0104) ===================== */

static void test_not_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, not_w_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12340000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.W D4 returns AM_OK");
    CHECK(cpu.d[4] == 0x1234FFFFu, "D4's low word is complemented - upper 16 bits untouched");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_not_w_complements_all_bits(void)
{
    static const struct { uint32_t input; uint16_t expected; } cases[] = {
        { 0x00000000u, 0xFFFFu },
        { 0x0000FFFFu, 0x0000u },
        { 0x0000AAAAu, 0x5555u },
        { 0x00008000u, 0x7FFFu },
    };
    size_t i;

    printf("test_not_w_complements_all_bits\n");
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000020u, not_w_opcode(2));
        cpu.pc = 0x00000020u;
        cpu.d[2] = cases[i].input;

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK((cpu.d[2] & 0x0000FFFFu) == cases[i].expected,
              "NOT.W produces the genuine bitwise complement of the low word only");
    }
}

static void test_not_w_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_w_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, not_w_opcode(5));
    cpu.pc = 0x00000030u;
    cpu.d[5] = 0x00007FFFu; /* complement is 0x8000, N=1 at word width */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the complemented word result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_not_w_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_w_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, not_w_opcode(5));
    cpu.pc = 0x00000040u;
    cpu.d[5] = 0x0000FFFFu; /* complement is 0x0000, Z=1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the complemented word result is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_not_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, not_w_opcode(2));
    cpu.pc = 0x00000050u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[2] & 0x0000FFFFu) == (uint16_t)~0x0002u, "D2's low word is complemented");
    CHECK((cpu.d[2] & 0xFFFF0000u) == 0xDEAD0000u, "D2's own upper 16 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_not_w_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_w_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, not_w_opcode(1));
    cpu.pc = 0x00000060u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_not_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_not_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, not_w_opcode(6));
    cpu.pc = 0x00000090u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by NOT.W");
}

static void test_not_w_does_not_misdecode_l_b_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_w_does_not_misdecode_l_b_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, not_l_opcode(3));
    cpu.pc = 0x000000C0u;
    cpu.d[3] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0xFFFFFFFFu, "NOT.L (size field 10) still decodes to its own real effect, unaffected by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, not_b_opcode(3));
    cpu.pc = 0x000000D0u;
    cpu.d[3] = 0x12345600u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x123456FFu, "NOT.B (size field 00) still decodes to its own real effect, unaffected by this Release's own new size-01 row");
}

static void test_not_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_not_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000E0u, not_w_opcode(3));
    am_memory_write16(&memory_b, 0x000000E0u, not_w_opcode(3));
    cpu_a.pc = 0x000000E0u;
    cpu_b.pc = 0x000000E0u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed NOT.W with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== NOT.B/.W/.L <ea> memory forms (R0264) ===================== */

static uint16_t not_b_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_NOT_B_AI_MATCH | reg_an); }
static uint16_t not_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_NOT_W_AI_MATCH | reg_an); }
static uint16_t not_l_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_NOT_L_AI_MATCH | reg_an); }
static uint16_t not_l_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_NOT_L_PI_MATCH | reg_an); }
static uint16_t not_l_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_NOT_L_PD_MATCH | reg_an); }
static uint16_t not_l_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_NOT_L_DI_MATCH | reg_an); }
static uint16_t not_l_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_NOT_L_IX_MATCH | reg_an); }
static uint16_t not_l_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_NOT_L_AW_MATCH; }
static uint16_t not_l_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_NOT_L_AL_MATCH; }

static void test_not_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, not_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L (A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000102u, "pc advances by exactly 2 - Address Register Indirect has no extension word");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFFFFFFu, "the memory long word is bitwise-complemented");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_not_l_ai_complements_all_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_ai_complements_all_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, not_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x0F0F0F0Fu);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xF0F0F0F0u, "every bit is inverted");
}

static void test_not_l_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, not_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000000u); /* complement is 0xFFFFFFFF, top bit set */
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the complement's own top bit is set");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear: the complement is nonzero");
}

static void test_not_l_ai_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_ai_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, not_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0xFFFFFFFFu); /* complement is 0x00000000 */
    cpu.pc = 0x00000130u;
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: the complement is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
}

static void test_not_l_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, not_l_ai_opcode(0u));
    cpu.pc = 0x00000140u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_not_l_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_not_l_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, not_l_ai_opcode(0u));
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_not_l_ai_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_not_l_ai_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, not_l_ai_opcode(0u));
    cpu.pc = 0x00000160u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_not_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_not_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, not_l_ai_opcode(0u));
    cpu.pc = 0x00000170u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by NOT.L (An)");
}

static void test_not_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_not_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, not_l_ai_opcode(0u));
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

static void test_not_l_ai_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_not_l_ai_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, not_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    am_memory_write8(&memory, 0x000002FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000304u, 0xBBu);
    cpu.pc = 0x00000190u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002FFu, &before_byte);
    am_memory_read8(&memory, 0x00000304u, &after_byte);
    CHECK(before_byte == 0xAAu, "the byte immediately before the target long word is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target long word is untouched");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[1] == 0xBEEF0001u && cpu.a[6] == 0xBEEF0006u, "every other A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_not_l_ai_does_not_misdecode_dn_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_not_l_ai_does_not_misdecode_dn_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, not_l_opcode(3)); /* R0006's own real NOT.L Dn shape (mode 000) */
    cpu.pc = 0x000001A0u;
    cpu.d[3] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0xFFFFFFFFu, "the Dn-shaped opcode still decodes through its OWN handler (register, "
          "not memory), unaffected by this Release's own new mode-010 row");
}

static void test_not_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_not_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000001B0u, not_l_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x000001B0u, not_l_ai_opcode(0u));
    am_memory_write32(&memory_a, 0x00000300u, 0x99999999u);
    am_memory_write32(&memory_b, 0x00000300u, 0x99999999u);
    cpu_a.pc = 0x000001B0u;
    cpu_b.pc = 0x000001B0u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed NOT.L (An) with identical starting state are byte-for-byte identical");
}

static void test_not_l_pi_complements_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_pi_complements_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, not_l_pi_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    cpu.pc = 0x000001C0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L (A0)+ returns AM_OK");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFFFFFFu, "the memory long word is complemented");
    CHECK(cpu.a[0] == 0x00000304u, "A0 is postincremented by 4 (long size)");
}

static void test_not_l_pd_predecrements_and_complements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_pd_predecrements_and_complements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, not_l_pd_opcode(0u));
    am_memory_write32(&memory, 0x000002FCu, 0x00000000u);
    cpu.pc = 0x000001D0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L -(A0) returns AM_OK");
    am_memory_read32(&memory, 0x000002FCu, &after);
    CHECK(after == 0xFFFFFFFFu, "the memory long word is complemented");
    CHECK(cpu.a[0] == 0x000002FCu, "A0 is predecremented by 4 (long size) BEFORE the read/write");
}

static void test_not_l_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, not_l_di_opcode(0u));
    am_memory_write16(&memory, 0x000001E2u, 0x0010u);
    am_memory_write32(&memory, 0x00000310u, 0x00000000u);
    cpu.pc = 0x000001E0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L (16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001E4u, "pc advances by exactly 4");
    am_memory_read32(&memory, 0x00000310u, &after);
    CHECK(after == 0xFFFFFFFFu, "address = A0(0x300) + 16 = 0x310, complemented");
}

static void test_not_l_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, not_l_ix_opcode(0u));
    am_memory_write16(&memory, 0x000001F2u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 0x00000000u);
    cpu.pc = 0x000001F0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L (4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001F4u, "pc advances by exactly 4");
    am_memory_read32(&memory, 0x00000314u, &after);
    CHECK(after == 0xFFFFFFFFu, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, complemented");
}

static void test_not_l_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, not_l_aw_opcode());
    am_memory_write16(&memory, 0x00000202u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    cpu.pc = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L ($300).W returns AM_OK");
    CHECK(cpu.pc == 0x00000204u, "pc advances by exactly 4");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFFFFFFu, "complemented");
}

static void test_not_l_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_not_l_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, not_l_al_opcode());
    am_memory_write32(&memory, 0x00000212u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    cpu.pc = 0x00000210u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.L ($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x00000216u, "pc advances by exactly 6");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFFFFFFu, "complemented");
}

static void test_not_b_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_not_b_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, not_b_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0x0Fu);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.B (A0) returns AM_OK");
    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0xF0u, "the memory byte is bitwise-complemented");
}

static void test_not_b_ai_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after_l;
    uint16_t after_w;

    printf("test_not_b_ai_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, not_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000300u, &after_l);
    CHECK(after_l == 0xFFFFFFFFu, "NOT.L (An) (size field 10) still decodes to its own real effect, "
          "unaffected by this Release's own new size-00 AI row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, not_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x0000u);
    cpu.pc = 0x00000240u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &after_w);
    CHECK(after_w == 0xFFFFu, "NOT.W (An) (size field 01) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 AI row");
}

static void test_not_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_not_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, not_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000300u, 0x00FFu);
    cpu.pc = 0x00000250u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOT.W (A0) returns AM_OK");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0xFF00u, "the memory word is bitwise-complemented");
}

static void test_not_w_ai_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after_l;
    uint8_t after_b;

    printf("test_not_w_ai_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, not_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000300u, 0x00000000u);
    cpu.pc = 0x00000260u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000300u, &after_l);
    CHECK(after_l == 0xFFFFFFFFu, "NOT.L (An) (size field 10) still decodes to its own real effect, "
          "unaffected by this Release's own new size-01 AI row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000270u, not_b_ai_opcode(0u));
    am_memory_write8(&memory, 0x00000300u, 0x00u);
    cpu.pc = 0x00000270u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read8(&memory, 0x00000300u, &after_b);
    CHECK(after_b == 0xFFu, "NOT.B (An) (size field 00) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 AI row");
}

int main(void)
{
    printf("=== Aminds R0006/R0104/R0264 CPU Register-Direct & Memory-Form Instructions (NOT.L/B/W) verification ===\n\n");

    test_not_l_basic();
    test_not_l_complements_all_bits();
    test_not_l_sets_n_for_negative_result();
    test_not_l_sets_z_for_zero_result();
    test_not_l_targets_correct_register_only();
    test_not_l_clears_v_and_c_unconditionally();
    test_not_l_leaves_x_unaffected_when_set();
    test_not_l_leaves_x_unaffected_when_clear();
    test_not_l_leaves_system_byte_unaffected();
    test_not_l_is_deterministic_across_instances();
    test_not_l_repeated_n_times_is_reproducible();
    test_not_l_does_not_misdecode_size_variants();
    test_not_l_does_not_misdecode_memory_destination_form();

    test_not_b_basic();
    test_not_b_complements_all_bits();
    test_not_b_sets_n_for_negative_result();
    test_not_b_sets_z_for_zero_result();
    test_not_b_targets_correct_register_only();
    test_not_b_clears_v_and_c_unconditionally();
    test_not_b_leaves_system_byte_unaffected();
    test_not_b_does_not_misdecode_l_w_shapes();
    test_not_b_is_deterministic_across_instances();

    test_not_w_basic();
    test_not_w_complements_all_bits();
    test_not_w_sets_n_for_negative_result();
    test_not_w_sets_z_for_zero_result();
    test_not_w_targets_correct_register_only();
    test_not_w_clears_v_and_c_unconditionally();
    test_not_w_leaves_system_byte_unaffected();
    test_not_w_does_not_misdecode_l_b_shapes();
    test_not_w_is_deterministic_across_instances();

    test_not_l_ai_basic();
    test_not_l_ai_complements_all_bits();
    test_not_l_ai_sets_n_for_negative_result();
    test_not_l_ai_sets_z_for_zero_result();
    test_not_l_ai_clears_v_and_c_unconditionally();
    test_not_l_ai_leaves_x_unaffected_when_set();
    test_not_l_ai_leaves_x_unaffected_when_clear();
    test_not_l_ai_leaves_system_byte_unaffected();
    test_not_l_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_not_l_ai_targets_correct_memory_only();
    test_not_l_ai_does_not_misdecode_dn_form_shape();
    test_not_l_ai_is_deterministic_across_instances();
    test_not_l_pi_complements_and_postincrements();
    test_not_l_pd_predecrements_and_complements();
    test_not_l_di_uses_an_plus_displacement();
    test_not_l_ix_uses_an_plus_index_plus_disp8();
    test_not_l_aw_uses_sign_extended_absolute_address();
    test_not_l_al_uses_full_32_bit_absolute_address();

    test_not_b_ai_basic();
    test_not_b_ai_does_not_misdecode_w_l_shapes();

    test_not_w_ai_basic();
    test_not_w_ai_does_not_misdecode_b_l_shapes();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
