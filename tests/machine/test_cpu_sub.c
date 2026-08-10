/*
 * test_cpu_sub.c
 *
 * Host-Side Automated Validation for SUB.L Dn,Dn (R0011 - CPU
 * Arithmetic, second wave). New file, new mnemonic - mirrors
 * test_cpu_add.c's structure and helper shapes, adapted for
 * subtraction. Same tiny dependency-free [PASS]/[FAIL] style as every
 * prior test_cpu_*.c file. NULL/uninitialized-argument handling is
 * opcode-independent and already fully covered by
 * test_cpu_instruction_cycle.c - not duplicated here.
 *
 * SUB.L's V/C formulas are genuinely different from ADD.L's, not a
 * copy with signs flipped - see
 * releases/R0011_CPU_Sub_Long/specs/sub_semantics.md for the
 * hand-verified boundary values reused here.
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

/* SUBA.L-shaped opcode (opmode 111, dst=A0, src=D0 direct): 0x91C0.
 * A genuinely different mnemonic (subtract from an address register,
 * no CCR effect) living at a different opmode value entirely - must
 * not be misdecoded as SUB.L Dn,Dn. */
#define OPCODE_SUBA_L_SHAPE ((uint16_t)0x91C0u)

/* SUB.B Dn,Dn-shaped opcode (opmode 000, dst=D0,src=D0): 0x9000. Not
 * yet decoded by this project - must fall through to
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED, protecting this mask against a
 * future SUB.B Release. */
#define OPCODE_SUB_B_SHAPE ((uint16_t)0x9000u)

/* SUB.W Dn,Dn-shaped opcode (opmode 001, dst=D0,src=D0): 0x9040. Same
 * rationale as OPCODE_SUB_B_SHAPE, one size class up. */
#define OPCODE_SUB_W_SHAPE ((uint16_t)0x9040u)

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

static uint16_t sub_opcode(unsigned dst, unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_SUB_L_DN_DN_MATCH | (dst << 9) | src);
}

static void test_sub_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_sub_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, sub_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u, "D1 = D1 - D0 (10 - 3 = 7)");
}

static void test_sub_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, sub_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 3u, "D0 (source) is unchanged - only the destination accumulates");
}

static void test_sub_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, sub_opcode(7, 0));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 5u;
    cpu.d[7] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 95u, "dst=7,src=0: D7 = D7 - D0 (fields not shifted/masked incorrectly)");
    CHECK(cpu.d[0] == 5u, "D0 (source) unchanged");
}

static void test_sub_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, sub_opcode(0, 7));
    cpu.pc = 0x00000050u;
    cpu.d[7] = 5u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 95u, "dst=0,src=7: D0 = D0 - D7 (mirrored endpoint, no bit-mixing either way)");
    CHECK(cpu.d[7] == 5u, "D7 (source) unchanged");
}

static void test_sub_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, sub_opcode(2, 5));
    cpu.pc = 0x00000060u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0002u - 0xDEAD0005u, "D2 receives D2 - D5's poisoned difference");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_same_register_source_and_destination_always_zeroes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_same_register_source_and_destination_always_zeroes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, sub_opcode(3, 3)); /* SUB.L D3,D3 */
    cpu.pc = 0x00000070u;
    cpu.d[3] = 0x9ABCDEF0u; /* any value - Dn - Dn is always 0 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "SUB.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0u,
          "D3 = D3 - D3 is always exactly zero - deterministic, unlike ADD.L's "
          "data-dependent doubling of the same-register case");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for the guaranteed zero result");
    CHECK(cpu.pc == 0x00000072u, "pc still advances by exactly 2");
}

static void test_sub_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, sub_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* 3 - 5 = -2 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFEu, "result is -2 (0xFFFFFFFE)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, sub_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.d[1] = 5u;
    cpu.d[0] = 5u; /* different registers, same value - not the src==dst case */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, sub_opcode(1, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    cpu.d[0] = 0xFFFFFFFFu; /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive - negative yielded a negative result (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow occurs");
}

static void test_sub_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, sub_opcode(1, 0));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 0x80000000u; /* most negative */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x7FFFFFFFu, "0x80000000 - 1 wraps into a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative - positive yielded a positive result (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x80000000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_sub_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, sub_opcode(1, 0));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "V is clear: 3 - 5 = -2 is correct signed arithmetic, despite the borrow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - proves V and C are computed "
          "independently, not derived from one another");
}

static void test_sub_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, sub_opcode(1, 0));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, sub_opcode(1, 0));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* borrow */
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing subtraction");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C (borrow)");
}

static void test_sub_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, sub_opcode(1, 0));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;
    cpu.sr = AM_CPU_SR_X; /* X starts set - must be overwritten to clear, not left alone */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow subtraction");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, sub_opcode(1, 0));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 5u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by SUB.L");
}

static void test_sub_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000110u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a SUBA.L-shaped opcode (opmode 111) is rejected, not misdecoded as SUB.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_sub_does_not_misdecode_sub_b_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_does_not_misdecode_sub_b_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, OPCODE_SUB_B_SHAPE);
    cpu.pc = 0x00000120u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a SUB.B-shaped opcode (opmode 000, not yet decoded) is rejected, "
          "not misdecoded as SUB.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_sub_does_not_misdecode_sub_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_does_not_misdecode_sub_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, OPCODE_SUB_W_SHAPE);
    cpu.pc = 0x00000130u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a SUB.W-shaped opcode (opmode 001, not yet decoded) is rejected, "
          "not misdecoded as SUB.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_sub_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000140u, sub_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000140u, sub_opcode(4, 2));
    cpu_a.pc = 0x00000140u;
    cpu_b.pc = 0x00000140u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_sub_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000150u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000150u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000150u;
    cpu_b.pc = 0x00000150u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000150u + 8u, "pc advances by exactly 2*N after N SUB.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic verification (R0011: SUB.L Dn,Dn) ===\n\n");

    test_sub_returns_ok_and_advances_pc();
    test_sub_computes_basic_difference();
    test_sub_leaves_source_register_unchanged();
    test_sub_extracts_register_fields_without_mixing_low();
    test_sub_extracts_register_fields_without_mixing_high();
    test_sub_targets_correct_registers_only();
    test_sub_same_register_source_and_destination_always_zeroes();
    test_sub_sets_n_for_negative_result();
    test_sub_sets_z_for_exact_zero_result();
    test_sub_v_set_c_set_positive_minus_negative_overflow();
    test_sub_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_v_clear_c_set_ordinary_borrow();
    test_sub_v_clear_c_clear_normal_case();
    test_sub_x_mirrors_c_when_set();
    test_sub_x_mirrors_c_when_clear();
    test_sub_leaves_system_byte_unaffected();
    test_sub_does_not_misdecode_suba_shaped_opcode();
    test_sub_does_not_misdecode_sub_b_shaped_opcode();
    test_sub_does_not_misdecode_sub_w_shaped_opcode();
    test_sub_is_deterministic_across_instances();
    test_sub_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
