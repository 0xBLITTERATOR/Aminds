/*
 * test_cpu_ext.c
 *
 * Host-Side Automated Validation for R0007 - CPU Sign Extension
 * (EXT.W, EXT.L). Same tiny dependency-free [PASS]/[FAIL] style as
 * test_cpu_swap.c. NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * One combined file, not one per opcode: EXT.W and EXT.L are a single
 * Motorola mnemonic at two sizes, share setup helpers, and need a
 * cross-form misdecode test (with SWAP) that is most natural living
 * in one place - see
 * releases/R0007_CPU_Sign_Extension/R0007_CPU_Sign_Extension.md.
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

static uint16_t ext_w_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_EXT_W_MATCH | reg);
}

static uint16_t ext_l_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_EXT_L_MATCH | reg);
}

/* ===================== EXT.W ===================== */

static void test_ext_w_sign_extends_positive_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_sign_extends_positive_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, ext_w_opcode(3));
    cpu.pc = 0x00000010u;
    cpu.d[3] = 0x00000042u; /* low byte 0x42, bit 7 clear */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EXT.W D3 returns AM_OK");
    CHECK(cpu.d[3] == 0x00000042u, "positive byte 0x42 sign-extends to word 0x0042");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_ext_w_sign_extends_negative_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_sign_extends_negative_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, ext_w_opcode(3));
    cpu.pc = 0x00000020u;
    cpu.d[3] = 0x000000FFu; /* low byte 0xFF, bit 7 set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x0000FFFFu,
          "negative byte 0xFF sign-extends to word 0xFFFF, proving sign- not zero-extension");
}

static void test_ext_w_preserves_upper_word_exactly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_preserves_upper_word_exactly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, ext_w_opcode(2));
    cpu.pc = 0x00000030u;
    cpu.d[2] = 0xBEEF00FFu; /* distinctive upper word, low byte 0xFF */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xBEEFFFFFu,
          "the upper word (0xBEEF) survives byte-for-byte; only the low word changes");
}

static void test_ext_w_sets_n_for_negative_word_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_sets_n_for_negative_word_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, ext_w_opcode(1));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0x00000080u; /* byte 0x80 -> word 0xFF80, N=1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the word result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_ext_w_sets_z_for_zero_word_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_sets_z_for_zero_word_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, ext_w_opcode(1));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the word result is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_ext_w_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, ext_w_opcode(1));
    cpu.pc = 0x00000060u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_ext_w_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_ext_w_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, ext_w_opcode(0));
    cpu.pc = 0x00000070u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_ext_w_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_ext_w_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, ext_w_opcode(0));
    cpu.pc = 0x00000080u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_ext_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_ext_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, ext_w_opcode(6));
    cpu.pc = 0x00000090u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EXT.W");
}

static void test_ext_w_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, ext_w_opcode(2));
    cpu.pc = 0x000000A0u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0002u, "D2's low byte (0x02, positive) sign-extends to itself");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_ext_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_ext_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000B0u, ext_w_opcode(3));
    am_memory_write16(&memory_b, 0x000000B0u, ext_w_opcode(3));
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;
    cpu_a.d[3] = 0x1234FF80u;
    cpu_b.d[3] = 0x1234FF80u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EXT.W with identical starting state "
          "are byte-for-byte identical");
}

static void test_ext_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_ext_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = ext_w_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x000000C0u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x000000C0u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x000000C0u;
    cpu_b.pc = 0x000000C0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x000000C0u + 8u, "pc advances by exactly 2*N after N EXT.W");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EXT.W sequence twice is reproducible");
}

/* ===================== EXT.L ===================== */

static void test_ext_l_sign_extends_positive_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_l_sign_extends_positive_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, ext_l_opcode(4));
    cpu.pc = 0x000000D0u;
    cpu.d[4] = 0xFFFF1234u; /* low word 0x1234, bit 15 clear; upper word must be discarded */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EXT.L D4 returns AM_OK");
    CHECK(cpu.d[4] == 0x00001234u, "positive word 0x1234 sign-extends to long 0x00001234");
    CHECK(cpu.pc == 0x000000D2u, "pc advances by exactly 2");
}

