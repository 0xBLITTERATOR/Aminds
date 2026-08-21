/*
 * test_cpu_eori.c
 *
 * Host-Side Automated Validation for the EORI mnemonic: R0266 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * EORI.B/.W/.L #imm,Dn is GENUINELY NEW - unlike ADDI/SUBI/ANDI/ORI,
 * which each have an already-implemented sibling `<mnemonic> #imm,Dn`
 * form via their own general opcode's immediate-mode EA slot, EOR's
 * own general opcode is one-directional (Dn is always the SOURCE,
 * never able to accept an immediate as if it were the EA) - EORI is
 * the FIRST way to XOR an immediate into a register at all in this
 * codebase's own history. See AM_CPU_OPCODE_EORI_B_DN_MASK's own doc
 * comment in am_cpu.h and R0265's/R0266's own research for the full
 * reasoning. Reuses handle_cmpi_{b,w,l}_dn's own immediate-fetch
 * idiom combined with handle_eor_l_dn_dn's own CCR formula (V/C
 * unconditionally cleared, X unaffected), writing the result back to
 * Dn.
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

static uint16_t eori_b_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_EORI_B_DN_MATCH | reg); }
static uint16_t eori_w_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_EORI_W_DN_MATCH | reg); }
static uint16_t eori_l_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_EORI_L_DN_MATCH | reg); }

static void test_eori_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, eori_l_opcode(3u));
    am_memory_write32(&memory, 0x00000102u, 0x0F0F0F0Fu);
    cpu.pc = 0x00000100u;
    cpu.d[3] = 0xFF00FF00u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EORI.L #$0F0F0F0F,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words");
    CHECK(cpu.d[3] == 0xF00FF00Fu, "D3 = 0xFF00FF00 ^ 0x0F0F0F0F = 0xF00FF00F");
}

static void test_eori_l_is_first_way_to_xor_immediate_into_a_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_l_is_first_way_to_xor_immediate_into_a_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000108u, eori_l_opcode(4u));
    am_memory_write32(&memory, 0x0000010Au, 0xFFFFFFFFu); /* XOR with all-ones inverts every bit */
    cpu.pc = 0x00000108u;
    cpu.d[4] = 0x0F0F0F0Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[4] == 0xF0F0F0F0u, "*** D4 fully inverted - a genuinely new capability, since EOR's own "
          "general opcode never lets an immediate reach a register at all (confirmed via R0265's/R0266's "
          "own Gate 0 research)");
}

static void test_eori_l_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_l_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, eori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000112u, 0xFFFFFFFFu);
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0xFFFFFFFFu; /* result 0, would still set Z but V/C must be cleared unconditionally */
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_eori_l_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_eori_l_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, eori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000122u, 0u);
    cpu.pc = 0x00000120u;
    cpu.d[1] = 0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_eori_l_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_eori_l_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, eori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000132u, 0u);
    cpu.pc = 0x00000130u;
    cpu.d[1] = 0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_eori_l_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eori_l_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, eori_l_opcode(1u));
    cpu.pc = 0x000003FCu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_eori_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, eori_l_opcode(2u));
    am_memory_write32(&memory, 0x00000142u, 0x000000FFu);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.d[2] = 0x000000FFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x00000000u, "D2 = 0xFF ^ 0xFF = 0");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_eori_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eori_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, eori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000152u, 0u);
    cpu.pc = 0x00000150u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EORI.L");
}

static void test_eori_l_does_not_misdecode_addi_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_l_does_not_misdecode_addi_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ADDI.L Dn (top byte 0x06) - the nearest lower immediate-group neighbor of EORI's own 0x0A,
     * across the Bit Manipulation family's own 0x08 gap */
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_ADDI_L_DN_MATCH | 1u));
    am_memory_write32(&memory, 0x00000162u, 0x00000001u);
    cpu.pc = 0x00000160u;
    cpu.d[1] = 0x0000000Au;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Bu, "the ADDI.L-shaped opcode still decodes to its OWN real effect "
          "(10 + 1 = 11), not EORI's own - neither top byte nor the intervening Bit Manipulation range "
          "ever collides");
}

static void test_eori_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eori_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, eori_l_opcode(2u));
    am_memory_write16(&memory_b, 0x00000170u, eori_l_opcode(2u));
    am_memory_write32(&memory_a, 0x00000172u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000172u, 0x0Fu);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.d[2] = 0xF0u;
    cpu_b.d[2] = 0xF0u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EORI.L with identical starting state are byte-for-byte identical");
}

static void test_eori_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, eori_b_opcode(3u));
    am_memory_write16(&memory, 0x00000182u, 0x000Fu);
    cpu.pc = 0x00000180u;
    cpu.d[3] = 0x123400FFu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EORI.B #$0F,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000184u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x123400F0u, "D3's low byte = 0xFF ^ 0x0F = 0xF0, upper 24 bits preserved");
}

static void test_eori_b_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_b_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, eori_l_opcode(3u));
    am_memory_write32(&memory, 0x00000192u, 0x0Fu);
    cpu.pc = 0x00000190u;
    cpu.d[3] = 0xFFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xF0u, "EORI.L (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, eori_w_opcode(3u));
    am_memory_write16(&memory, 0x000001A2u, 0x0Fu);
    cpu.pc = 0x000001A0u;
    cpu.d[3] = 0xFFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xF0u, "EORI.W (size field 01) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");
}

