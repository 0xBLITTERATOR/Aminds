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
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

/* R0565 (ADR-0011 Amendment A1, A1.2 item 6, RATIFIED 2026-11-22): amended where it lives. am_cpu_execute_instruction now writes
 * cur_opcode immediately before dispatch - the stated deviation from the untouched-on-failure contract (the field is a transient
 * description of the instruction now executing, as reset_line is) - so this suite's whole-CPU "untouched" comparisons exclude that one
 * field; every other byte of am_cpu_t is still compared. trace_pending needs no exclusion: it is sampled at the top and cleared again on
 * every failed return (ADR-0087 D1). Was: memcmp over the whole am_cpu_t. */
static int r0565_cpu_cmp(const am_cpu_t *a, const am_cpu_t *b)
{
    am_cpu_t x;
    am_cpu_t y;

    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    x.cur_opcode = 0u;
    y.cur_opcode = 0u;
    return memcmp(&x, &y, sizeof(x));
}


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
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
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
    am_memory_write16(&memory, 0x000003FEu, ori_ccr_opcode()); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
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

/* ===================== ORI #imm,SR (R0282) ===================== */

static uint16_t ori_sr_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ORI_W_SR_MATCH; }

static void test_ori_sr_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_sr_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, ori_sr_opcode());
    am_memory_write16(&memory, 0x00000102u, 0x0002u); /* immediate = V bit */
    cpu.pc = 0x00000100u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0011u); /* Supervisor set, X and C set */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI #2,SR returns AM_OK");
    CHECK(cpu.pc == 0x00000104u, "pc advances by exactly 4");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0013u),
          "sr = (Supervisor|0x11) | 0x02 = Supervisor|0x13 (X, V, C set)");
}

static void test_ori_sr_touches_full_sr_not_just_ccr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_sr_touches_full_sr_not_just_ccr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, ori_sr_opcode());
    am_memory_write16(&memory, 0x00000112u, AM_CPU_SR_TRACE); /* immediate sets Trace */
    cpu.pc = 0x00000110u;
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* Supervisor set, Trace clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_TRACE) != 0u,
          "*** the FULL 16-bit sr is the operand - the immediate's own Trace bit is genuinely set, "
          "unlike the CCR form, which would have silently discarded this same bit as part of the "
          "extension word's ignored upper byte");
}

static void test_ori_sr_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_ori_sr_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, ori_sr_opcode()); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the immediate read fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_ori_sr_does_not_misdecode_ccr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_sr_does_not_misdecode_ccr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ORI #imm,CCR (0x003C) - differs from ORI #imm,SR (0x007C) in exactly bit 6 */
    am_memory_write16(&memory, 0x00000120u, AM_CPU_OPCODE_ORI_B_CCR_MATCH);
    am_memory_write16(&memory, 0x00000122u, 0xFFFFu);
    cpu.pc = 0x00000120u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK((cpu.sr & AM_CPU_SR_TRACE) == 0u, "*** the CCR-shaped opcode still decodes to its OWN real "
          "effect (Trace is NOT touched, since the CCR form ignores the extension word's upper byte) "
          "- the single differing bit never collides");
}

static void test_ori_sr_does_not_misdecode_andi_sr_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_sr_does_not_misdecode_andi_sr_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* ANDI #imm,SR (top byte 0x02) - structurally adjacent to ORI's own 0x00 */
    am_memory_write16(&memory, 0x00000130u, AM_CPU_OPCODE_ANDI_W_SR_MATCH);
    am_memory_write16(&memory, 0x00000132u, 0x0000u); /* AND with 0 clears everything except Supervisor */
    cpu.pc = 0x00000130u;
    cpu.sr = (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x001Fu);
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.sr == 0x0000u, "the ANDI-to-SR-shaped opcode still decodes to its OWN real effect, not "
          "ORI's own - the two adjacent top bytes never collide");
}