static void test_ext_l_sign_extends_negative_word(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_l_sign_extends_negative_word\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, ext_l_opcode(4));
    cpu.pc = 0x000000E0u;
    cpu.d[4] = 0x00008000u; /* low word 0x8000, bit 15 set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0xFFFF8000u,
          "negative word 0x8000 sign-extends to long 0xFFFF8000, proving sign- not zero-extension");
}

static void test_ext_l_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_l_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, ext_l_opcode(1));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 0x00008000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the long result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_ext_l_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_l_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, ext_l_opcode(1));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the long result is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_ext_l_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_l_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, ext_l_opcode(1));
    cpu.pc = 0x00000110u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_ext_l_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_ext_l_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, ext_l_opcode(0));
    cpu.pc = 0x00000120u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_ext_l_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_ext_l_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, ext_l_opcode(0));
    cpu.pc = 0x00000130u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_ext_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_ext_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, ext_l_opcode(6));
    cpu.pc = 0x00000140u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EXT.L");
}

static void test_ext_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, ext_l_opcode(2));
    cpu.pc = 0x00000150u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000002u, "D2's low word (0x0002, positive) sign-extends to 0x00000002");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_ext_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_ext_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000160u, ext_l_opcode(3));
    am_memory_write16(&memory_b, 0x00000160u, ext_l_opcode(3));
    cpu_a.pc = 0x00000160u;
    cpu_b.pc = 0x00000160u;
    cpu_a.d[3] = 0x00008000u;
    cpu_b.d[3] = 0x00008000u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EXT.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_ext_l_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_ext_l_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = ext_l_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x00000170u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000170u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000170u + 8u, "pc advances by exactly 2*N after N EXT.L");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction EXT.L sequence twice is reproducible");
}

/* ===================== Shared / cross-form ===================== */

static void test_ext_w_ext_l_swap_do_not_misdecode_each_other(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ext_w_ext_l_swap_do_not_misdecode_each_other\n");

    /* SWAP D5: 0x12345678 -> 0x56781234 */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, AM_CPU_OPCODE_SWAP_MATCH | 5u);
    cpu.pc = 0x00000180u;
    cpu.d[5] = 0x12345678u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[5] == 0x56781234u, "SWAP's real opcode produces SWAP's effect, not EXT's");

    /* EXT.W D5: 0x12345678 -> low byte 0x78 (bit7 clear) sign-extends to
     * 0x0078; upper word 0x1234 untouched -> 0x12340078. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, ext_w_opcode(5));
    cpu.pc = 0x00000190u;
    cpu.d[5] = 0x12345678u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[5] == 0x12340078u, "EXT.W's real opcode produces EXT.W's effect, not SWAP's or EXT.L's");

    /* EXT.L D5: 0x12345678 -> low word 0x5678 (bit15 clear, since 0x5678
     * = 0101 0110 0111 1000) sign-extends to 0x00005678. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, ext_l_opcode(5));
    cpu.pc = 0x000001A0u;
    cpu.d[5] = 0x12345678u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[5] == 0x00005678u, "EXT.L's real opcode produces EXT.L's effect, not SWAP's or EXT.W's");
}

int main(void)
{
    printf("=== Aminds R0007 CPU Sign Extension (EXT.W, EXT.L) verification ===\n\n");

    test_ext_w_sign_extends_positive_byte();
    test_ext_w_sign_extends_negative_byte();
    test_ext_w_preserves_upper_word_exactly();
    test_ext_w_sets_n_for_negative_word_result();
    test_ext_w_sets_z_for_zero_word_result();
    test_ext_w_clears_v_and_c_unconditionally();
    test_ext_w_leaves_x_unaffected_when_set();
    test_ext_w_leaves_x_unaffected_when_clear();
    test_ext_w_leaves_system_byte_unaffected();
    test_ext_w_targets_correct_register_only();
    test_ext_w_is_deterministic_across_instances();
    test_ext_w_repeated_n_times_is_reproducible();

    test_ext_l_sign_extends_positive_word();
    test_ext_l_sign_extends_negative_word();
    test_ext_l_sets_n_for_negative_result();
    test_ext_l_sets_z_for_zero_result();
    test_ext_l_clears_v_and_c_unconditionally();
    test_ext_l_leaves_x_unaffected_when_set();
    test_ext_l_leaves_x_unaffected_when_clear();
    test_ext_l_leaves_system_byte_unaffected();
    test_ext_l_targets_correct_register_only();
    test_ext_l_is_deterministic_across_instances();
    test_ext_l_repeated_n_times_is_reproducible();

    test_ext_w_ext_l_swap_do_not_misdecode_each_other();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
