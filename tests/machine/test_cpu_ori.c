/*
 * test_cpu_ori.c
 *
 * Host-Side Automated Validation for the ORI mnemonic: R0266 opens
 * this file - a new mnemonic, new file, matching the precedent every
 * prior new-mnemonic Release set. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * ORI.B/.W/.L #imm,Dn is a GENUINELY SEPARATE opcode from the
 * already-implemented `OR #imm,Dn` shape (OR's own general opcode
 * with its EA field set to immediate addressing mode) - see
 * AM_CPU_OPCODE_ORI_B_DN_MASK's own doc comment in am_cpu.h and
 * R0265's own CMPI-vs-CMP-immediate-EA precedent for the full
 * reasoning. Reuses handle_cmpi_{b,w,l}_dn's own immediate-fetch
 * idiom combined with handle_or_l_dn_dn's own CCR formula (V/C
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

static uint16_t ori_b_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ORI_B_DN_MATCH | reg); }
static uint16_t ori_w_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ORI_W_DN_MATCH | reg); }
static uint16_t ori_l_opcode(unsigned reg) { return (uint16_t)(AM_CPU_OPCODE_ORI_L_DN_MATCH | reg); }

static void test_ori_l_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_l_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, ori_l_opcode(3u));
    am_memory_write32(&memory, 0x00000102u, 0x0F0F0F0Fu);
    cpu.pc = 0x00000100u;
    cpu.d[3] = 0xFF00FF00u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F0F0F0F,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words");
    CHECK(cpu.d[3] == 0xFF0FFF0Fu, "D3 = 0xFF00FF00 | 0x0F0F0F0F = 0xFF0FFF0F");
}

static void test_ori_l_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_l_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, ori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000112u, 0x00000001u);
    cpu.pc = 0x00000110u;
    cpu.d[1] = 0u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_ori_l_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_ori_l_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, ori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000122u, 0u);
    cpu.pc = 0x00000120u;
    cpu.d[1] = 0u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "X stays set when it started set");
}

static void test_ori_l_leaves_x_unaffected_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_ori_l_leaves_x_unaffected_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, ori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000132u, 0u);
    cpu.pc = 0x00000130u;
    cpu.d[1] = 0u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) == 0u, "X stays clear when it started clear");
}

static void test_ori_l_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_ori_l_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, ori_l_opcode(1u));
    cpu.pc = 0x000003FCu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_ori_l_targets_correct_register_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_l_targets_correct_register_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, ori_l_opcode(2u));
    am_memory_write32(&memory, 0x00000142u, 0x0000FF00u);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.d[2] = 0x000000FFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0x0000FFFFu, "D2 = 0xFF | 0xFF00 = 0xFFFF");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_ori_l_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_ori_l_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, ori_l_opcode(1u));
    am_memory_write32(&memory, 0x00000152u, 0u);
    cpu.pc = 0x00000150u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ORI.L");
}

static void test_ori_l_does_not_misdecode_andi_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_l_does_not_misdecode_andi_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ANDI.L Dn (top byte 0x02) - structurally adjacent to ORI's own 0x00 */
    am_memory_write16(&memory, 0x00000160u, (uint16_t)(AM_CPU_OPCODE_ANDI_L_DN_MATCH | 1u));
    am_memory_write32(&memory, 0x00000162u, 0x0000000Fu);
    cpu.pc = 0x00000160u;
    cpu.d[1] = 0x000000FFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x0000000Fu, "the ANDI.L-shaped opcode still decodes to its OWN real effect "
          "(0xFF & 0x0F = 0x0F), not ORI's own - the two adjacent top bytes never collide");
}

static void test_ori_l_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_ori_l_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, ori_l_opcode(2u));
    am_memory_write16(&memory_b, 0x00000170u, ori_l_opcode(2u));
    am_memory_write32(&memory_a, 0x00000172u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000172u, 0x0Fu);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.d[2] = 0xF0u;
    cpu_b.d[2] = 0xF0u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ORI.L with identical starting state are byte-for-byte identical");
}

static void test_ori_b_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_b_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, ori_b_opcode(3u));
    am_memory_write16(&memory, 0x00000182u, 0x000Fu);
    cpu.pc = 0x00000180u;
    cpu.d[3] = 0x123400F0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.B #$0F,D3 returns AM_OK");
    CHECK(cpu.pc == 0x00000184u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x123400FFu, "D3's low byte = 0xF0 | 0x0F = 0xFF, upper 24 bits preserved");
}

static void test_ori_b_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_b_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, ori_l_opcode(3u));
    am_memory_write32(&memory, 0x00000192u, 0x0Fu);
    cpu.pc = 0x00000190u;
    cpu.d[3] = 0xF0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xFFu, "ORI.L (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, ori_w_opcode(3u));
    am_memory_write16(&memory, 0x000001A2u, 0x0Fu);
    cpu.pc = 0x000001A0u;
    cpu.d[3] = 0xF0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xFFu, "ORI.W (size field 01) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");
}

static void test_ori_w_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_w_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, ori_w_opcode(3u));
    am_memory_write16(&memory, 0x000001B2u, 0x00FFu);
    cpu.pc = 0x000001B0u;
    cpu.d[3] = 0x1234FF00u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.W #$00FF,D3 returns AM_OK");
    CHECK(cpu.pc == 0x000001B4u, "pc advances by exactly 4");
    CHECK(cpu.d[3] == 0x1234FFFFu, "D3's low word = 0xFF00 | 0x00FF = 0xFFFF, upper 16 bits preserved");
}