static void test_ori_sr_raises_privilege_violation_when_supervisor_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;

    printf("test_ori_sr_raises_privilege_violation_when_supervisor_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, ori_sr_opcode());
    am_memory_write32(&memory, 8u * 4u, 0x00000400u); /* vector 8's own handler address */
    cpu.pc = 0x00000140u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI #imm,SR with Supervisor clear "
          "returns AM_OK - the Privilege Violation itself is handled successfully");
    CHECK(cpu.pc == 0x00000400u, "pc jumps to vector 8's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor is set by the violation's own entry");

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_pc == 0x00000140u, "*** the pushed pc is ORI's own (unadvanced) address - the "
          "instruction never began executing its own effect");
}

static void test_ori_sr_privilege_violation_never_reads_immediate_or_touches_sr(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_sr_privilege_violation_never_reads_immediate_or_touches_sr\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, ori_sr_opcode());
    /* deliberately do NOT write an immediate extension word at pc+2 - if the handler read it
     * before checking Supervisor, this would still succeed (reading zero), masking the bug;
     * instead this test relies on the pushed sr value to prove the immediate combine never ran */
    am_memory_write32(&memory, 8u * 4u, 0x00000400u);
    cpu.pc = 0x00000140u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0x00FFu) == 0x00u, "*** the pre-violation CCR bits are exactly zero (their "
          "original value) - if the immediate combine had run before the privilege check, any "
          "nonzero immediate would have changed this before the violation's own entry overwrote sr");
}

static void test_ori_sr_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_ori_sr_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000150u, ori_sr_opcode());
    am_memory_write16(&memory_b, 0x00000150u, ori_sr_opcode());
    am_memory_write16(&memory_a, 0x00000152u, 0x0002u);
    am_memory_write16(&memory_b, 0x00000152u, 0x0002u);
    cpu_a.pc = 0x00000150u;
    cpu_b.pc = 0x00000150u;
    cpu_a.sr = AM_CPU_SR_SUPERVISOR;
    cpu_b.sr = AM_CPU_SR_SUPERVISOR;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ORI #imm,SR with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== ORI.L <ea> memory forms (R0272) ===================== */

static uint16_t ori_l_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ORI_L_AI_MATCH | reg_an); }
static uint16_t ori_l_pi_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ORI_L_PI_MATCH | reg_an); }
static uint16_t ori_l_pd_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ORI_L_PD_MATCH | reg_an); }
static uint16_t ori_l_di_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ORI_L_DI_MATCH | reg_an); }
static uint16_t ori_l_ix_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ORI_L_IX_MATCH | reg_an); }
static uint16_t ori_l_aw_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ORI_L_AW_MATCH; }
static uint16_t ori_l_al_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ORI_L_AL_MATCH; }

static uint16_t ori_b_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ORI_B_AI_MATCH | reg_an); }
static uint16_t ori_w_ai_opcode(unsigned reg_an) { return (uint16_t)(AM_CPU_OPCODE_ORI_W_AI_MATCH | reg_an); }

static void test_ori_l_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_ori_l_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000102u, 0x0F0F0F0Fu); /* immediate, right after the opcode word */
    am_memory_write32(&memory, 0x00000300u, 0xFF00FF00u);
    cpu.pc = 0x00000100u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F0F0F0F,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000106u, "pc advances by exactly 6 - opcode word + two 16-bit immediate words, "
          "no ea extension word for (An)");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFF0FFF0Fu, "mem(0xFF00FF00) | #0x0F0F0F0F = 0xFF0FFF0F, written back to the SAME "
          "address");
    CHECK(cpu.a[0] == 0x00000300u, "A0 itself is unchanged (AI addressing has no side effect)");
}

static void test_ori_l_ai_clears_v_and_c_unconditionally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_l_ai_clears_v_and_c_unconditionally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000112u, 0x00000001u);
    am_memory_write32(&memory, 0x00000300u, 0u);
    cpu.pc = 0x00000110u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = (uint16_t)(AM_CPU_SR_V | AM_CPU_SR_C);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is cleared");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is cleared");
}

