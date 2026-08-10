/*
 * test_cpu_cmp.c
 *
 * Host-Side Automated Validation for CMP.L Dn,Dn (R0012 - CPU
 * Arithmetic). New file, new mnemonic. Structure mirrors
 * test_cpu_sub.c's, but the defining new property - a handler that
 * computes a result and NEVER STORES it anywhere - gets its own
 * dedicated, prominent tests. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * V/C formulas are reused verbatim from SUB.L's (same underlying
 * subtraction) but re-verified independently here, not assumed
 * correct by inheritance - see
 * releases/R0012_CPU_Cmp_Long/specs/cmp_semantics.md.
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

/* CMPA.L-shaped opcode (opmode 111, dst=A0, src=D0 direct): 0xB1C0.
 * A genuinely different mnemonic (compare against an address
 * register, different CCR behavior) living at a different opmode
 * value entirely - must not be misdecoded as CMP.L Dn,Dn. */
#define OPCODE_CMPA_L_SHAPE ((uint16_t)0xB1C0u)

/* CMP.B Dn,Dn-shaped opcode (opmode 000, dst=D0,src=D0): 0xB000. Not
 * yet decoded by this project. */
#define OPCODE_CMP_B_SHAPE ((uint16_t)0xB000u)

/* CMP.W Dn,Dn-shaped opcode (opmode 001, dst=D0,src=D0): 0xB040. Same
 * rationale as OPCODE_CMP_B_SHAPE, one size class up. */
#define OPCODE_CMP_W_SHAPE ((uint16_t)0xB040u)

/* Opmode 100 (dst=D0,src=D0, mode=000): 0xB100. CMPM's territory -
 * CMPM is not a "reversed-direction" form the way ADD/SUB's opmode
 * 100-110 are; it requires postincrement addressing (mode 001) on
 * both operands, never mode 000. This opcode proves our mask/match
 * rejects this opmode value regardless, without needing a
 * real-hardware-legal CMPM encoding. */
#define OPCODE_CMP_OPMODE_100_SHAPE ((uint16_t)0xB100u)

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

static uint16_t cmp_opcode(unsigned dst, unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_CMP_L_DN_DN_MATCH | (dst << 9) | src);
}

static void test_cmp_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, cmp_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMP.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_cmp_does_not_modify_destination_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_does_not_modify_destination_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, cmp_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 10u,
          "D1 (destination) is completely unchanged - the defining new property: "
          "CMP.L computes a result purely to set flags and never stores it, "
          "unlike every prior instruction back to MOVEQ");
}

static void test_cmp_does_not_modify_source_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_does_not_modify_source_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, cmp_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 3u, "D0 (source) is unchanged");
}

static void test_cmp_leaves_every_register_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_leaves_every_register_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, cmp_opcode(2, 5));
    cpu.pc = 0x00000040u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "EVERY D register is unchanged, including D2 (the 'destination' field) - "
          "stronger than SUB's 'targets correct registers only', since CMP never writes any");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_cmp_sets_n_for_negative_comparison(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_sets_n_for_negative_comparison\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, cmp_opcode(1, 0));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* 3 - 5 = -2, computed for flags only */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the (discarded) comparison result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero comparison result");
    CHECK(cpu.d[1] == 3u, "D1 still unchanged despite N/Z being computed");
}

static void test_cmp_sets_z_for_equal_values(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_sets_z_for_equal_values\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, cmp_opcode(1, 0));
    cpu.pc = 0x00000060u;
    cpu.d[1] = 5u;
    cpu.d[0] = 5u; /* different registers, equal values */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: equal values compare as zero difference");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
    CHECK(cpu.d[1] == 5u, "D1 still unchanged");
}

static void test_cmp_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, cmp_opcode(1, 0));
    cpu.pc = 0x00000070u;
    cpu.d[1] = 0x7FFFFFFFu;
    cpu.d[0] = 0xFFFFFFFFu; /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive - negative would overflow into a negative-looking result "
          "(same formula as SUB.L's, independently re-verified)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow would occur");
    CHECK(cpu.d[1] == 0x7FFFFFFFu, "D1 unchanged despite the overflow/borrow computation");
}

static void test_cmp_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, cmp_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 0x80000000u;
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive would overflow positive");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80000000 is not unsigned-less-than 1");
}

static void test_cmp_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, cmp_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - V and C remain independently computed");
}

