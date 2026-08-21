/*
 * test_cpu_asl.c
 *
 * Host-Side Automated Validation for the ASL mnemonic: R0245 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ASL.L #<data>,Dn (quick-immediate count, `.L` size only) opens the
 * Shift/Rotate family. X = C = the last bit shifted out of the top;
 * V is set unless the top (data+1) bits of the ORIGINAL value are all
 * identical (the sign bit changed at some point during the shift) -
 * re-derived from Musashi's own `asl,32,s` handler, not assumed from
 * any prior arithmetic mnemonic's own CCR shape. Unlike ADDQ, V and C
 * CAN both be set together for ASL.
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

/* data: the real quick shift-count VALUE (1-8), not the raw 3-bit
 * field - a field value of 0 means 8, matching ADDQ's own R0225
 * convention exactly. */
static uint16_t asl_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (field << 9) | dst);
}

static void test_asl_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 1u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASL.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
}

static void test_asl_l_computes_basic_shift(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_computes_basic_shift\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, asl_l_opcode(3u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 5u; /* 5 << 3 = 40 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 40u, "D0 = 5 << 3 = 40");
}

static void test_asl_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 256u, "*** field value 0 means shift count 8: 1 << 8 = 256, matching ADDQ's own R0225 convention");
}

static void test_asl_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, asl_l_opcode(1u, 3u));
    cpu.pc = 0x00000040u;
    poison_registers(&cpu);
    cpu.d[3] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 10u, "D3 = 5 << 1 = 10");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asl_l_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x40000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "0x40000000 << 1 = 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
}

static void test_asl_l_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00000000u, "0x80000000 << 1 = 0 (the top bit shifts entirely out)");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set");
}

static void test_asl_l_v_and_c_can_both_be_set_together(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_v_and_c_can_both_be_set_together\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 31 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "*** V is ALSO set: the sign changed from negative (0x80000000) to zero/non-negative during "
          "the shift - UNLIKE ADDQ, V and C CAN both be set together for ASL");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
}

static void test_asl_l_v_clear_when_sign_stable(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_v_clear_when_sign_stable\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000080u;
    cpu.d[0] = 0xC0000000u; /* top two bits both 1: sign stays negative throughout the single shift */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x80000000u, "0xC0000000 << 1 = 0x80000000 (still negative)");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: the sign bit never changed during the shift");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 31 was 1");
}

static void test_asl_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asl_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, asl_l_opcode(1u, 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_asl_l_does_not_misdecode_asr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asl_l_does_not_misdecode_asr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 8u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 4u, "an ASR-shaped opcode (bit 8 = 0) is decoded as ASR's own real effect (8 >> 1 = 4), "
          "not ASL's own left shift - ASL.L's mask never matches this opcode");
}

static void test_asl_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asl_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, asl_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000B0u, asl_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[1] = 7u;
    cpu_b.d[1] = 7u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASL.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0245: ASL.L #<data>,Dn - quick-immediate count, register form) ===\n\n");

    test_asl_l_returns_ok_and_advances_pc();
    test_asl_l_computes_basic_shift();
    test_asl_l_data_field_zero_means_eight();
    test_asl_l_targets_correct_register_only();
    test_asl_l_sets_n_for_negative_result();
    test_asl_l_sets_z_for_exact_zero_result();
    test_asl_l_v_and_c_can_both_be_set_together();
    test_asl_l_v_clear_when_sign_stable();
    test_asl_l_leaves_system_byte_unaffected();
    test_asl_l_does_not_misdecode_asr_shaped_opcode();
    test_asl_l_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