static void test_ori_l_ai_leaves_x_unaffected_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bit_x = 0x0010u;

    printf("test_ori_l_ai_leaves_x_unaffected_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000122u, 0u);
    am_memory_write32(&memory, 0x00000300u, 0u);
    cpu.pc = 0x00000120u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = bit_x;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & bit_x) != 0u, "*** X stays set when it started set, same as the Dn-only forms (R0266)");
}

static void test_ori_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_ori_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, ori_l_ai_opcode(0u)); /* pc+2 = 0x3FE, +4 = 0x402 > range */
    cpu.pc = 0x000003FCu;
    cpu.a[0] = 0x00000300u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the immediate read fails FIRST, before the destination is ever touched");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_ori_l_ai_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_ori_l_ai_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000132u, 0x00000001u); /* immediate read SUCCEEDS */
    cpu.pc = 0x00000130u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the immediate read SUCCEEDS but the subsequent destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the immediate was already "
          "successfully read");
    memfault_reset();
}

static void test_ori_l_ai_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t before_byte;
    uint8_t after_byte;

    printf("test_ori_l_ai_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000142u, 0x000000FFu);
    am_memory_write32(&memory, 0x00000300u, 0u);
    am_memory_write8(&memory, 0x000002FFu, 0xAAu);
    am_memory_write8(&memory, 0x00000304u, 0xBBu);
    cpu.pc = 0x00000140u;
    poison_registers(&cpu);
    cpu.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x000002FFu, &before_byte);
    am_memory_read8(&memory, 0x00000304u, &after_byte);
    CHECK(before_byte == 0xAAu, "the byte immediately before the target long word is untouched");
    CHECK(after_byte == 0xBBu, "the byte immediately after the target long word is untouched");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0x00000300u && cpu.a[1] == 0xBEEF0001u, "A0 and every other A register are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_ori_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_ori_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000152u, 0u);
    cpu.pc = 0x00000150u;
    cpu.a[0] = 0x00000300u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ORI.L (An)");
}

static void test_ori_l_ai_does_not_misdecode_dn_form_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_ori_l_ai_does_not_misdecode_dn_form_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, ori_l_opcode(3)); /* R0266's own real ORI.L Dn shape */
    am_memory_write32(&memory, 0x00000162u, 0x0000000Fu);
    cpu.pc = 0x00000160u;
    cpu.d[3] = 0x000000F0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[3] == 0x000000FFu, "the Dn-shaped opcode still decodes through its OWN handler (register, "
          "not memory), unaffected by this Release's own new mode-010 row");
}

static void test_ori_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_ori_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000170u, ori_l_ai_opcode(0u));
    am_memory_write16(&memory_b, 0x00000170u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory_a, 0x00000172u, 0x0Fu);
    am_memory_write32(&memory_b, 0x00000172u, 0x0Fu);
    am_memory_write32(&memory_a, 0x00000300u, 0xF0u);
    am_memory_write32(&memory_b, 0x00000300u, 0xF0u);
    cpu_a.pc = 0x00000170u;
    cpu_b.pc = 0x00000170u;
    cpu_a.a[0] = 0x00000300u;
    cpu_b.a[0] = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed ORI.L (An) with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== ORI.L remaining forms - one basic test each ===================== */

static void test_ori_l_pi_writes_back_and_postincrements(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_ori_l_pi_writes_back_and_postincrements\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, ori_l_pi_opcode(0u));
    am_memory_write32(&memory, 0x00000182u, 0x0Fu);
    am_memory_write32(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x00000180u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F,(A0)+ returns AM_OK");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFu, "mem(0xF0) | #0x0F = 0xFF");
    CHECK(cpu.a[0] == 0x00000304u, "A0 IS postincremented by 4 (long size)");
}