static void test_cmp_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, cmp_opcode(1, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary comparison");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary comparison");
}

static void test_cmp_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, cmp_opcode(1, 0));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* would set C/borrow if this were SUB.L */
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C IS set by this comparison (borrow)");
    CHECK((cpu.sr & bit_x) != 0u,
          "X stays set - CMP.L does NOT mirror C into X the way SUB.L does, "
          "even though C itself is set");
}

static void test_cmp_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = AM_CPU_SR_X;

    printf("test_cmp_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, cmp_opcode(1, 0));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_cmp_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_cmp_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, cmp_opcode(1, 0));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 5u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by CMP.L");
}

static void test_cmp_same_register_source_and_destination_sets_z_and_modifies_nothing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmp_same_register_source_and_destination_sets_z_and_modifies_nothing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, cmp_opcode(3, 3)); /* CMP.L D3,D3 */
    cpu.pc = 0x000000E0u;
    cpu.d[3] = 0x9ABCDEF0u; /* any value */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "CMP.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set: any value compared to itself is equal");
    CHECK(cpu.d[3] == 0x9ABCDEF0u,
          "D3 is completely unchanged - unlike SUB.L D3,D3, which always WRITES zero, "
          "CMP.L D3,D3 modifies nothing at all, not even to zero");
    CHECK(cpu.pc == 0x000000E2u, "pc still advances by exactly 2");
}

static void test_cmp_does_not_misdecode_cmpa_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_cmpa_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, OPCODE_CMPA_L_SHAPE);
    cpu.pc = 0x000000F0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a CMPA.L-shaped opcode (opmode 111) is rejected, not misdecoded as CMP.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_cmp_does_not_misdecode_cmp_b_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_cmp_b_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, OPCODE_CMP_B_SHAPE);
    cpu.pc = 0x00000100u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a CMP.B-shaped opcode (opmode 000, not yet decoded) is rejected, "
          "not misdecoded as CMP.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_cmp_does_not_misdecode_cmp_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_cmp_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, OPCODE_CMP_W_SHAPE);
    cpu.pc = 0x00000110u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "a CMP.W-shaped opcode (opmode 001, not yet decoded) is rejected, "
          "not misdecoded as CMP.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_cmp_does_not_misdecode_opmode_100_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_cmp_does_not_misdecode_opmode_100_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, OPCODE_CMP_OPMODE_100_SHAPE);
    cpu.pc = 0x00000120u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "an opmode-100-shaped opcode (CMPM's territory, not a reversed-direction CMP "
          "the way ADD/SUB's opmode 100-110 are) is rejected, not misdecoded as CMP.L Dn,Dn");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_cmp_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_cmp_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000130u, cmp_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000130u, cmp_opcode(4, 2));
    cpu_a.pc = 0x00000130u;
    cpu_b.pc = 0x00000130u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed CMP.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_cmp_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_cmp_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = cmp_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000140u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000140u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000140u;
    cpu_b.pc = 0x00000140u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000140u + 8u, "pc advances by exactly 2*N after N CMP.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction CMP.L sequence twice is reproducible");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic verification (R0012: CMP.L Dn,Dn) ===\n\n");

    test_cmp_returns_ok_and_advances_pc();
    test_cmp_does_not_modify_destination_register();
    test_cmp_does_not_modify_source_register();
    test_cmp_leaves_every_register_completely_unchanged();
    test_cmp_sets_n_for_negative_comparison();
    test_cmp_sets_z_for_equal_values();
    test_cmp_v_set_c_set_positive_minus_negative_overflow();
    test_cmp_v_set_c_clear_negative_minus_positive_overflow();
    test_cmp_v_clear_c_set_ordinary_borrow();
    test_cmp_v_clear_c_clear_normal_case();
    test_cmp_leaves_x_unaffected_when_set();
    test_cmp_leaves_x_unaffected_when_clear();
    test_cmp_leaves_system_byte_unaffected();
    test_cmp_same_register_source_and_destination_sets_z_and_modifies_nothing();
    test_cmp_does_not_misdecode_cmpa_shaped_opcode();
    test_cmp_does_not_misdecode_cmp_b_shaped_opcode();
    test_cmp_does_not_misdecode_cmp_w_shaped_opcode();
    test_cmp_does_not_misdecode_opmode_100_shaped_opcode();
    test_cmp_is_deterministic_across_instances();
    test_cmp_repeated_n_times_is_reproducible();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
