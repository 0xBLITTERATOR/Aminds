/*
 * test_cpu_asr.c
 *
 * Host-Side Automated Validation for the ASR mnemonic: R0245 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ASR.L #<data>,Dn (quick-immediate count, `.L` size only) mirrors
 * ASL's own R0245 shape. V is ALWAYS CLEAR (arithmetic right shift
 * can never overflow, confirmed via Musashi's own `asr,32,s`
 * handler). X = C = the last bit shifted out of the bottom - bit
 * (data-1) of the ORIGINAL value. The result is computed as an
 * explicit, portable sign-extending right shift.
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

static uint16_t asr_l_opcode(unsigned data, unsigned dst)
{
    unsigned field = (data == 8u) ? 0u : data;
    return (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (field << 9) | dst);
}

static void test_asr_l_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 8u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ASR.L #1,D0 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word for the quick-count register form");
}

static void test_asr_l_computes_basic_shift(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_computes_basic_shift\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, asr_l_opcode(3u, 0u));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 40u; /* 40 >> 3 = 5 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 5u, "D0 = 40 >> 3 = 5 (positive value, no sign-extension needed)");
}

static void test_asr_l_data_field_zero_means_eight(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_data_field_zero_means_eight\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (0u << 9) | 0u));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 256u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u, "*** field value 0 means shift count 8: 256 >> 8 = 1, matching ASL's own R0245 convention");
}

static void test_asr_l_sign_extends_negative_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_sign_extends_negative_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x80000000u; /* the most negative 32-bit value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xC0000000u,
          "*** SIGN-EXTENSION: 0x80000000 >> 1 = 0xC0000000 - the vacated top bit is filled with the "
          "ORIGINAL sign bit (1), not zero");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the sign-extended result is still negative");
}

static void test_asr_l_v_is_always_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_v_is_always_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x80000001u;
    cpu.sr = AM_CPU_SR_V; /* poison V beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "*** V is ALWAYS CLEAR for ASR - arithmetic right shift can never overflow, unlike ASL");
}

static void test_asr_l_sets_carry_from_last_bit_shifted_out(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_sets_carry_from_last_bit_shifted_out\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000060u;
    cpu.d[0] = 0x80000001u; /* bit 0 is set - the last bit shifted out for a 1-bit shift */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: bit 0 (the last bit shifted out) was 1");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X mirrors C");
}

static void test_asr_l_clears_carry_when_shifted_out_bit_is_zero(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_clears_carry_when_shifted_out_bit_is_zero\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000070u;
    cpu.d[0] = 0x80000000u; /* bit 0 is clear */
    cpu.sr = (uint16_t)(AM_CPU_SR_C | AM_CPU_SR_X); /* poison C/X beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: bit 0 was 0");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X mirrors C");
}

static void test_asr_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, asr_l_opcode(1u, 3u));
    cpu.pc = 0x00000080u;
    poison_registers(&cpu);
    cpu.d[3] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 5u, "D3 = 10 >> 1 = 5");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_asr_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_asr_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, asr_l_opcode(1u, 0u));
    cpu.pc = 0x00000090u;
    cpu.d[0] = 8u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_asr_l_does_not_misdecode_asl_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_asr_l_does_not_misdecode_asl_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (1u << 9) | 0u));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 8u, "an ASL-shaped opcode (bit 8 = 1) is decoded as ASL's own real effect (4 << 1 = 8), "
          "not ASR's own right shift - ASR.L's mask never matches this opcode");
}

static void test_asr_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_asr_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, asr_l_opcode(2u, 1u));
    am_memory_write16(&memory_b, 0x000000B0u, asr_l_opcode(2u, 1u));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[1] = 28u;
    cpu_b.d[1] = 28u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ASR.L #<data>,Dn with identical starting state are byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Shift/Rotate verification "
           "(R0245: ASR.L #<data>,Dn - quick-immediate count, register form) ===\n\n");

    test_asr_l_returns_ok_and_advances_pc();
    test_asr_l_computes_basic_shift();
    test_asr_l_data_field_zero_means_eight();
    test_asr_l_sign_extends_negative_value();
    test_asr_l_v_is_always_clear();
    test_asr_l_sets_carry_from_last_bit_shifted_out();
    test_asr_l_clears_carry_when_shifted_out_bit_is_zero();
    test_asr_l_targets_correct_register_only();
    test_asr_l_leaves_system_byte_unaffected();
    test_asr_l_does_not_misdecode_asl_shaped_opcode();
    test_asr_l_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("\n=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("\n=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