static void test_ori_l_pd_predecrements_and_writes_back(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_ori_l_pd_predecrements_and_writes_back\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, ori_l_pd_opcode(0u));
    am_memory_write32(&memory, 0x00000192u, 0x0Fu);
    am_memory_write32(&memory, 0x000002FCu, 0xF0u);
    cpu.pc = 0x00000190u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F,-(A0) returns AM_OK");
    am_memory_read32(&memory, 0x000002FCu, &after);
    CHECK(after == 0xFFu, "mem(0xF0) | #0x0F = 0xFF");
    CHECK(cpu.a[0] == 0x000002FCu, "A0 IS predecremented by 4 (long size) BEFORE the read");
}

static void test_ori_l_di_uses_an_plus_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_ori_l_di_uses_an_plus_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, ori_l_di_opcode(0u));
    am_memory_write32(&memory, 0x000001A2u, 0x0Fu); /* immediate: right after the opcode word */
    am_memory_write16(&memory, 0x000001A6u, 0x0010u); /* ea displacement: right after the immediate */
    am_memory_write32(&memory, 0x00000310u, 0xF0u);
    cpu.pc = 0x000001A0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F,(16,A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001A8u, "pc advances by exactly 8 - opcode + 4-byte immediate + 2-byte "
          "displacement");
    am_memory_read32(&memory, 0x00000310u, &after);
    CHECK(after == 0xFFu, "address = A0(0x300) + 16 = 0x310, mem(0xF0) | #0x0F = 0xFF");
}

static void test_ori_l_ix_uses_an_plus_index_plus_disp8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_ori_l_ix_uses_an_plus_index_plus_disp8\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, ori_l_ix_opcode(0u));
    am_memory_write32(&memory, 0x000001B2u, 0x0Fu);
    am_memory_write16(&memory, 0x000001B6u, 0x2004u);
    am_memory_write32(&memory, 0x00000314u, 0xF0u);
    cpu.pc = 0x000001B0u;
    cpu.a[0] = 0x00000300u;
    cpu.d[2] = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F,(4,A0,D2.L) returns AM_OK");
    CHECK(cpu.pc == 0x000001B8u, "pc advances by exactly 8");
    am_memory_read32(&memory, 0x00000314u, &after);
    CHECK(after == 0xFFu, "address = A0(0x300) + D2(0x10) + disp8(4) = 0x314, mem(0xF0) | #0x0F = 0xFF");
}

static void test_ori_l_aw_uses_sign_extended_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_ori_l_aw_uses_sign_extended_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, ori_l_aw_opcode());
    am_memory_write32(&memory, 0x000001C2u, 0x0Fu);
    am_memory_write16(&memory, 0x000001C6u, 0x0300u);
    am_memory_write32(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x000001C0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F,($300).W returns AM_OK");
    CHECK(cpu.pc == 0x000001C8u, "pc advances by exactly 8");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFu, "mem(0xF0) | #0x0F = 0xFF");
}

static void test_ori_l_al_uses_full_32_bit_absolute_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_ori_l_al_uses_full_32_bit_absolute_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, ori_l_al_opcode());
    am_memory_write32(&memory, 0x000001D2u, 0x0Fu);
    am_memory_write32(&memory, 0x000001D6u, 0x00000300u);
    am_memory_write32(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x000001D0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.L #$0F,($00000300).L returns AM_OK");
    CHECK(cpu.pc == 0x000001DAu, "pc advances by exactly 10 - opcode + 4-byte immediate + 4-byte absolute "
          "address");
    am_memory_read32(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFu, "mem(0xF0) | #0x0F = 0xFF");
}

/* ===================== ORI.B/.W (An) - compact coverage ===================== */

