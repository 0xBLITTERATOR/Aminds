/*
 * test_cpu_move.c
 *
 * Host-Side Automated Validation for R0008 - CPU Register-To-Register
 * Move (MOVE.L Dn,Dn). Same tiny dependency-free [PASS]/[FAIL] style
 * as test_cpu_ext.c. NULL/uninitialized-argument handling is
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

/* MOVEA.L D0,A0 shape (0x2040): destination mode = 001 (An direct)
 * instead of 000 (Dn direct). Real MC68000 hardware treats this as
 * MOVEA, not MOVE - MOVEA affects NO condition codes, the opposite of
 * MOVE's behavior. Must not be misdecoded as this Release's
 * Dn,Dn-only MOVE.L. */
#define OPCODE_MOVEA_L_D0_A0 ((uint16_t)0x2040u)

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

static uint16_t move_opcode(unsigned dst, unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_MOVE_L_DN_DN_MATCH | (dst << 9) | src);
}

static void test_move_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, move_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_move_copies_source_value_to_destination(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_copies_source_value_to_destination\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, move_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x12345678u, "D1 receives D0's value");
}

static void test_move_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, move_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x12345678u, "D0 (source) is unchanged - this is a copy, not a move-and-clear");
}

static void test_move_sets_n_for_negative_source_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sets_n_for_negative_source_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, move_opcode(1, 0));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the copied value is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero value");
}

static void test_move_sets_z_for_zero_source_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sets_z_for_zero_source_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, move_opcode(1, 0));
    cpu.pc = 0x00000050u;
    cpu.d[0] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the copied value is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero value");
}

static void test_move_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, move_opcode(1, 0));
    cpu.pc = 0x00000060u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_move_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, move_opcode(1, 0));
    cpu.pc = 0x00000070u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_move_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_move_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, move_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_move_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_move_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, move_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by MOVE.L");
}

static void test_move_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, move_opcode(7, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[0] = 0xAAAAAAAAu;
    cpu.d[7] = 0x11111111u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0xAAAAAAAAu,
          "dst=7,src=0: D7 receives D0's value (fields not shifted/masked incorrectly)");
}

static void test_move_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, move_opcode(0, 7));
    cpu.pc = 0x000000B0u;
    cpu.d[7] = 0x55555555u;
    cpu.d[0] = 0x22222222u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x55555555u,
          "dst=0,src=7: D0 receives D7's value (mirrored endpoint, no bit-mixing either direction)");
}

static void test_move_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, move_opcode(2, 5));
    cpu.pc = 0x000000C0u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0005u, "D2 receives D5's poisoned value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_move_same_register_source_and_destination_is_legal_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_same_register_source_and_destination_is_legal_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, move_opcode(3, 3)); /* MOVE.L D3,D3 */
    cpu.pc = 0x000000D0u;
    cpu.d[3] = 0x9ABCDEF0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x9ABCDEF0u, "the value is unchanged by the self-copy");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "flags are still correctly computed from the value (N set)");
    CHECK(cpu.pc == 0x000000D2u, "pc still advances by exactly 2");
}

static void test_move_does_not_misdecode_movea_destination_mode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_move_does_not_misdecode_movea_destination_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, OPCODE_MOVEA_L_D0_A0);
    cpu.pc = 0x000000E0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a MOVEA-shaped opcode (destination mode 001) is rejected, "
          "not misdecoded as MOVE.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_move_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_move_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000F0u, move_opcode(4, 2));
    am_memory_write16(&memory_b, 0x000000F0u, move_opcode(4, 2));
    cpu_a.pc = 0x000000F0u;
    cpu_b.pc = 0x000000F0u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed MOVE.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_move_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_move_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = move_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000100u + 8u, "pc advances by exactly 2*N after N MOVE.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction MOVE.L sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds R0008 CPU Register-To-Register Move (MOVE.L Dn,Dn) verification ===\n\n");

    test_move_returns_ok_and_advances_pc();
    test_move_copies_source_value_to_destination();
    test_move_leaves_source_register_unchanged();
    test_move_sets_n_for_negative_source_value();
    test_move_sets_z_for_zero_source_value();
    test_move_clears_v_and_c_unconditionally();
    test_move_leaves_x_unaffected_when_set();
    test_move_leaves_x_unaffected_when_clear();
    test_move_leaves_system_byte_unaffected();
    test_move_extracts_register_fields_without_mixing_low();
    test_move_extracts_register_fields_without_mixing_high();
    test_move_targets_correct_registers_only();
    test_move_same_register_source_and_destination_is_legal_no_op();
    test_move_does_not_misdecode_movea_destination_mode();
    test_move_is_deterministic_across_instances();
    test_move_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