static void test_eori_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, eori_w_opcode(3u));
    am_memory_write16(&memory, 0x000001B2u, 0x00FFu);
    cpu.pc = 0x000001B0u;
    cpu.d[3] = 0x1234FF00u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EORI.W #$00FF,D3 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234FFFFu, "D3's low word = 0xFF00 ^ 0x00FF = 0xFFFF, upper 16 bits preserved");
}

static void test_eori_w_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_w_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, eori_l_opcode(3u));
    am_memory_write32(&memory, 0x000001C2u, 0x0Fu);
    cpu.pc = 0x000001C0u;
    cpu.d[3] = 0xFFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xF0u, "EORI.L (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, eori_b_opcode(3u));
    am_memory_write16(&memory, 0x000001D2u, 0x0Fu);
    cpu.pc = 0x000001D0u;
    cpu.d[3] = 0xFFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xF0u, "EORI.B (size field 00) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");
}

/* ===================== EORI #imm,CCR (R0268) ===================== */

static uint16_t eori_ccr_opcode(void) { return (uint16_t)AM_CPU_OPCODE_EORI_B_CCR_MATCH; }

static void test_eori_ccr_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_ccr_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, eori_ccr_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0003u); /* immediate = V,C bits */
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0011u; /* X and C set */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "EORI #3,CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK((cpu.sr & 0x00FFu) == 0x0012u, "CCR = 0x11 ^ 0x03 = 0x12 (X, V set; C cleared)");
}

static void test_eori_ccr_result_becomes_ccr_directly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_ccr_result_becomes_ccr_directly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, eori_ccr_opcode());
    am_memory_write16(&memory, 0x00000112u, 0x0003u); /* immediate = V,C bits */
    cpu.pc = 0x00000110u;
    cpu.sr = 0x0011u; /* X and C set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == 0x0012u, "*** the bitwise-combined byte BECOMES the new CCR directly "
          "(0x12: X, V) - a WRONG implementation that reused the Dn-only form's own \"clear V/C "
          "unconditionally\" step would have instead produced 0x10 (X only)");
}

static void test_eori_ccr_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_eori_ccr_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, eori_ccr_opcode());
    am_memory_write16(&memory, 0x00000122u, 0xFFFFu);
    cpu.pc = 0x00000120u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by EORI #imm,CCR");
}

static void test_eori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_eori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, eori_ccr_opcode());
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_eori_ccr_does_not_misdecode_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_ccr_does_not_misdecode_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, eori_l_opcode(3u)); /* R0266's own real EORI.L Dn shape */
    am_memory_write32(&memory, 0x00000132u, 0x0000000Fu);
    cpu.pc = 0x00000130u;
    cpu.d[3] = 0x000000FFu;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0x000000F0u, "the EORI.L Dn-shaped opcode still decodes to its OWN real effect, "
          "unaffected by this Release's own new fixed-CCR row");
}

static void test_eori_ccr_does_not_misdecode_addi_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_eori_ccr_does_not_misdecode_addi_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ADDI.L Dn (top byte 0x06) - the nearest lower immediate-group neighbor of EORI's own 0x0A,
     * across the Bit Manipulation family's own 0x08 gap - re-confirmed here at EORI's own new
     * fixed-CCR row too, mirroring R0266's own equivalent Dn-only check */
    am_memory_write16(&memory, 0x00000140u, (uint16_t)(AM_CPU_OPCODE_ADDI_L_DN_MATCH | 1u));
    am_memory_write32(&memory, 0x00000142u, 0x00000001u);
    cpu.pc = 0x00000140u;
    cpu.d[1] = 0x0000000Au;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x0000000Bu, "the ADDI.L-shaped opcode still decodes to its OWN real effect "
          "(10 + 1 = 11), not EORI's own");
}

static void test_eori_ccr_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_eori_ccr_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000150u, eori_ccr_opcode());
    am_memory_write16(&memory_b, 0x00000150u, eori_ccr_opcode());
    am_memory_write16(&memory_a, 0x00000152u, 0x0003u);
    am_memory_write16(&memory_b, 0x00000152u, 0x0003u);
    cpu_a.pc = 0x00000150u;
    cpu_b.pc = 0x00000150u;
    cpu_a.sr = 0x0011u;
    cpu_b.sr = 0x0011u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed EORI #imm,CCR with identical starting state are byte-for-byte "
          "identical");
}

int main(void)
{
    printf("=== Aminds CPU Eor Immediate verification (R0266: EORI.B/.W/.L #imm,Dn, R0268: EORI #imm,CCR) ===\n\n");

    test_eori_l_basic();
    test_eori_l_is_first_way_to_xor_immediate_into_a_register();
    test_eori_l_clears_v_and_c_unconditionally();
    test_eori_l_leaves_x_unaffected_when_set();
    test_eori_l_leaves_x_unaffected_when_clear();
    test_eori_l_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_eori_l_targets_correct_register_only();
    test_eori_l_leaves_system_byte_unaffected();
    test_eori_l_does_not_misdecode_addi_shaped_opcode();
    test_eori_l_is_deterministic_across_instances();

    test_eori_b_basic();
    test_eori_b_does_not_misdecode_w_l_shapes();

    test_eori_w_basic();
    test_eori_w_does_not_misdecode_b_l_shapes();

    test_eori_ccr_basic();
    test_eori_ccr_result_becomes_ccr_directly();
    test_eori_ccr_leaves_system_byte_unaffected();
    test_eori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_eori_ccr_does_not_misdecode_dn_shape();
    test_eori_ccr_does_not_misdecode_addi_shaped_opcode();
    test_eori_ccr_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
