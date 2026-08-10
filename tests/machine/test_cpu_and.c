/*
 * test_cpu_and.c
 *
 * Host-Side Automated Validation for AND.L Dn,Dn (R0016 - CPU
 * Logical). New file, new mnemonic - one file per mnemonic, same
 * convention test_cpu_clr.c/test_cpu_not.c/test_cpu_swap.c set for
 * R0006's own bundled Release. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * Unlike ADD/SUB/CMP, no V/C boundary matrix is needed: this
 * instruction's CCR shape is fixed (V and C always cleared, not
 * data-dependent) - identical to CLR.L/NOT.L/SWAP's shape (R0006),
 * confirmed via direct fetch, see
 * releases/R0016_CPU_Logical_And_Or_Long/specs/logical_semantics.md.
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

/* AND-shaped opcode at opmode 011 (dst=0,src=0): 0xC0C0. This opmode
 * value belongs to MULU.W, not AND - AND has no forward form there
 * (unlike ADDA/SUBA/CMPA's own opmode-011 adjacency, this is a
 * genuinely different instruction family, multiply). Must not be
 * misdecoded as AND.L Dn,Dn. */
#define OPCODE_AND_OPMODE_011_SHAPE ((uint16_t)0xC0C0u)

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

static uint16_t and_opcode(unsigned dst, unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_AND_L_DN_DN_MATCH | (dst << 9) | src);
}

static void test_and_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, and_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "AND.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_and_computes_basic_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_computes_basic_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, and_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 0xFF00FF00u;
    cpu.d[0] = 0x0FF00FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0F000F00u, "D1 = D1 & D0 (0xFF00FF00 & 0x0FF00FF0 = 0x0F000F00)");
}

static void test_and_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, and_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 0xFF00FF00u;
    cpu.d[0] = 0x0FF00FF0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x0FF00FF0u, "D0 (source) is unchanged");
}

static void test_and_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, and_opcode(7, 0));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.d[7] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 0x00005678u, "dst=7,src=0: D7 = D7 & D0 (fields not shifted/masked incorrectly)");
    CHECK(cpu.d[0] == 0x0000FFFFu, "D0 (source) unchanged");
}

static void test_and_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, and_opcode(0, 7));
    cpu.pc = 0x00000050u;
    cpu.d[7] = 0x0000FFFFu;
    cpu.d[0] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0x00005678u, "dst=0,src=7: D0 = D0 & D7 (mirrored endpoint, no bit-mixing either way)");
    CHECK(cpu.d[7] == 0x0000FFFFu, "D7 (source) unchanged");
}

static void test_and_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, and_opcode(2, 5));
    cpu.pc = 0x00000060u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == (0xDEAD0002u & 0xDEAD0005u), "D2 receives D2 & D5's poisoned value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_and_same_register_source_and_destination_is_value_no_op(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_same_register_source_and_destination_is_value_no_op\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, and_opcode(3, 3)); /* AND.L D3,D3 */
    cpu.pc = 0x00000070u;
    cpu.d[3] = 0x9ABCDEF0u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C); /* poisoned flags, must still be recomputed */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "AND.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x9ABCDEF0u,
          "D3 & D3 == D3: the value is numerically unchanged - a value no-op");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u,
          "N is still freshly computed from the unchanged value (0x9ABCDEF0 is negative) - "
          "a value no-op is NOT a flags no-op, same framing as MOVE.L's own same-register case");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u && (cpu.sr & AM_CPU_SR_C) == 0u,
          "V and C are freshly cleared, not left at their poisoned starting values");
    CHECK(cpu.pc == 0x00000072u, "pc still advances by exactly 2");
}

static void test_and_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, and_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.d[0] = 0x80000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "result is 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_and_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, and_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.d[0] = 0xFFFF0000u; /* disjoint bit patterns - AND is exactly zero */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_and_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_and_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, and_opcode(1, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.d[0] = 0xFFFFFFFFu;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared, not data-dependent");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared, not data-dependent");
}

static void test_and_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, and_opcode(1, 0));
    cpu.pc = 0x000000B0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_and_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_and_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, and_opcode(1, 0));
    cpu.pc = 0x000000C0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_and_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_and_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, and_opcode(1, 0));
    cpu.pc = 0x000000D0u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by AND.L");
}

static void test_and_does_not_misdecode_opmode_011_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_and_does_not_misdecode_opmode_011_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, OPCODE_AND_OPMODE_011_SHAPE);
    cpu.pc = 0x000000E0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "an opmode-011-shaped opcode (MULU.W's territory, not yet decoded) is rejected, "
          "not misdecoded as AND.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_and_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_and_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000F0u, and_opcode(4, 2));
    am_memory_write16(&memory_b, 0x000000F0u, and_opcode(4, 2));
    cpu_a.pc = 0x000000F0u;
    cpu_b.pc = 0x000000F0u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed AND.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_and_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_and_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = and_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000100u + 8u, "pc advances by exactly 2*N after N AND.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction AND.L sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Logical verification (R0016: AND.L Dn,Dn) ===\n\n");

    test_and_returns_ok_and_advances_pc();
    test_and_computes_basic_value();
    test_and_leaves_source_register_unchanged();
    test_and_extracts_register_fields_without_mixing_low();
    test_and_extracts_register_fields_without_mixing_high();
    test_and_targets_correct_registers_only();
    test_and_same_register_source_and_destination_is_value_no_op();
    test_and_sets_n_for_negative_result();
    test_and_sets_z_for_zero_result();
    test_and_clears_v_and_c_unconditionally();
    test_and_leaves_x_unaffected_when_set();
    test_and_leaves_x_unaffected_when_clear();
    test_and_leaves_system_byte_unaffected();
    test_and_does_not_misdecode_opmode_011_shaped_opcode();
    test_and_is_deterministic_across_instances();
    test_and_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