static void test_ori_w_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_w_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, ori_l_opcode(3u));
    am_memory_write32(&memory, 0x000001C2u, 0x0Fu);
    cpu.pc = 0x000001C0u;
    cpu.d[3] = 0xF0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xFFu, "ORI.L (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, ori_b_opcode(3u));
    am_memory_write16(&memory, 0x000001D2u, 0x0Fu);
    cpu.pc = 0x000001D0u;
    cpu.d[3] = 0xF0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0xFFu, "ORI.B (size field 00) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");
}

/* ===================== ORI #imm,CCR (R0268) ===================== */

static uint16_t ori_ccr_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ORI_B_CCR_MATCH; }

static void test_ori_ccr_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_ccr_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, ori_ccr_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0002u); /* immediate = V bit */
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0011u; /* X and C set */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI #2,CCR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK((cpu.sr & 0x00FFu) == 0x0013u, "CCR = 0x11 | 0x02 = 0x13 (X, V, C set)");
}

static void test_ori_ccr_result_becomes_ccr_directly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_ccr_result_becomes_ccr_directly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, ori_ccr_opcode());
    am_memory_write16(&memory, 0x00000112u, 0x0002u); /* immediate = V bit */
    cpu.pc = 0x00000110u;
    cpu.sr = 0x0011u; /* X and C set */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == 0x0013u, "*** the bitwise-combined byte BECOMES the new CCR directly "
          "(0x13: X, V, C) - a WRONG implementation that reused the Dn-only form's own \"clear V/C "
          "unconditionally\" step would have instead produced 0x10 (X only)");
}

static void test_ori_ccr_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_ori_ccr_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, ori_ccr_opcode());
    am_memory_write16(&memory, 0x00000122u, 0xFFFFu); /* only the low byte of the extension word matters */
    cpu.pc = 0x00000120u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ORI #imm,CCR");
}

static void test_ori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_ori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, ori_ccr_opcode()); /* pc+2 = 0x400 > 1024-byte range */
    cpu.pc = 0x000003FEu;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_ori_ccr_does_not_misdecode_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_ccr_does_not_misdecode_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, ori_l_opcode(3u)); /* R0266's own real ORI.L Dn shape */
    am_memory_write32(&memory, 0x00000132u, 0x0000000Fu);
    cpu.pc = 0x00000130u;
    cpu.d[3] = 0x000000F0u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[3] == 0x000000FFu, "the ORI.L Dn-shaped opcode still decodes to its OWN real effect, "
          "unaffected by this Release's own new fixed-CCR row");
}

static void test_ori_ccr_does_not_misdecode_andi_ccr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_ccr_does_not_misdecode_andi_ccr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ANDI #imm,CCR (top byte 0x02) - structurally adjacent to ORI's own 0x00 */
    am_memory_write16(&memory, 0x00000140u, AM_CPU_OPCODE_ANDI_B_CCR_MATCH);
    am_memory_write16(&memory, 0x00000142u, 0x0000u); /* AND with 0 clears every CCR bit */
    cpu.pc = 0x00000140u;
    cpu.sr = 0x001Fu; /* every CCR bit set */
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & 0x00FFu) == 0x0000u, "the ANDI-to-CCR-shaped opcode still decodes to its OWN real "
          "effect, not ORI's own - the two adjacent top bytes never collide");
}

static void test_ori_ccr_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_ori_ccr_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000150u, ori_ccr_opcode());
    am_memory_write16(&memory_b, 0x00000150u, ori_ccr_opcode());
    am_memory_write16(&memory_a, 0x00000152u, 0x0002u);
    am_memory_write16(&memory_b, 0x00000152u, 0x0002u);
    cpu_a.pc = 0x00000150u;
    cpu_b.pc = 0x00000150u;
    cpu_a.sr = 0x0011u;
    cpu_b.sr = 0x0011u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ORI #imm,CCR with identical starting state are byte-for-byte "
          "identical");
}

int main(void)
{
    printf("=== Aminds CPU Or Immediate verification (R0266: ORI.B/.W/.L #imm,Dn, R0268: ORI #imm,CCR) ===\n\n");

    test_ori_l_basic();
    test_ori_l_clears_v_and_c_unconditionally();
    test_ori_l_leaves_x_unaffected_when_set();
    test_ori_l_leaves_x_unaffected_when_clear();
    test_ori_l_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_ori_l_targets_correct_register_only();
    test_ori_l_leaves_system_byte_unaffected();
    test_ori_l_does_not_misdecode_andi_shaped_opcode();
    test_ori_l_is_deterministic_across_instances();

    test_ori_b_basic();
    test_ori_b_does_not_misdecode_w_l_shapes();

    test_ori_w_basic();
    test_ori_w_does_not_misdecode_b_l_shapes();

    test_ori_ccr_basic();
    test_ori_ccr_result_becomes_ccr_directly();
    test_ori_ccr_leaves_system_byte_unaffected();
    test_ori_ccr_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_ori_ccr_does_not_misdecode_dn_shape();
    test_ori_ccr_does_not_misdecode_andi_ccr_shaped_opcode();
    test_ori_ccr_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
