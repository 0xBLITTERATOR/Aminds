/*
 * test_cpu_clr.c
 *
 * Host-Side Automated Validation for R0006 - CPU Register-Direct
 * Instructions (CLR.L). Same tiny dependency-free [PASS]/[FAIL] style
 * as test_cpu_moveq.c. NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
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

/* Adjacent, legally-defined opcodes near CLR.L's encoding, used to
 * prove the dispatch mask doesn't over-match. */
#define OPCODE_CLR_W_D3 ((uint16_t)(0x4240u | 3u)) /* CLR.W D3 */
#define OPCODE_CLR_B_D3 ((uint16_t)(0x4200u | 3u)) /* CLR.B D3 */
/* CLR.L (A0) - memory destination, mode field = 001 instead of 000. */
#define OPCODE_CLR_L_A0_INDIRECT ((uint16_t)(AM_CPU_OPCODE_CLR_L_MATCH | 0x0008u))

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

static uint16_t clr_l_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_CLR_L_MATCH | reg);
}

static uint16_t clr_b_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_CLR_B_MATCH | reg);
}

static uint16_t clr_w_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_CLR_W_MATCH | reg);
}

static void test_clr_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, clr_l_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CLR.L D4 returns AM_OK");
    CHECK(cpu.d[4] == 0u, "D4 is cleared to 0");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_clr_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, clr_l_opcode(2));
    cpu.pc = 0x00000020u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0u, "D2 is cleared");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_clr_l_n_is_always_clear_and_z_is_always_set(void)
{
    static const uint32_t priors[] = { 0xFFFFFFFFu, 0x80000000u, 0x00000001u, 0x7FFFFFFFu };
    size_t i;

    printf("test_clr_l_n_is_always_clear_and_z_is_always_set\n");
    for (i = 0; i < sizeof(priors) / sizeof(priors[0]); i++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000030u, clr_l_opcode(1));
        cpu.pc = 0x00000030u;
        cpu.d[1] = priors[i];

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear regardless of the prior register value");
        CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set regardless of the prior register value");
    }
}

static void test_clr_l_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_l_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, clr_l_opcode(5));
    cpu.pc = 0x00000040u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_clr_l_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_clr_l_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, clr_l_opcode(0));
    cpu.pc = 0x00000050u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_clr_l_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_clr_l_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, clr_l_opcode(0));
    cpu.pc = 0x00000060u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_clr_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_clr_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, clr_l_opcode(6));
    cpu.pc = 0x00000070u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CLR.L");
}

static void test_clr_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_clr_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000080u, clr_l_opcode(3));
    am_memory_write16(&memory_b, 0x00000080u, clr_l_opcode(3));
    cpu_a.pc = 0x00000080u;
    cpu_b.pc = 0x00000080u;
    cpu_a.d[3] = 0x99999999u;
    cpu_b.d[3] = 0x99999999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CLR.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_clr_l_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_clr_l_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = clr_l_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000090u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000090u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000090u;
    cpu_b.pc = 0x00000090u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000090u + 8u, "pc advances by exactly 2*N after N CLR.L");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CLR.L sequence twice is reproducible");
}

static void test_clr_l_does_not_misdecode_size_variants(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    /* As of R0104, CLR.W and CLR.B are genuinely implemented (their
     * own dedicated test sections below cover them exhaustively) - this
     * legacy R0006 regression test is updated, not deleted, to confirm
     * these adjacent size variants decode to THEIR OWN real effect,
     * not to CLR.L's, rather than continuing to assert the now-obsolete
     * R0006-era "not yet implemented" rejection. */
    printf("test_clr_l_does_not_misdecode_size_variants\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, OPCODE_CLR_W_D3);
    cpu.pc = 0x000000A0u;
    cpu.d[3] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "CLR.W (adjacent size variant) decodes to its own real effect, not CLR.L's");
    CHECK(cpu.d[3] == 0x12340000u, "only D3's own low word is cleared, per CLR.W's own real effect");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, OPCODE_CLR_B_D3);
    cpu.pc = 0x000000B0u;
    cpu.d[3] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "CLR.B (adjacent size variant) decodes to its own real effect, not CLR.L's");
    CHECK(cpu.d[3] == 0x12345600u, "only D3's own low byte is cleared, per CLR.B's own real effect");
}

static void test_clr_l_does_not_misdecode_memory_destination_form(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_clr_l_does_not_misdecode_memory_destination_form\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, OPCODE_CLR_L_A0_INDIRECT);
    cpu.pc = 0x000000C0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "CLR.L (A0) - a memory-destination form (mode field != 0) - is rejected, "
          "not misdecoded as the Dn-direct form");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

/* ===================== CLR.B Dn (R0104) ===================== */

static void test_clr_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, clr_b_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CLR.B D4 returns AM_OK");
    CHECK(cpu.d[4] == 0x12345600u, "D4's low byte is cleared - upper 24 bits untouched");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_clr_b_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_b_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, clr_b_opcode(2));
    cpu.pc = 0x00000020u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0000u, "D2's low byte is cleared, upper bits preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_clr_b_n_is_always_clear_and_z_is_always_set(void)
{
    static const uint32_t priors[] = { 0xFFFFFFFFu, 0x80000000u, 0x00000001u, 0x7FFFFFFFu };
    size_t i;

    printf("test_clr_b_n_is_always_clear_and_z_is_always_set\n");
    for (i = 0; i < sizeof(priors) / sizeof(priors[0]); i++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000030u, clr_b_opcode(1));
        cpu.pc = 0x00000030u;
        cpu.d[1] = priors[i];

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear regardless of the prior register value");
        CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set regardless of the prior register value");
    }
}

