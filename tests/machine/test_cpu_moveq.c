/*
 * test_cpu_moveq.c
 *
 * Host-Side Automated Validation for R0005 - CPU Instruction Decoding
 * (MOVEQ). Same tiny dependency-free [PASS]/[FAIL] style as
 * test_cpu_instruction_cycle.c, which this file deliberately does NOT
 * modify or duplicate: NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered there.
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

/* CCR bit 4 (X). No public AM_CPU_SR_X constant exists yet - it is
 * deliberately deferred in am_cpu.h until an instruction actually
 * reads or writes it. Used here, as a local literal, only to prove
 * MOVEQ leaves this bit alone regardless of its value either way. */
#define TEST_SR_BIT_X ((uint16_t)0x0010u)

/* MOVEQ #imm,Dn opcode builder: 0111 rrr0 dddddddd. */
static uint16_t moveq_opcode(unsigned reg, uint8_t imm8)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVEQ_MATCH | ((uint16_t)reg << 9) | imm8);
}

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

static void test_moveq_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, moveq_opcode(5, 5)); /* MOVEQ #5,D5 = 0x7A05 */
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVEQ #5,D5 returns AM_OK");
    CHECK(cpu.d[5] == 5u, "D5 receives the immediate value 5");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_moveq_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, moveq_opcode(3, 7)); /* MOVEQ #7,D3 */
    cpu.pc = 0x00000020u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 7u, "D3 receives the immediate value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[2] == 0xDEAD0002u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du,
          "usp and ssp are unchanged");
}

static void test_moveq_sign_extension_positive_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_sign_extension_positive_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, moveq_opcode(2, 0x7Fu)); /* MOVEQ #127,D2 */
    cpu.pc = 0x00000030u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x0000007Fu, "MOVEQ #127,D2 yields 0x0000007F");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a positive result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_moveq_sign_extension_negative_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_sign_extension_negative_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, moveq_opcode(2, 0x80u)); /* MOVEQ #-128,D2 */
    cpu.pc = 0x00000040u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xFFFFFF80u, "MOVEQ #-128,D2 yields 0xFFFFFF80 (sign-extended)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_moveq_zero_sets_z_flag(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_zero_sets_z_flag\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, moveq_opcode(4, 0x00u)); /* MOVEQ #0,D4 */
    cpu.pc = 0x00000050u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0u, "MOVEQ #0,D4 yields 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_moveq_negative_one_sign_extends_not_zero_extends(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_negative_one_sign_extends_not_zero_extends\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, moveq_opcode(7, 0xFFu)); /* MOVEQ #-1,D7 */
    cpu.pc = 0x00000060u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0xFFFFFFFFu,
          "MOVEQ #-1,D7 yields 0xFFFFFFFF, proving sign- not zero-extension");
}

static void test_moveq_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, moveq_opcode(1, 0x80u)); /* MOVEQ #-128,D1 */
    cpu.pc = 0x00000070u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C); /* poison V and C to 1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared regardless of prior state");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared regardless of prior state");
}

static void test_moveq_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, moveq_opcode(0, 1));
    cpu.pc = 0x00000080u;
    cpu.sr = TEST_SR_BIT_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & TEST_SR_BIT_X) != 0u, "X stays set when it started set");
}

static void test_moveq_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_moveq_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, moveq_opcode(0, 1));
    cpu.pc = 0x00000090u;
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & TEST_SR_BIT_X) == 0u, "X stays clear when it started clear");
}

static void test_moveq_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_moveq_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, moveq_opcode(6, 9));
    cpu.pc = 0x000000A0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVEQ");
}

static void test_moveq_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_moveq_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, moveq_opcode(4, 0x9Cu));
    am_memory_write16(&memory_b, 0x000000B0u, moveq_opcode(4, 0x9Cu));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVEQs with identical starting state "
          "are byte-for-byte identical");
}

static void test_moveq_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_moveq_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = moveq_opcode((unsigned)i, (uint8_t)(i * 10));
        am_memory_write16(&memory_a, 0x000000C0u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x000000C0u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x000000C0u;
    cpu_b.pc = 0x000000C0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x000000C0u + 8u, "pc advances by exactly 2*N after N MOVEQs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVEQ sequence twice is reproducible");
}

static void test_bit8_set_is_not_misdecoded_as_moveq(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    uint16_t bad_opcode = (uint16_t)(AM_CPU_OPCODE_MOVEQ_MATCH | 0x0100u | 5u); /* 0x7105 */

    printf("test_bit8_set_is_not_misdecoded_as_moveq\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, bad_opcode);
    cpu.pc = 0x000000D0u;
    before = cpu;

    /* R0402 / ADR-0021: "rejected" became "raises Illegal Instruction".
     * The property under test is unchanged and is now asserted more
     * sharply - MOVEQ requires bit 8 clear, so 0x7105 is one of the
     * 1,952 line-7 encodings no MC68000 decodes, and what matters is
     * that it does not silently become MOVEQ #5,D0. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK
              && cpu.ssp == before.ssp - 6u,
          "an opcode in the 0111 nibble with bit 8 set (0x7105) raises Illegal "
          "Instruction, not silently decoded as MOVEQ");
    CHECK(memcmp(before.d, cpu.d, sizeof(cpu.d)) == 0,
          "*** and D0 is untouched - a misdecode as MOVEQ #5,D0 would have "
          "written 5 there, which is exactly what this test exists to catch");
}

int main(void)
{
    printf("=== Aminds R0005 CPU Instruction Decoding (MOVEQ) verification ===\n\n");

    test_moveq_basic();
    test_moveq_targets_correct_register_only();
    test_moveq_sign_extension_positive_boundary();
    test_moveq_sign_extension_negative_boundary();
    test_moveq_zero_sets_z_flag();
    test_moveq_negative_one_sign_extends_not_zero_extends();
    test_moveq_clears_v_and_c_unconditionally();
    test_moveq_leaves_x_unaffected_when_set();
    test_moveq_leaves_x_unaffected_when_clear();
    test_moveq_leaves_system_byte_unaffected();
    test_moveq_is_deterministic_across_instances();
    test_moveq_repeated_n_times_is_reproducible();
    test_bit8_set_is_not_misdecoded_as_moveq();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
