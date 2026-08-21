/*
 * test_cpu_addi.c
 *
 * Host-Side Automated Validation for the ADDI mnemonic: R0266 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ADDI.B/.W/.L #imm,Dn is a GENUINELY SEPARATE opcode from the
 * already-implemented `ADD #imm,Dn` shape (ADD's own general opcode
 * with its EA field set to immediate addressing mode) - see
 * AM_CPU_OPCODE_ADDI_B_DN_MASK's own doc comment in am_cpu.h and
 * R0265's own CMPI-vs-CMP-immediate-EA precedent for the full
 * reasoning. Reuses handle_cmpi_{b,w,l}_dn's own immediate-fetch
 * idiom combined with handle_add_l_dn_dn's own CCR formula (X mirrors
 * C), writing the result back to Dn.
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

static uint16_t addi_b_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ADDI_B_DN_MATCH | reg); }
static uint16_t addi_w_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ADDI_W_DN_MATCH | reg); }
static uint16_t addi_l_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ADDI_L_DN_MATCH | reg); }

static void test_addi_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, addi_l_opcode(3u));
    am_memory_write32(&memory, 0x00000102u, 0x00000005u);
    cpu.pc = 0x00000100u;
    cpu.d[3] = 0x0000000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.L #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words");
    CHECK(cpu.d[3] == 0x0000000Fu, "D3 = 10 + 5 = 15");
}

static void test_addi_l_v_c_boundary(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_v_c_boundary\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000112u, 0x00000001u);
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "*** 0x7FFFFFFF + 1 wraps into a negative-looking result - the same "
          "boundary handle_add_l_dn_dn's own spec already established, reused verbatim");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: signed overflow");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_addi_l_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000122u, 0x00000001u);
    cpu.pc = 0x00000120u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 + 1 = 0, unsigned carry out */
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set (unsigned carry)");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "*** X mirrors C - unlike CMPI, ADDI DOES propagate the carry into X");
}

static void test_addi_l_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000132u, 0x00000001u);
    cpu.pc = 0x00000130u;
    cpu.d[1] = 0x00000001u; /* 1 + 1 = 2, no carry */
    cpu.sr = (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X mirrors C - clears along with it");
}

static void test_addi_l_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_addi_l_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, addi_l_opcode(1u)); /* pc+2 = 0x3FE, +4 = 0x402 > range */
    cpu.pc = 0x000003FCu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_addi_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, addi_l_opcode(2u));
    am_memory_write32(&memory, 0x00000142u, 0x00000001u);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.d[2] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000006u, "D2 = 5 + 1 = 6");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_addi_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_addi_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, addi_l_opcode(1u));
    am_memory_write32(&memory, 0x00000152u, 0x00000001u);
    cpu.pc = 0x00000150u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADDI.L");
}

static void test_addi_l_does_not_misdecode_subi_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_l_does_not_misdecode_subi_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* SUBI.L Dn (top byte 0x04) - structurally adjacent to ADDI's own 0x06 */
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_SUBI_L_DN_MATCH | 1u));
    am_memory_write32(&memory, 0x00000162u, 0x00000001u);
    cpu.pc = 0x00000160u;
    cpu.d[1] = 0x0000000Au;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000009u, "the SUBI.L-shaped opcode still decodes to its OWN real effect "
          "(10 - 1 = 9), not ADDI's own - the two adjacent top bytes never collide");
}

static void test_addi_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_addi_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, addi_l_opcode(2u));
    am_memory_write16(&memory_b, 0x00000170u, addi_l_opcode(2u));
    am_memory_write32(&memory_a, 0x00000172u, 5u);
    am_memory_write32(&memory_b, 0x00000172u, 5u);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.d[2] = 10u;
    cpu_b.d[2] = 10u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADDI.L with identical starting state are byte-for-byte identical");
}

static void test_addi_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, addi_b_opcode(3u));
    am_memory_write16(&memory, 0x00000182u, 0x0005u);
    cpu.pc = 0x00000180u;
    cpu.d[3] = 0x1234000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.B #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000184u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234000Fu, "D3's low byte = 10 + 5 = 15, upper 24 bits preserved");
}

static void test_addi_b_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_b_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, addi_l_opcode(3u));
    am_memory_write32(&memory, 0x00000192u, 1u);
    cpu.pc = 0x00000190u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.L (size field 10) still decodes to its own real effect, unaffected by "
          "this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, addi_w_opcode(3u));
    am_memory_write16(&memory, 0x000001A2u, 1u);
    cpu.pc = 0x000001A0u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.W (size field 01) still decodes to its own real effect, unaffected by "
          "this Release's own new size-00 row");
}

static void test_addi_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, addi_w_opcode(3u));
    am_memory_write16(&memory, 0x000001B2u, 0x0005u);
    cpu.pc = 0x000001B0u;
    cpu.d[3] = 0x1234000Au;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDI.W #5,D3 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234000Fu, "D3's low word = 10 + 5 = 15, upper 16 bits preserved");
}

static void test_addi_w_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addi_w_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, addi_l_opcode(3u));
    am_memory_write32(&memory, 0x000001C2u, 1u);
    cpu.pc = 0x000001C0u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.L (size field 10) still decodes to its own real effect, unaffected by "
          "this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, addi_b_opcode(3u));
    am_memory_write16(&memory, 0x000001D2u, 1u);
    cpu.pc = 0x000001D0u;
    cpu.d[3] = 0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 1u, "ADDI.B (size field 00) still decodes to its own real effect, unaffected by "
          "this Release's own new size-01 row");
}

int main(void)
{
    printf("=== Aminds CPU Add Immediate verification (R0266: ADDI.B/.W/.L #imm,Dn) ===\n\n");

    test_addi_l_basic();
    test_addi_l_v_c_boundary();
    test_addi_l_x_mirrors_c_when_set();
    test_addi_l_x_mirrors_c_when_clear();
    test_addi_l_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_addi_l_targets_correct_register_only();
    test_addi_l_leaves_system_byte_unaffected();
    test_addi_l_does_not_misdecode_subi_shaped_opcode();
    test_addi_l_is_deterministic_across_instances();

    test_addi_b_basic();
    test_addi_b_does_not_misdecode_w_l_shapes();

    test_addi_w_basic();
    test_addi_w_does_not_misdecode_b_l_shapes();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