static void test_clr_b_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_b_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, clr_b_opcode(5));
    cpu.pc = 0x00000040u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_clr_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_clr_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, clr_b_opcode(6));
    cpu.pc = 0x00000070u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CLR.B");
}

static void test_clr_b_does_not_misdecode_l_w_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_b_does_not_misdecode_l_w_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, clr_l_opcode(3));
    cpu.pc = 0x000000A0u;
    cpu.d[3] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0u, "CLR.L (size field 10) still decodes to its own real effect, unaffected by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, clr_w_opcode(3));
    cpu.pc = 0x000000B0u;
    cpu.d[3] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x12340000u, "CLR.W (size field 01) still decodes to its own real effect, unaffected by this Release's own new size-00 row");
}

static void test_clr_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_clr_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000080u, clr_b_opcode(3));
    am_memory_write16(&memory_b, 0x00000080u, clr_b_opcode(3));
    cpu_a.pc = 0x00000080u;
    cpu_b.pc = 0x00000080u;
    cpu_a.d[3] = 0x99999999u;
    cpu_b.d[3] = 0x99999999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CLR.B with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== CLR.W Dn (R0104) ===================== */

static void test_clr_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, clr_w_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CLR.W D4 returns AM_OK");
    CHECK(cpu.d[4] == 0x12340000u, "D4's low word is cleared - upper 16 bits untouched");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_clr_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, clr_w_opcode(2));
    cpu.pc = 0x00000020u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0000u, "D2's low word is cleared, upper bits preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_clr_w_n_is_always_clear_and_z_is_always_set(void)
{
    static const uint32_t priors[] = { 0xFFFFFFFFu, 0x80000000u, 0x00000001u, 0x7FFFFFFFu };
    size_t i;

    printf("test_clr_w_n_is_always_clear_and_z_is_always_set\n");
    for (i = 0; i < sizeof(priors) / sizeof(priors[0]); i++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};

        am_cpu_init(&cpu);
        am_memory_init(&memory);
        am_memory_write16(&memory, 0x00000030u, clr_w_opcode(1));
        cpu.pc = 0x00000030u;
        cpu.d[1] = priors[i];

        am_cpu_execute_instruction(&cpu, &memory);

        CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear regardless of the prior register value");
        CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set regardless of the prior register value");
    }
}

static void test_clr_w_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_w_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, clr_w_opcode(5));
    cpu.pc = 0x00000040u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_clr_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_clr_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, clr_w_opcode(6));
    cpu.pc = 0x00000070u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CLR.W");
}

static void test_clr_w_does_not_misdecode_l_b_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_clr_w_does_not_misdecode_l_b_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, clr_l_opcode(3));
    cpu.pc = 0x000000A0u;
    cpu.d[3] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0u, "CLR.L (size field 10) still decodes to its own real effect, unaffected by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, clr_b_opcode(3));
    cpu.pc = 0x000000B0u;
    cpu.d[3] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x12345600u, "CLR.B (size field 00) still decodes to its own real effect, unaffected by this Release's own new size-01 row");
}

static void test_clr_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_clr_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000080u, clr_w_opcode(3));
    am_memory_write16(&memory_b, 0x00000080u, clr_w_opcode(3));
    cpu_a.pc = 0x00000080u;
    cpu_b.pc = 0x00000080u;
    cpu_a.d[3] = 0x99999999u;
    cpu_b.d[3] = 0x99999999u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CLR.W with identical starting state "
          "are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds R0006/R0104 CPU Register-Direct Instructions (CLR.L/B/W) verification ===\n\n");

    test_clr_l_basic();
    test_clr_l_targets_correct_register_only();
    test_clr_l_n_is_always_clear_and_z_is_always_set();
    test_clr_l_clears_v_and_c_unconditionally();
    test_clr_l_leaves_x_unaffected_when_set();
    test_clr_l_leaves_x_unaffected_when_clear();
    test_clr_l_leaves_system_byte_unaffected();
    test_clr_l_is_deterministic_across_instances();
    test_clr_l_repeated_n_times_is_reproducible();
    test_clr_l_does_not_misdecode_size_variants();
    test_clr_l_does_not_misdecode_memory_destination_form();

    test_clr_b_basic();
    test_clr_b_targets_correct_register_only();
    test_clr_b_n_is_always_clear_and_z_is_always_set();
    test_clr_b_clears_v_and_c_unconditionally();
    test_clr_b_leaves_system_byte_unaffected();
    test_clr_b_does_not_misdecode_l_w_shapes();
    test_clr_b_is_deterministic_across_instances();

    test_clr_w_basic();
    test_clr_w_targets_correct_register_only();
    test_clr_w_n_is_always_clear_and_z_is_always_set();
    test_clr_w_clears_v_and_c_unconditionally();
    test_clr_w_leaves_system_byte_unaffected();
    test_clr_w_does_not_misdecode_l_b_shapes();
    test_clr_w_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