static void test_ori_b_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t after;

    printf("test_ori_b_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, ori_b_ai_opcode(0u));
    am_memory_write16(&memory, 0x000001E2u, 0x000Fu);
    am_memory_write8(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x000001E0u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.B #$0F,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x000001E4u, "pc advances by exactly 4");
    am_memory_read8(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFu, "mem(0xF0) | #0x0F = 0xFF");
}

static void test_ori_b_ai_does_not_misdecode_w_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after_l;
    uint16_t after_w;

    printf("test_ori_b_ai_does_not_misdecode_w_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x000001F2u, 0x0Fu);
    am_memory_write32(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x000001F0u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000300u, &after_l);
    CHECK(after_l == 0xFFu, "ORI.L (An) (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, ori_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000202u, 0x0Fu);
    am_memory_write16(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x00000200u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read16(&memory, 0x00000300u, &after_w);
    CHECK(after_w == 0xFFu, "ORI.W (An) (size field 01) still decodes to its own real effect, unaffected "
          "by this Release's own new size-00 row");
}

static void test_ori_w_ai_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t after;

    printf("test_ori_w_ai_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, ori_w_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000212u, 0x00FFu);
    am_memory_write16(&memory, 0x00000300u, 0xFF00u);
    cpu.pc = 0x00000210u;
    cpu.a[0] = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ORI.W #$00FF,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000214u, "pc advances by exactly 4");
    am_memory_read16(&memory, 0x00000300u, &after);
    CHECK(after == 0xFFFFu, "mem(0xFF00) | #0x00FF = 0xFFFF");
}

static void test_ori_w_ai_does_not_misdecode_b_l_shapes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after_l;
    uint8_t after_b;

    printf("test_ori_w_ai_does_not_misdecode_b_l_shapes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, ori_l_ai_opcode(0u));
    am_memory_write32(&memory, 0x00000222u, 0x0Fu);
    am_memory_write32(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x00000220u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read32(&memory, 0x00000300u, &after_l);
    CHECK(after_l == 0xFFu, "ORI.L (An) (size field 10) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, ori_b_ai_opcode(0u));
    am_memory_write16(&memory, 0x00000232u, 0x0Fu);
    am_memory_write8(&memory, 0x00000300u, 0xF0u);
    cpu.pc = 0x00000230u;
    cpu.a[0] = 0x00000300u;
    am_cpu_execute_instruction(&cpu, &memory);
    am_memory_read8(&memory, 0x00000300u, &after_b);
    CHECK(after_b == 0xFFu, "ORI.B (An) (size field 00) still decodes to its own real effect, unaffected "
          "by this Release's own new size-01 row");
}

int main(void)
{
    printf("=== Aminds CPU Or Immediate verification (R0266: ORI.B/.W/.L #imm,Dn, R0268: ORI #imm,CCR, R0272: ORI.B/.W/.L <ea>) ===\n\n");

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

    test_ori_sr_basic();
    test_ori_sr_touches_full_sr_not_just_ccr();
    test_ori_sr_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_ori_sr_does_not_misdecode_ccr_shaped_opcode();
    test_ori_sr_does_not_misdecode_andi_sr_shaped_opcode();
    test_ori_sr_raises_privilege_violation_when_supervisor_clear();
    test_ori_sr_privilege_violation_never_reads_immediate_or_touches_sr();
    test_ori_sr_is_deterministic_across_instances();

    test_ori_l_ai_basic();
    test_ori_l_ai_clears_v_and_c_unconditionally();
    test_ori_l_ai_leaves_x_unaffected_when_set();
    test_ori_l_ai_immediate_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_ori_l_ai_destination_read_failure_leaves_cpu_completely_unchanged();
    test_ori_l_ai_targets_correct_memory_only();
    test_ori_l_ai_leaves_system_byte_unaffected();
    test_ori_l_ai_does_not_misdecode_dn_form_shape();
    test_ori_l_ai_is_deterministic_across_instances();
    test_ori_l_pi_writes_back_and_postincrements();
    test_ori_l_pd_predecrements_and_writes_back();
    test_ori_l_di_uses_an_plus_displacement();
    test_ori_l_ix_uses_an_plus_index_plus_disp8();
    test_ori_l_aw_uses_sign_extended_absolute_address();
    test_ori_l_al_uses_full_32_bit_absolute_address();

    test_ori_b_ai_basic();
    test_ori_b_ai_does_not_misdecode_w_l_shapes();

    test_ori_w_ai_basic();
    test_ori_w_ai_does_not_misdecode_b_l_shapes();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
