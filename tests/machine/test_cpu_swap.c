/*
 * test_cpu_swap.c
 *
 * Host-Side Automated Validation for R0006 - CPU Register-Direct
 * Instructions (SWAP). Same tiny dependency-free [PASS]/[FAIL] style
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

/* SWAP and EXT.W/EXT.L share the same top byte (0x48), discriminated
 * only by 2 bits. EXT.W/EXT.L were undecoded when this test was first
 * written (R0006) and are real, decoded instructions as of R0007
 * (CPU Sign Extension) - this test now proves SWAP's mask doesn't
 * over-match their opcodes by checking the executed effect is EXT's,
 * not SWAP's, rather than expecting AM_ERROR_OPCODE_NOT_IMPLEMENTED.
 * See tests/machine/test_cpu_ext.c's
 * test_ext_w_ext_l_swap_do_not_misdecode_each_other for the fuller,
 * three-way version of this same check. */
#define OPCODE_EXT_W_D3 ((uint16_t)(0x4880u | 3u))
#define OPCODE_EXT_L_D3 ((uint16_t)(0x48C0u | 3u))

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

static uint16_t swap_opcode(unsigned reg)
{
    return (uint16_t)(AM_CPU_OPCODE_SWAP_MATCH | reg);
}

static void test_swap_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_swap_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, swap_opcode(4));
    cpu.pc = 0x00000010u;
    cpu.d[4] = 0x12345678u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SWAP D4 returns AM_OK");
    CHECK(cpu.d[4] == 0x56781234u, "the two 16-bit halves are genuinely exchanged");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_swap_is_its_own_inverse(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t original = 0xABCD1234u;

    printf("test_swap_is_its_own_inverse\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, swap_opcode(2));
    cpu.pc = 0x00000020u;
    cpu.d[2] = original;

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[2] != original, "one SWAP changes the register (sanity check)");
    cpu.pc = 0x00000020u; /* execute the same SWAP a second time */
    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == original, "SWAP applied twice returns the original value");
}

static void test_swap_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_swap_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, swap_opcode(2));
    cpu.pc = 0x00000030u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x0002DEADu, "D2's halves are swapped (0xDEAD0002 -> 0x0002DEAD)");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_swap_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_swap_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, swap_opcode(1));
    cpu.pc = 0x00000040u;
    cpu.d[1] = 0x0000FFFFu; /* swapped: 0xFFFF0000, bit 31 set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set when the swapped result is negative");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_swap_sets_z_for_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_swap_sets_z_for_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, swap_opcode(1));
    cpu.pc = 0x00000050u;
    cpu.d[1] = 0x00000000u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set when the swapped result is zero");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_swap_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_swap_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, swap_opcode(1));
    cpu.pc = 0x00000060u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_swap_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_swap_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, swap_opcode(0));
    cpu.pc = 0x00000070u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_swap_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_swap_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, swap_opcode(0));
    cpu.pc = 0x00000080u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_swap_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_swap_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, swap_opcode(6));
    cpu.pc = 0x00000090u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by SWAP");
}

static void test_swap_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_swap_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000000A0u, swap_opcode(3));
    am_memory_write16(&memory_b, 0x000000A0u, swap_opcode(3));
    cpu_a.pc = 0x000000A0u;
    cpu_b.pc = 0x000000A0u;
    cpu_a.d[3] = 0x13579BDFu;
    cpu_b.d[3] = 0x13579BDFu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SWAPs with identical starting state "
          "are byte-for-byte identical");
}

static void test_swap_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_swap_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = swap_opcode((unsigned)i);
        am_memory_write16(&memory_a, 0x000000B0u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x000000B0u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x000000B0u;
    cpu_b.pc = 0x000000B0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x000000B0u + 8u, "pc advances by exactly 2*N after N SWAPs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SWAP sequence twice is reproducible");
}

static void test_swap_does_not_misdecode_ext_opcodes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_swap_does_not_misdecode_ext_opcodes\n");

    /* D3 = 0x12345678: SWAP would produce 0x56781234; EXT.W (real
     * opcode, as of R0007) must instead produce EXT.W's own effect
     * (0x12340078 - low byte 0x78 sign-extends to 0x0078, upper word
     * untouched), proving SWAP's mask does not swallow EXT.W's opcode. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, OPCODE_EXT_W_D3);
    cpu.pc = 0x000000C0u;
    cpu.d[3] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0x12340078u,
          "EXT.W's opcode produces EXT.W's effect, not SWAP's - SWAP's mask does not over-match it");

    /* Same check for EXT.L (real opcode, as of R0007): must produce
     * EXT.L's own effect (0x00005678), not SWAP's (0x56781234). */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, OPCODE_EXT_L_D3);
    cpu.pc = 0x000000D0u;
    cpu.d[3] = 0x12345678u;

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0x00005678u,
          "EXT.L's opcode produces EXT.L's effect, not SWAP's - SWAP's mask does not over-match it");
}

int main(void)
{
    printf("=== Aminds R0006 CPU Register-Direct Instructions (SWAP) verification ===\n\n");

    test_swap_basic();
    test_swap_is_its_own_inverse();
    test_swap_targets_correct_register_only();
    test_swap_sets_n_for_negative_result();
    test_swap_sets_z_for_zero_result();
    test_swap_clears_v_and_c_unconditionally();
    test_swap_leaves_x_unaffected_when_set();
    test_swap_leaves_x_unaffected_when_clear();
    test_swap_leaves_system_byte_unaffected();
    test_swap_is_deterministic_across_instances();
    test_swap_repeated_n_times_is_reproducible();
    test_swap_does_not_misdecode_ext_opcodes();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
