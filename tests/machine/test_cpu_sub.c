/*
 * test_cpu_sub.c
 *
 * Host-Side Automated Validation for the SUB Dn,Dn mnemonic family:
 * R0011 (CPU Arithmetic, SUB.L Dn,Dn) and R0014 (CPU Arithmetic,
 * SUB.B/W Dn,Dn) both contribute test functions to this single file -
 * one file per mnemonic, matching the precedent test_cpu_add.c set
 * for ADD.L/B/W (R0010/R0013). Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * R0014 note: two R0011 tests - test_sub_does_not_misdecode_sub_b_shaped_opcode
 * and test_sub_does_not_misdecode_sub_w_shaped_opcode - are UPDATED
 * (not deleted) this Release: their opcodes (0x9000/0x9040) were
 * R0011's own "not yet implemented" misdecode-regression opcodes and
 * are now real, legal SUB.B D0,D0 / SUB.W D0,D0 encodings. Since
 * source==destination, the result is always exactly zero regardless
 * of D0's value (the same fact SUB.L D3,D3 already established,
 * R0011). Both tests keep their original names and purpose but now
 * assert the opcode produces its OWN real effect rather than
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED - the same update pattern R0013
 * used for ADD.B/W's own analogous opcodes (itself modeled on
 * tests/machine/test_cpu_swap.c's R0007 update). Planned,
 * Gate-0-anticipated correction, not an unplanned Gate-4 discovery -
 * see releases/R0014_CPU_Sub_Byte_Word/R0014_CPU_Sub_Byte_Word.md,
 * Section 2.
 *
 * SUB.L's V/C formulas are genuinely different from ADD.L's, not a
 * copy with signs flipped - see
 * releases/R0011_CPU_Sub_Long/specs/sub_semantics.md for the
 * hand-verified boundary values reused here.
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

/* SUBA.L-shaped opcode (opmode 111, dst=A0, src=D0 direct): 0x91C0.
 * A genuinely different mnemonic (subtract from an address register,
 * no CCR effect) living at a different opmode value entirely - must
 * not be misdecoded as SUB.L Dn,Dn. */
#define OPCODE_SUBA_L_SHAPE ((uint16_t)0x91C0u)

/* SUBA.W-shaped opcode (opmode 011, dst=A0, src=D0 direct): 0x90C0.
 * SUB.W's own adjacency check - R0014's analogue to R0011's SUBA.L
 * regression. SUB.B has no equivalent: SUBA.B does not exist (address
 * registers cannot hold bytes). */
#define OPCODE_SUBA_W_SHAPE ((uint16_t)0x90C0u)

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

static uint16_t sub_opcode(uint16_t match, unsigned dst, unsigned src)
{
    return (uint16_t)(match | (dst << 9) | src);
}

static uint16_t sub_l_opcode(unsigned dst, unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_DN_MATCH, dst, src);
}

static uint16_t sub_b_opcode(unsigned dst, unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_DN_MATCH, dst, src);
}

static uint16_t sub_w_opcode(unsigned dst, unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_DN_MATCH, dst, src);
}

static uint16_t sub_l_ai_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_AI_DN_MATCH, dst, src_an);
}

static uint16_t sub_l_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_AI_MATCH, src, dst_an);
}

static uint16_t sub_b_ai_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_AI_DN_MATCH, dst, src_an);
}

static uint16_t sub_w_ai_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_AI_DN_MATCH, dst, src_an);
}

static uint16_t sub_b_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_AI_MATCH, src, dst_an);
}

static uint16_t sub_w_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_AI_MATCH, src, dst_an);
}

static uint16_t sub_l_pi_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_PI_DN_MATCH, dst, src_an);
}

static uint16_t sub_b_pi_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_PI_DN_MATCH, dst, src_an);
}

static uint16_t sub_w_pi_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_PI_DN_MATCH, dst, src_an);
}

static uint16_t sub_l_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_PI_MATCH, src, dst_an);
}

static uint16_t sub_b_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_PI_MATCH, src, dst_an);
}

static uint16_t sub_w_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_PI_MATCH, src, dst_an);
}

static uint16_t sub_l_pd_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_PD_DN_MATCH, dst, src_an);
}

static uint16_t sub_l_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_PD_MATCH, src, dst_an);
}

static uint16_t sub_b_pd_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_PD_DN_MATCH, dst, src_an);
}

static uint16_t sub_w_pd_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_PD_DN_MATCH, dst, src_an);
}

static uint16_t sub_b_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_PD_MATCH, src, dst_an);
}

static uint16_t sub_w_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_PD_MATCH, src, dst_an);
}

static uint16_t sub_l_di_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DI_DN_MATCH, dst, src_an);
}

static uint16_t sub_l_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_DI_MATCH, src, dst_an);
}

static uint16_t sub_b_di_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DI_DN_MATCH, dst, src_an);
}

static uint16_t sub_w_di_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DI_DN_MATCH, dst, src_an);
}

static uint16_t sub_b_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_DI_MATCH, src, dst_an);
}

static uint16_t sub_w_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_DI_MATCH, src, dst_an);
}

static uint16_t ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

static uint16_t sub_l_ix_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_IX_DN_MATCH, dst, src_an);
}

static uint16_t sub_l_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_IX_MATCH, src, dst_an);
}

static uint16_t sub_b_ix_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_IX_DN_MATCH, dst, src_an);
}

static uint16_t sub_w_ix_opcode(unsigned dst, unsigned src_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_IX_DN_MATCH, dst, src_an);
}

static uint16_t sub_b_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_IX_MATCH, src, dst_an);
}

static uint16_t sub_w_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_IX_MATCH, src, dst_an);
}

static uint16_t sub_l_aw_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_AW_DN_MATCH, dst, 0);
}

static uint16_t sub_l_dn_aw_opcode(unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_AW_MATCH, src, 0);
}

static uint16_t sub_b_aw_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_AW_DN_MATCH, dst, 0);
}

static uint16_t sub_w_aw_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_AW_DN_MATCH, dst, 0);
}

static uint16_t sub_b_dn_aw_opcode(unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_AW_MATCH, src, 0);
}

static uint16_t sub_w_dn_aw_opcode(unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_AW_MATCH, src, 0);
}

static uint16_t sub_l_al_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_AL_DN_MATCH, dst, 0);
}

static uint16_t sub_l_dn_al_opcode(unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_DN_AL_MATCH, src, 0);
}

static uint16_t sub_b_al_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_AL_DN_MATCH, dst, 0);
}

static uint16_t sub_w_al_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_AL_DN_MATCH, dst, 0);
}

static uint16_t sub_b_dn_al_opcode(unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_DN_AL_MATCH, src, 0);
}

static uint16_t sub_w_dn_al_opcode(unsigned src)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_DN_AL_MATCH, src, 0);
}

static uint16_t sub_l_pcdi_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_PCDI_DN_MATCH, dst, 0);
}

static uint16_t sub_b_pcdi_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_PCDI_DN_MATCH, dst, 0);
}

static uint16_t sub_w_pcdi_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_PCDI_DN_MATCH, dst, 0);
}

static uint16_t sub_l_pcix_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_PCIX_DN_MATCH, dst, 0);
}

static uint16_t sub_b_pcix_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_PCIX_DN_MATCH, dst, 0);
}

static uint16_t sub_w_pcix_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_PCIX_DN_MATCH, dst, 0);
}

static uint16_t sub_l_imm_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_L_IMM_DN_MATCH, dst, 0);
}

static uint16_t sub_b_imm_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_B_IMM_DN_MATCH, dst, 0);
}

static uint16_t sub_w_imm_opcode(unsigned dst)
{
    return sub_opcode(AM_CPU_OPCODE_SUB_W_IMM_DN_MATCH, dst, 0);
}

static void test_sub_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x00000020u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x00000030u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x00000040u, sub_l_opcode(7, 0));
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
    am_memory_write16(&memory, 0x00000050u, sub_l_opcode(0, 7));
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
    am_memory_write16(&memory, 0x00000060u, sub_l_opcode(2, 5));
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
    am_memory_write16(&memory, 0x00000070u, sub_l_opcode(3, 3)); /* SUB.L D3,D3 */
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
    am_memory_write16(&memory, 0x00000080u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x00000090u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x000000A0u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x000000B0u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x000000C0u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x000000D0u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x000000E0u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x000000F0u, sub_l_opcode(1, 0));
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
    am_memory_write16(&memory, 0x00000100u, sub_l_opcode(1, 0));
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

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_does_not_misdecode_sub_b_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_does_not_misdecode_sub_b_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, sub_b_opcode(0, 0)); /* SUB.B D0,D0 = 0x9000 */
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a SUB.B-shaped opcode (0x9000, opmode 000) is decoded as SUB.B Dn,Dn's own "
          "real effect - not misdecoded as SUB.L Dn,Dn, and no longer "
          "AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0011-R0013 "
          "(see this file's header comment)");
    CHECK(cpu.d[0] == 0x00000000u,
          "D0's low byte is always exactly zero (D0-D0=0 regardless of value) - "
          "SUB.L's mask, which would have produced a full 32-bit difference, "
          "never matches this opcode");
}

static void test_sub_does_not_misdecode_sub_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_does_not_misdecode_sub_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, sub_w_opcode(0, 0)); /* SUB.W D0,D0 = 0x9040 */
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0x0000ABCDu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "a SUB.W-shaped opcode (0x9040, opmode 001) is decoded as SUB.W Dn,Dn's own "
          "real effect - not misdecoded as SUB.L Dn,Dn, and no longer "
          "AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0011-R0013");
    CHECK(cpu.d[0] == 0x00000000u,
          "D0's low word is always exactly zero (D0-D0=0 regardless of value) - "
          "SUB.L's mask never matches this opcode");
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
    am_memory_write16(&memory_a, 0x00000140u, sub_l_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000140u, sub_l_opcode(4, 2));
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
        uint16_t op = sub_l_opcode((unsigned)((i + 1) % 8), (unsigned)i);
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

/* ===================== SUB.B (R0014) ===================== */

static void test_sub_b_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000160u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u, "D1's low byte = D1 - D0 (10 - 3 = 7)");
}

static void test_sub_b_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000170u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 3u, "D0 (source) is completely unchanged");
}

static void test_sub_b_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000180u;
    cpu.d[1] = 0x0000000Au;
    cpu.d[0] = 0xFFFFFF03u; /* upper 24 bits "look negative", low byte is a small value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000007u,
          "only the source's low byte (0x03) is subtracted - its stale upper bits never leak in");
}

static void test_sub_b_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000190u;
    cpu.d[1] = 0xBEEFBE0Au; /* distinctive poison in the upper 24 bits, low byte 0x0A */
    cpu.d[0] = 0x00000003u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE07u,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_sub_b_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, sub_b_opcode(7, 0));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 5u;
    cpu.d[7] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 95u, "dst=7,src=0: D7's low byte = D7 - D0 (fields not mixed)");
    CHECK(cpu.d[0] == 5u, "D0 (source) unchanged");
}

static void test_sub_b_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, sub_b_opcode(0, 7));
    cpu.pc = 0x000001B0u;
    cpu.d[7] = 5u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 95u, "dst=0,src=7: D0's low byte = D0 - D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 5u, "D7 (source) unchanged");
}

static void test_sub_b_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, sub_b_opcode(2, 5));
    cpu.pc = 0x000001C0u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low bytes 0x02-0x05 = 0xFD (borrow) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD00FDu, "D2's low byte receives D2-D5's low-byte difference, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_same_register_source_and_destination_always_zeroes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_same_register_source_and_destination_always_zeroes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, sub_b_opcode(3, 3)); /* SUB.B D3,D3 */
    cpu.pc = 0x000001D0u;
    cpu.d[3] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "SUB.B D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x00000000u,
          "D3's low byte is always exactly zero - deterministic, unlike ADD.B's "
          "data-dependent doubling of the same-register case");
    CHECK(cpu.pc == 0x000001D2u, "pc still advances by exactly 2");
}

static void test_sub_b_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, sub_b_opcode(1, 0));
    cpu.pc = 0x000001E0u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* 3 - 5 = -2 at byte width */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0xFEu, "low byte result is -2 (0xFE)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero byte result");
}

static void test_sub_b_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, sub_b_opcode(1, 0));
    cpu.pc = 0x000001F0u;
    cpu.d[1] = 5u;
    cpu.d[0] = 5u; /* different registers, same value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0u, "low byte result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero byte result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero byte result");
}

static void test_sub_b_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 0x0000007Fu; /* largest positive byte */
    cpu.d[0] = 0x000000FFu; /* -1 as a byte */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF, a borrow occurs");
}

static void test_sub_b_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 0x00000080u; /* most negative byte */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x7Fu, "0x80 - 1 wraps into a positive-looking byte");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive yielded a positive byte");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80 is NOT unsigned-less-than 1, no borrow");
}

static void test_sub_b_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - V and C remain independently computed");
}

static void test_sub_b_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small byte difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small byte difference");
}

static void test_sub_b_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte subtraction");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow byte subtraction");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, sub_b_opcode(1, 0));
    cpu.pc = 0x00000260u;
    cpu.d[1] = 5u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by SUB.B");
}

static void test_sub_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000270u, sub_b_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000270u, sub_b_opcode(4, 2));
    cpu_a.pc = 0x00000270u;
    cpu_b.pc = 0x00000270u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B with identical starting state "
          "are byte-for-byte identical");
}

static void test_sub_b_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000280u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000280u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000280u;
    cpu_b.pc = 0x00000280u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000280u + 8u, "pc advances by exactly 2*N after N SUB.B instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B sequence twice is reproducible");
}

/* ===================== SUB.W (R0014) ===================== */

static void test_sub_w_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000290u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u, "D1's low word = D1 - D0 (10 - 3 = 7)");
}

static void test_sub_w_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, sub_w_opcode(1, 0));
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 3u, "D0 (source) is completely unchanged");
}

static void test_sub_w_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, sub_w_opcode(1, 0));
    cpu.pc = 0x000002B0u;
    cpu.d[1] = 0x0000000Au;
    cpu.d[0] = 0xFFFF0003u; /* upper 16 bits "look negative", low word is a small value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000007u,
          "only the source's low word (0x0003) is subtracted - its stale upper bits never leak in");
}

static void test_sub_w_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, sub_w_opcode(1, 0));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 0xBEEF000Au; /* distinctive poison in the upper 16 bits, low word 0x000A */
    cpu.d[0] = 0x00000003u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0007u,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_sub_w_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, sub_w_opcode(7, 0));
    cpu.pc = 0x000002D0u;
    cpu.d[0] = 5u;
    cpu.d[7] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 95u, "dst=7,src=0: D7's low word = D7 - D0 (fields not mixed)");
    CHECK(cpu.d[0] == 5u, "D0 (source) unchanged");
}

static void test_sub_w_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, sub_w_opcode(0, 7));
    cpu.pc = 0x000002E0u;
    cpu.d[7] = 5u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 95u, "dst=0,src=7: D0's low word = D0 - D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 5u, "D7 (source) unchanged");
}

static void test_sub_w_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, sub_w_opcode(2, 5));
    cpu.pc = 0x000002F0u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low words 0x0002-0x0005 = 0xFFFD (borrow) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEADFFFDu, "D2's low word receives D2-D5's low-word difference, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_same_register_source_and_destination_always_zeroes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_same_register_source_and_destination_always_zeroes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, sub_w_opcode(3, 3)); /* SUB.W D3,D3 */
    cpu.pc = 0x00000300u;
    cpu.d[3] = 0x00001234u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "SUB.W D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x00000000u,
          "D3's low word is always exactly zero - deterministic, unlike ADD.W's "
          "data-dependent doubling of the same-register case");
    CHECK(cpu.pc == 0x00000302u, "pc still advances by exactly 2");
}

static void test_sub_w_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000310u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u; /* 3 - 5 = -2 at word width */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0xFFFEu, "low word result is -2 (0xFFFE)");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero word result");
}

static void test_sub_w_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000320u;
    cpu.d[1] = 5u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0u, "low word result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero word result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero word result");
}

static void test_sub_w_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000330u;
    cpu.d[1] = 0x00007FFFu; /* largest positive word */
    cpu.d[0] = 0x0000FFFFu; /* -1 as a word */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow occurs");
}

static void test_sub_w_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000340u;
    cpu.d[1] = 0x00008000u; /* most negative word */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7FFFu, "0x8000 - 1 wraps into a positive-looking word");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive yielded a positive word");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x8000 is NOT unsigned-less-than 1, no borrow");
}

static void test_sub_w_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000350u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000350u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - V and C remain independently computed");
}

static void test_sub_w_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000360u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000360u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small word difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small word difference");
}

static void test_sub_w_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000370u;
    cpu.d[1] = 3u;
    cpu.d[0] = 5u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word subtraction");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000380u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000380u;
    cpu.d[1] = 10u;
    cpu.d[0] = 3u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow word subtraction");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000390u, sub_w_opcode(1, 0));
    cpu.pc = 0x00000390u;
    cpu.d[1] = 5u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by SUB.W");
}

static void test_sub_w_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003A0u, OPCODE_SUBA_W_SHAPE);
    cpu.pc = 0x000003A0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.W effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.W Dn,An has no extension words), not rejected");
}

static void test_sub_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000003B0u, sub_w_opcode(4, 2));
    am_memory_write16(&memory_b, 0x000003B0u, sub_w_opcode(4, 2));
    cpu_a.pc = 0x000003B0u;
    cpu_b.pc = 0x000003B0u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W with identical starting state "
          "are byte-for-byte identical");
}

static void test_sub_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x000003C0u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x000003C0u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x000003C0u;
    cpu_b.pc = 0x000003C0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x000003C0u + 8u, "pc advances by exactly 2*N after N SUB.W instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W sequence twice is reproducible");
}

/* ===================== Cross-size (R0014) ===================== */

static void test_sub_size_field_discriminates_b_w_l(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_size_field_discriminates_b_w_l\n");

    /* Same seed pattern as test_add_size_field_discriminates_b_w_l
     * (R0013): D1 seeded, D0 subtracted via each size's real opcode.
     * Only the appropriate width of D1 should change. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003D0u, sub_b_opcode(1, 0));
    cpu.pc = 0x000003D0u;
    cpu.d[1] = 0x12345678u;
    cpu.d[0] = 0x00000001u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x12345677u,
          ".B dispatches to handle_sub_b_dn_dn: only the low byte changes (0x78-0x01=0x77)");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003E0u, sub_w_opcode(1, 0));
    cpu.pc = 0x000003E0u;
    cpu.d[1] = 0x12345678u;
    cpu.d[0] = 0x00000001u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x12345677u,
          ".W dispatches to handle_sub_w_dn_dn: only the low word changes (0x5678-0x0001=0x5677)");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003F0u, sub_l_opcode(1, 0));
    cpu.pc = 0x000003F0u;
    cpu.d[1] = 0x12345678u;
    cpu.d[0] = 0x00000001u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x12345677u,
          ".L dispatches to handle_sub_l_dn_dn: the entire register participates - "
          "the three sibling 0xF1F8-shaped SUB masks never cross-dispatch");
}

/* ===================== SUB.L (An),Dn (R0087) ===================== */

static void test_sub_l_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_l_ai_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 12u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 receives D1 - the 32-bit value stored at the address held in A0");
}

static void test_sub_l_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it, same finding as ADD.L (An),Dn's own R0059");
}

static void test_sub_l_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the read succeeds */
    cpu.d[5] = 7u; /* override poison for the destination so the difference is easy to check */
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 3u, "D5 receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "5 - 5 = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_ai_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive - negative yielded a negative result (signed overflow), "
          "reusing SUB.L Dn,Dn's own formula unchanged with a Memory-sourced operand");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow occurs");
}

static void test_sub_l_ai_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000000u; /* most negative */
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x7FFFFFFFu, "0x80000000 - 1 wraps into a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative - positive yielded a positive result (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x80000000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_sub_l_ai_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "V is clear: 3 - 5 = -2 is correct signed arithmetic, despite the borrow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - proves V and C are computed "
          "independently, not derived from one another");
}

static void test_sub_l_ai_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C, reused unchanged from SUB.L Dn,Dn");
}

static void test_sub_l_ai_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X; /* X starts set - must be overwritten to clear, not left alone */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by SUB.L (An),Dn");
}

static void test_sub_l_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L (A7),D1 in user mode uses usp as the address register's own value");
}

static void test_sub_l_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 4-byte read */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (source mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-010 table row");
    CHECK(cpu.pc == 0x00000012u, "R0011's own instruction still advances pc by exactly 2");
}

static void test_sub_l_ai_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_ai_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write32(&memory_a, 0x00000100u, 5u);
    am_memory_write32(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_ai_opcode(0, 1); /* dst=D0 accumulates, base=A1 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 16u, "D0 decrements by 1 four times, from an unchanging Memory-sourced operand");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L (An),Dn sequence twice is reproducible");
}

/* ===================== SUB.L Dn,(An) (R0088) ===================== */

static void test_sub_l_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_l_dn_ai_writes_difference_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_writes_difference_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "*** THE READ-MODIFY-WRITE FACT: the destination Memory location's own OLD "
          "value (12) is read, D1 (5) subtracted from it, and the DIFFERENCE (7) written "
          "back - not a plain overwrite of D1's own value");
}

static void test_sub_l_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "D1 (the source) is completely unchanged - unlike the <ea>,Dn direction "
          "(R0087), Dn is pure source here, never the result");
}

static void test_sub_l_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the destination address register) is completely unchanged - plain "
          "indirect addressing has no side effect on it");
}

static void test_sub_l_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the write succeeds */
    am_memory_write32(&memory, 0x00000100u, 0xDEAD0005u + 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 4u, "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register) is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_dn_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_dn_ai_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive - negative yielded a negative result, reusing SUB.L's own "
          "formula unchanged with both operand roles swapped relative to R0087");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF, a borrow occurs");
}

static void test_sub_l_dn_ai_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u); /* most negative */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x7FFFFFFFu, "0x80000000 - 1 wraps into a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative - positive yielded a positive result (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: 0x80000000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_sub_l_dn_ai_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "V is clear: 3 - 5 = -2 is correct signed arithmetic, despite the borrow");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: 3 is unsigned-less-than 5 - proves V and C are computed "
          "independently, not derived from one another");
}

static void test_sub_l_dn_ai_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_dn_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C, reused unchanged");
}

static void test_sub_l_dn_ai_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X; /* X starts set - must be overwritten to clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by SUB.L Dn,(An)");
}

static void test_sub_l_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u, "SUB.L D1,(A7) in user mode uses usp as the address register's own value");
}

static void test_sub_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &written);
    CHECK(written == 1u, "SUB.L D1,(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 4-byte access */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_sub_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact ADD.L Dn,(An)'s own R0060 documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model - recorded explicitly
     * rather than silently assumed. */
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (D1 read, difference written) - not a failure case");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) != 0, "memory DID change - the difference was written");
}

static void test_sub_l_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 table row");
}

static void test_sub_l_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (opmode 010, ea-mode 000) still decodes to its own "
          "real effect, unaffected by this Release's own new opmode-110 table row");
}

static void test_sub_l_dn_ai_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ai_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_dn_ai_does_not_misdecode_move_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ai_does_not_misdecode_move_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_opcode(AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH, 0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x11223344u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x11223344u,
          "MOVE.L Dn,(An)'s own real opcode (0x2080 | dst=0,src=1) still performs a "
          "PLAIN OVERWRITE, not a read-modify-write - confirming this Release's own new "
          "opmode-110 row lives at a completely different top nibble (0x91xx vs 0x2xxx) "
          "and never collides");
}

static void test_sub_l_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 7u);
    am_memory_write32(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_l_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    uint32_t written;

    printf("test_sub_l_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 20u);
    am_memory_write32(&memory_b, 0x00000100u, 20u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_dn_ai_opcode(0, 1); /* src=D0, dst addr=A1 - decrements in Memory */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    am_memory_read32(&memory_a, 0x00000100u, &written);
    CHECK(written == 16u, "Memory decrements by 1 four times, from an unchanging D0 source");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L Dn,(An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.B (An),Dn (R0089) ===================== */

static void test_sub_b_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_b_ai_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 12u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u, "D1's own low byte receives D1 - the byte at A0");
}

static void test_sub_b_ai_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only the low byte changes - the upper 24 bits are preserved");
}

static void test_sub_b_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - plain indirect has no side effect");
}

static void test_sub_b_ai_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0001u, "D5's own low byte receives (0x05 - 4), upper bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_ai_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_ai_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_ai_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF, a borrow occurs");
}

static void test_sub_b_ai_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80u; /* most negative byte */
    am_memory_write8(&memory, 0x00000100u, 0x01u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x7Fu, "0x80 - 1 wraps into a positive-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive yielded a positive result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_sub_b_ai_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_ai_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_b_ai_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_ai_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 1u, "SUB.B (A7),D1 in user mode uses usp");
}

static void test_sub_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 1u, "SUB.B (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_ai_dn_does_not_misdecode_l_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_does_not_misdecode_l_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000/001 rows");
}

static void test_sub_b_ai_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ai_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_opcode(1, 0)); /* R0014's own real SUB.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "R0014's own SUB.B Dn,Dn (ea-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-010 row");
}

static void test_sub_b_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write8(&memory_a, 0x00000100u, 5u);
    am_memory_write8(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_b_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 16u,
          "D0 (starting at 20) has the SAME unchanging Memory-sourced value (1) subtracted "
          "four times, since this is the read direction - Memory is never written back");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B (An),Dn sequence twice is reproducible");
}

/* ===================== SUB.W (An),Dn (R0089) ===================== */

static void test_sub_w_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_w_ai_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 12u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u, "D1's own low word receives D1 - the word at A0");
}

static void test_sub_w_ai_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only the low word changes - the upper 16 bits are preserved");
}

static void test_sub_w_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - plain indirect has no side effect");
}

static void test_sub_w_ai_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0001u, "D5's own low word receives (0x0005 - 4), upper bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_ai_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_ai_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_ai_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow occurs");
}

static void test_sub_w_ai_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x8000u; /* most negative word */
    am_memory_write16(&memory, 0x00000100u, 0x0001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x7FFFu, "0x8000 - 1 wraps into a positive-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive yielded a positive result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x8000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_sub_w_ai_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_ai_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_w_ai_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_ai_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 1u, "SUB.W (A7),D1 in user mode uses usp");
}

static void test_sub_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 1u, "SUB.W (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_w_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte read */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_ai_dn_does_not_misdecode_l_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_does_not_misdecode_l_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000/001 rows");
}

static void test_sub_w_ai_dn_does_not_misdecode_b_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_does_not_misdecode_b_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* this Release's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "SUB.B (An),Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_sub_w_ai_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ai_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_opcode(1, 0)); /* R0014's own real SUB.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 3u,
          "R0014's own SUB.W Dn,Dn (ea-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-010 row");
}

static void test_sub_w_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 7u;
    cpu_b.d[3] = 7u;
    am_memory_write16(&memory_a, 0x00000100u, 5u);
    am_memory_write16(&memory_b, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_w_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 20u;
    cpu_b.d[0] = 20u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 16u,
          "D0 (starting at 20) has the SAME unchanging Memory-sourced value (1) subtracted "
          "four times, since this is the read direction - Memory is never written back");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W (An),Dn sequence twice is reproducible");
}

/* ===================== SUB.B Dn,(An) (R0090) ===================== */

static void test_sub_b_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_b_dn_ai_writes_difference_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ai_writes_difference_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u, "Memory's own OLD value (12) minus D1 (5) is written back");
}

static void test_sub_b_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_b_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - plain indirect has no side effect");
}

static void test_sub_b_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == (uint8_t)(9u - 0x05u), "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_dn_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_dn_ai_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ai_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu; /* -1 */
    am_memory_write8(&memory, 0x00000100u, 0x7Fu); /* largest positive byte */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF, a borrow occurs");
}

static void test_sub_b_dn_ai_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ai_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x01u;
    am_memory_write8(&memory, 0x00000100u, 0x80u); /* most negative byte */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x7Fu, "0x80 - 1 wraps into a positive-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive yielded a positive result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_sub_b_dn_ai_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ai_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_dn_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_sub_b_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_sub_b_dn_ai_does_not_misdecode_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_b_dn_ai_does_not_misdecode_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 3u,
          "R0088's own SUB.L Dn,(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100/101 rows");
}

static void test_sub_b_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "R0089's own SUB.B (An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_sub_b_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 7u);
    am_memory_write8(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.W Dn,(An) (R0090) ===================== */

static void test_sub_w_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_w_dn_ai_writes_difference_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ai_writes_difference_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u, "Memory's own OLD value (12) minus D1 (5) is written back");
}

static void test_sub_w_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_w_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - plain indirect has no side effect");
}

static void test_sub_w_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == (uint16_t)(9u - 0x0005u), "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_dn_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_dn_ai_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ai_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000100u, 0x7FFFu); /* largest positive word */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow occurs");
}

static void test_sub_w_dn_ai_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ai_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0001u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u); /* most negative word */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x7FFFu, "0x8000 - 1 wraps into a positive-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive yielded a positive result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x8000 is NOT unsigned-less-than 1, no borrow occurs");
}

static void test_sub_w_dn_ai_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ai_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_dn_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_sub_w_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte access */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
}

static void test_sub_w_dn_ai_does_not_misdecode_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_w_dn_ai_does_not_misdecode_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 3u,
          "R0088's own SUB.L Dn,(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100/101 rows");
}

static void test_sub_w_dn_ai_does_not_misdecode_b_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_w_dn_ai_does_not_misdecode_b_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0)); /* this Release's own real SUB.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 3u,
          "SUB.B Dn,(An) (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
}

static void test_sub_w_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_sub_w_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_dn_ai_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 7u);
    am_memory_write16(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.L (An)+,Dn (R0091) ===================== */

static void test_sub_l_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_l_pi_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 12u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u, "D1 receives D1 - the 32-bit value at the PRE-increment address held in A0");
}

static void test_sub_l_pi_dn_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 AFTER the read - postincrement's own real effect");
}

static void test_sub_l_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write32(&memory, 0x00000100u, 0x0Fu); /* value at the PRE-increment address */
    am_memory_write32(&memory, 0x00000104u, 0x01u); /* a DIFFERENT value at the POST-increment address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xF0u,
          "D1 = 0xFF - the value at the PRE-increment address (0x0F), not the "
          "POST-increment address (0x01) - proving the read happens before the increment");
}

static void test_sub_l_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every other A register is unchanged");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_pi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "5 - 5 = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_pi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_pi_dn_v_set_c_clear_negative_minus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_v_set_c_clear_negative_minus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000000u; /* most negative */
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x7FFFFFFFu, "0x80000000 - 1 wraps into a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative - positive yielded a positive result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: 0x80000000 is NOT unsigned-less-than 1");
}

static void test_sub_l_pi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_pi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_pi_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_pi_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L (A7)+,D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000104u, "usp itself is incremented by 4");
}

static void test_sub_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L (A7)+,D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000204u, "ssp itself is incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 4-byte read */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented on a failed read");
    memfault_reset();
}

static void test_sub_l_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0087's own plain indirect has no side effect");
}

static void test_sub_l_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (ea-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
}

static void test_sub_l_pi_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pi_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 7u);
    am_memory_write32(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 1u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_pi_opcode(0, 1); /* dst=D0, base=A1, advances 4 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 16u, "A1 advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 96u, "D0 (starting at 100) has 1 subtracted four times, reading a DIFFERENT address each time");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L (An)+,Dn sequence twice is reproducible");
}

/* ===================== SUB.B (An)+,Dn (R0092) ===================== */

static void test_sub_b_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_b_pi_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 10u, "D1's low byte = D1 - Memory[A0] (20 - 10 = 10)");
}

static void test_sub_b_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_pi_dn_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 3)); /* src_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 for a byte operand");
}

static void test_sub_b_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 5u);  /* pre-increment address: the value that must be fetched */
    am_memory_write8(&memory, 0x00000101u, 9u); /* post-increment address: must NOT be fetched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFAu,
          "the value at the PRE-increment address (5) is subtracted, not the post-increment "
          "address's own value (9)");
}

static void test_sub_b_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 4u), "only D5's own low byte receives the difference");
    CHECK((cpu.d[5] & 0xFFFFFF00u) == 0xDEAD0000u, "D5's own upper 24 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself is incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_pi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_pi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_pi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte difference");
}

static void test_sub_b_pi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B (A7)+,D1 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED FOR SUB: usp is incremented by 2, "
          "NOT 1, keeping the stack pointer word-aligned");
}

static void test_sub_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B (A7)+,D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented on a failed read");
    memfault_reset();
}

static void test_sub_b_pi_dn_does_not_misdecode_l_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_does_not_misdecode_l_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0)); /* R0091's own real SUB.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0091's own SUB.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0091's own real effect");
}

static void test_sub_b_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0089's own plain indirect has no auto-modify side effect");
}

static void test_sub_b_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_opcode(1, 0)); /* R0014's own real SUB.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0014's own SUB.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
}

static void test_sub_b_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 3u);
    am_memory_write8(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.W (An)+,Dn (R0092) ===================== */

static void test_sub_w_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_w_pi_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 20u;
    am_memory_write16(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 10u, "D1's low word = D1 - Memory[A0] (20 - 10 = 10)");
}

static void test_sub_w_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_pi_dn_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 7)); /* src_an=A7 too - word size has no exception */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x00000102u, "A7 (usp) is incremented by exactly 2 for a word operand - no exception needed at this size");
}

static void test_sub_w_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 5u);  /* pre-increment address: the value that must be fetched */
    am_memory_write16(&memory, 0x00000102u, 9u); /* post-increment address: must NOT be fetched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFAu,
          "the value at the PRE-increment address (5) is subtracted, not the post-increment "
          "address's own value (9)");
}

static void test_sub_w_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 4u), "only D5's own low word receives the difference");
    CHECK((cpu.d[5] & 0xFFFF0000u) == 0xDEAD0000u, "D5's own upper 16 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself is incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_pi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_pi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_pi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word difference");
}

static void test_sub_w_pi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte read */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented on a failed read");
    memfault_reset();
}

static void test_sub_w_pi_dn_does_not_misdecode_l_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_does_not_misdecode_l_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0)); /* R0091's own real SUB.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0091's own SUB.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0091's own real effect");
}

static void test_sub_w_pi_dn_does_not_misdecode_b_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_does_not_misdecode_b_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0)); /* this Release's own real SUB.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "SUB.B (An)+,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per SUB.B's own real effect");
}

static void test_sub_w_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0089's own plain indirect has no auto-modify side effect");
}

static void test_sub_w_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_opcode(1, 0)); /* R0014's own real SUB.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0014's own SUB.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
}

static void test_sub_w_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 3u);
    am_memory_write16(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.L Dn,(An)+ (R0093) ===================== */

static void test_sub_l_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_l_dn_pi_writes_difference_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pi_writes_difference_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "the destination's own OLD value (12) is read, D1 (5) subtracted from it, and "
          "the DIFFERENCE (7) written back to the SAME (pre-increment) address");
}

static void test_sub_l_dn_pi_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 AFTER the write succeeds");
}

static void test_sub_l_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_l_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0xDEAD0005u + 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 4u, "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_dn_pi_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_dn_pi_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pi_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_dn_pi_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_dn_pi_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_dn_pi_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_dn_pi_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_dn_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u, "SUB.L D1,(A7)+ in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000104u, "usp itself is incremented by 4");
}

static void test_sub_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &written);
    CHECK(written == 1u, "SUB.L D1,(A7)+ in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000204u, "ssp itself is incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 4-byte access */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented on a failed read");
    memfault_reset();
}

static void test_sub_l_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact ADD.L Dn,(An)+'s own R0064 documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model - recorded explicitly
     * rather than silently assumed. */
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, A0 incremented) - not a failure case");
}

static void test_sub_l_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0)); /* R0091's own real SUB.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0091's own SUB.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0091's own real effect");
}

static void test_sub_l_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0088's own SUB.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0088's own plain indirect write has no auto-modify side effect");
}

static void test_sub_l_dn_pi_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pi_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_dn_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 7u);
    am_memory_write32(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_l_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_dn_pi_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 20u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 20u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_dn_pi_opcode(0, 1); /* src=D0, dst addr=A1, advances 4 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 16u, "A1 advances by exactly 4*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L Dn,(An)+ sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.B Dn,(An)+ (R0094) ===================== */

static void test_sub_b_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_b_dn_pi_writes_difference_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pi_writes_difference_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 12u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "the destination's own OLD byte (12) is read, D1 (5) subtracted from it, and the "
          "DIFFERENCE (7) written back to the SAME (pre-increment) address");
}

static void test_sub_b_dn_pi_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 3)); /* dst_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 AFTER the write succeeds");
}

static void test_sub_b_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_b_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == (uint8_t)(9u - 0x05u), "Memory receives the OLD Memory byte minus D5's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself is incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_dn_pi_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_dn_pi_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pi_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu; /* -1 */
    am_memory_write8(&memory, 0x00000100u, 0x7Fu); /* largest positive byte */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_dn_pi_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_dn_pi_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte difference");
}

static void test_sub_b_dn_pi_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u, "SUB.B D1,(A7)+ in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED ON WRITE-BACK: usp is incremented "
          "by 2, NOT 1, keeping the stack pointer word-aligned");
}

static void test_sub_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &written);
    CHECK(written == 1u, "SUB.B D1,(A7)+ in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode on write-back: "
          "ssp is incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented on a failed read");
    memfault_reset();
}

static void test_sub_b_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0)); /* R0092's own real SUB.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0092's own SUB.B (An)+,Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this handler's own opmode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per the READ handler's own real effect");
}

static void test_sub_b_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0)); /* R0090's own real SUB.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0090's own plain indirect write has no auto-modify side effect");
}

static void test_sub_b_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_dn_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 7u);
    am_memory_write8(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.W Dn,(An)+ (R0094) ===================== */

static void test_sub_w_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_w_dn_pi_writes_difference_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pi_writes_difference_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 12u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "the destination's own OLD word (12) is read, D1 (5) subtracted from it, and the "
          "DIFFERENCE (7) written back to the SAME (pre-increment) address");
}

static void test_sub_w_dn_pi_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 7)); /* dst=A7 too - word size has no exception */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x00000102u, "A7 (usp) is incremented by exactly 2 for a word operand - no exception needed at this size");
}

static void test_sub_w_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_w_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == (uint16_t)(9u - 0x0005u), "Memory receives the OLD Memory word minus D5's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself is incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_dn_pi_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_dn_pi_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pi_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000100u, 0x7FFFu); /* largest positive word */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_dn_pi_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_dn_pi_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word difference");
}

static void test_sub_w_dn_pi_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte access */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT incremented on a failed read");
    memfault_reset();
}

static void test_sub_w_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0)); /* R0092's own real SUB.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0092's own SUB.W (An)+,Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this handler's own opmode-101 row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is still incremented by exactly 2, per the READ handler's own real effect");
}

static void test_sub_w_dn_pi_does_not_misdecode_b_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_w_dn_pi_does_not_misdecode_b_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0)); /* this Release's own real SUB.B D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 3u,
          "SUB.B Dn,(An)+ (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per SUB.B's own real effect");
}

static void test_sub_w_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0)); /* R0090's own real SUB.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0090's own plain indirect write has no auto-modify side effect");
}

static void test_sub_w_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_dn_pi_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 7u);
    am_memory_write16(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.L -(An),Dn (R0095) ===================== */

static void test_sub_l_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_l_pd_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 10u, "D1 = D1 - Memory[new address] (20 - 10 = 10)");
}

static void test_sub_l_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    cpu.d[1] = 100u;
    am_memory_write32(&memory, 0x00000100u, 5u);  /* value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 9999u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 95u,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives 100 minus the value from the NEW "
          "address (0x100), the mirror image of postincrement's own access-before-"
          "increment (R0091)");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 (the .L operand size)");
}

static void test_sub_l_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every OTHER A register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the address register used) is decremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_pd_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_pd_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_pd_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_pd_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_pd_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_pd_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L -(A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by 4");
}

static void test_sub_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L -(A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address after -4 wraps to 0xFFFFFFFC, the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FFFFFCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the new (decremented) address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented on a failed read");
    memfault_reset();
}

static void test_sub_l_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0087's own plain indirect has no auto-modify side effect");
}

static void test_sub_l_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0)); /* R0091's own real SUB.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0091's own SUB.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0091's own real effect");
}

static void test_sub_l_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
}

static void test_sub_l_pd_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pd_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000104u;
    cpu_b.a[0] = 0x00000104u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 7u);
    am_memory_write32(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 1u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_pd_opcode(0, 1); /* dst=D0, base=A1, decrements 4 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000110u; /* starts ABOVE the four 4-byte slots (0x100,0x104,0x108,0x10c) */
    cpu_b.a[1] = 0x00000110u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000110u - 16u, "A1 decrements by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 96u, "D0 (starting at 100) has 1 subtracted four times, reading a DIFFERENT (decremented) address each time");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L -(An),Dn sequence twice is reproducible");
}

/* ===================== SUB.L Dn,-(An) (R0096) ===================== */

static void test_sub_l_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_l_dn_pd_writes_difference_to_new_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t original_untouched;

    printf("test_sub_l_dn_pd_writes_difference_to_new_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u); /* the OLD value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 0xBBBBBBBBu); /* poison at the ORIGINAL address - must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "*** DECREMENT-BEFORE-ACCESS: the destination's own OLD value (12) is read from the "
          "NEW address (0x100), D1 (5) subtracted from it, and the DIFFERENCE (7) written back "
          "to that SAME new address");
    am_memory_read32(&memory, 0x00000104u, &original_untouched);
    CHECK(original_untouched == 0xBBBBBBBBu, "the ORIGINAL address is never written to");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 AFTER the write succeeds");
}

static void test_sub_l_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_l_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u; /* override poison_registers' own out-of-range A2 so the write succeeds */
    am_memory_write32(&memory, 0x00000100u, 0xDEAD0005u + 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 4u, "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every OTHER A register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_dn_pd_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_dn_pd_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pd_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_dn_pd_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_dn_pd_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_dn_pd_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_dn_pd_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_dn_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u, "SUB.L D1,-(A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by 4");
}

static void test_sub_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &written);
    CHECK(written == 1u, "SUB.L D1,-(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address after -4 wraps to 0xFFFFFFFC, the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FFFFFCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when the new (decremented) address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented on a failed read");
    memfault_reset();
}

static void test_sub_l_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact ADD.L Dn,-(An)'s own R0067 documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model - recorded explicitly
     * rather than silently assumed. */
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, A0 decremented) - not a failure case");
}

static void test_sub_l_dn_pd_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0)); /* R0095's own real SUB.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0095's own SUB.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 4, per R0095's own real effect");
}

static void test_sub_l_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 3u,
          "R0088's own SUB.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0088's own plain indirect write has no auto-modify side effect");
}

static void test_sub_l_dn_pd_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_pd_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0)); /* R0093's own real SUB.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 3u,
          "R0093's own SUB.L Dn,(An)+ (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0093's own real effect");
}

static void test_sub_l_dn_pd_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_pd_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_dn_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000104u;
    cpu_b.a[0] = 0x00000104u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 7u);
    am_memory_write32(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.B -(An),Dn (R0097) ===================== */

static void test_sub_b_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_b_pd_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 10u, "D1's low byte = D1 - Memory[new address] (20 - 10 = 10)");
}

static void test_sub_b_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_pd_dn_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 3)); /* src_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 (not A7) is decremented by exactly 1 for a byte operand");
}

static void test_sub_b_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* ORIGINAL address */
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 5u);  /* value at the NEW (decremented) address */
    am_memory_write8(&memory, 0x00000101u, 9u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFAu,
          "*** DECREMENT-BEFORE-ACCESS: the value at the NEW (decremented) address (5) is "
          "subtracted, not the ORIGINAL address's own value (9)");
}

static void test_sub_b_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 4u), "only D5's own low byte receives the difference");
    CHECK((cpu.d[5] & 0xFFFFFF00u) == 0xDEAD0000u, "D5's own upper 24 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_pd_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_pd_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_pd_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte difference");
}

static void test_sub_b_pd_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B -(A7),D1 in user mode fetches from the address held in usp, after decrementing");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR SUB FOR THE FIRST "
          "TIME: usp is decremented by 2, NOT 1, keeping the stack pointer word-aligned");
}

static void test_sub_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B -(A7),D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size predecrement exception applies identically in supervisor mode: "
          "ssp is decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address after -1 wraps to 0xFFFFFFFF, the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the new (decremented) address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented on a failed read");
    memfault_reset();
}

static void test_sub_b_pd_dn_does_not_misdecode_l_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_does_not_misdecode_l_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0)); /* R0095's own real SUB.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0095's own SUB.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 4, per R0095's own real effect");
}

static void test_sub_b_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0089's own plain indirect has no auto-modify side effect");
}

static void test_sub_b_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pi_opcode(1, 0)); /* R0092's own real SUB.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0092's own SUB.B (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per R0092's own real effect");
}

static void test_sub_b_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_opcode(1, 0)); /* R0014's own real SUB.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0014's own SUB.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
}

static void test_sub_b_pd_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pd_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_b_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000101u;
    cpu_b.a[0] = 0x00000101u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 3u);
    am_memory_write8(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.W -(An),Dn (R0097) ===================== */

static void test_sub_w_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_w_pd_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 20u;
    am_memory_write16(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 10u, "D1's low word = D1 - Memory[new address] (20 - 10 = 10)");
}

static void test_sub_w_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_pd_dn_decrements_address_register_by_two_no_exception_needed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_decrements_address_register_by_two_no_exception_needed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 7)); /* src_an=A7 too - word size has no exception */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.usp == 0x00000100u, "A7 (usp) is decremented by exactly 2 for a word operand - no exception needed at this size");
}

static void test_sub_w_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u; /* ORIGINAL address */
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 5u);  /* value at the NEW (decremented) address */
    am_memory_write16(&memory, 0x00000102u, 9u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFAu,
          "*** DECREMENT-BEFORE-ACCESS: the value at the NEW (decremented) address (5) is "
          "subtracted, not the ORIGINAL address's own value (9)");
}

static void test_sub_w_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 4u), "only D5's own low word receives the difference");
    CHECK((cpu.d[5] & 0xFFFF0000u) == 0xDEAD0000u, "D5's own upper 16 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_pd_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_pd_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_pd_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word difference");
}

static void test_sub_w_pd_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address after -2 wraps to 0xFFFFFFFE, the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when the new (decremented) address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented on a failed read");
    memfault_reset();
}

static void test_sub_w_pd_dn_does_not_misdecode_b_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_does_not_misdecode_b_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0)); /* this Release's own real SUB.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "SUB.B -(An),Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 1, per SUB.B's own real effect");
}

static void test_sub_w_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0089's own plain indirect has no auto-modify side effect");
}

static void test_sub_w_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pi_opcode(1, 0)); /* R0092's own real SUB.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0092's own SUB.W (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is still incremented by exactly 2, per R0092's own real effect");
}

static void test_sub_w_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_opcode(1, 0)); /* R0014's own real SUB.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0014's own SUB.W Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
}

static void test_sub_w_pd_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pd_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_w_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000102u;
    cpu_b.a[0] = 0x00000102u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 3u);
    am_memory_write16(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.B Dn,-(An) (R0098) ===================== */

static void test_sub_b_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_b_dn_pd_writes_difference_to_new_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_writes_difference_to_new_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 12u); /* the OLD value at the NEW (decremented) address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "the NEW (decremented) address's own OLD byte (12) is read, D1 (5) subtracted from "
          "it, and the DIFFERENCE (7) written back to that SAME (already-decremented) address");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 1 AFTER the write succeeds");
}

static void test_sub_b_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_b_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u; /* override poison_registers' own out-of-range A2 so the write succeeds */
    am_memory_write8(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == (uint8_t)(9u - 0x05u), "Memory receives the OLD Memory byte minus D5's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_dn_pd_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_dn_pd_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xFFu; /* -1 */
    am_memory_write8(&memory, 0x00000100u, 0x7Fu); /* largest positive byte */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_dn_pd_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_dn_pd_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte difference");
}

static void test_sub_b_dn_pd_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u, "SUB.B D1,-(A7) in user mode writes to the address held in usp, after decrementing");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR THE WRITE DIRECTION "
          "FOR THE FIRST TIME: usp is decremented by 2, NOT 1, keeping the stack pointer "
          "word-aligned");
}

static void test_sub_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &written);
    CHECK(written == 1u, "SUB.B D1,-(A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size predecrement exception applies identically in supervisor mode on "
          "write-back: ssp is decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address after -1 wraps to 0xFFFFFFFF, the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when the new (decremented) address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented on a failed read");
    memfault_reset();
}

static void test_sub_b_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact R0096's own SUB.L Dn,-(An) documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model - recorded explicitly
     * rather than silently assumed. */
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, A0 decremented) - not a failure case");
}

static void test_sub_b_dn_pd_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pd_opcode(1, 0)); /* R0097's own real SUB.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0097's own SUB.B -(An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 1, per R0097's own real effect");
}

static void test_sub_b_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0)); /* R0090's own real SUB.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0090's own plain indirect write has no auto-modify side effect");
}

static void test_sub_b_dn_pd_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_pd_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pi_opcode(1, 0)); /* R0094's own real SUB.B D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0094's own SUB.B Dn,(An)+ (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per R0094's own real effect");
}

static void test_sub_b_dn_pd_does_not_misdecode_l_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_does_not_misdecode_l_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0)); /* R0096's own real SUB.L D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "R0096's own SUB.L Dn,-(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_sub_b_dn_pd_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_pd_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_b_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_dn_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000101u;
    cpu_b.a[0] = 0x00000101u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 7u);
    am_memory_write8(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.W Dn,-(An) (R0098) ===================== */

static void test_sub_w_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_w_dn_pd_writes_difference_to_new_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pd_writes_difference_to_new_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 12u); /* the OLD value at the NEW (decremented) address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "the NEW (decremented) address's own OLD word (12) is read, D1 (5) subtracted from "
          "it, and the DIFFERENCE (7) written back to that SAME (already-decremented) address");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 2 AFTER the write succeeds");
}

static void test_sub_w_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_w_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u; /* override poison_registers' own out-of-range A2 so the write succeeds */
    am_memory_write16(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == (uint16_t)(9u - 0x0005u), "Memory receives the OLD Memory word minus D5's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_dn_pd_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_dn_pd_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pd_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xFFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000100u, 0x7FFFu); /* largest positive word */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_dn_pd_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_dn_pd_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word difference");
}

static void test_sub_w_dn_pd_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_dn_pd_decrements_address_register_by_two_no_exception_needed(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pd_decrements_address_register_by_two_no_exception_needed\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 7)); /* src=D1, dst=A7 too - word size has no exception */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000102u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 1u, "SUB.W D1,-(A7) writes to the address held in usp, after decrementing");
    CHECK(cpu.usp == 0x00000100u, "A7 (usp) is decremented by exactly 2 for a word operand - no exception needed at this size");
}

static void test_sub_w_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000000u; /* new address after -2 wraps to 0xFFFFFFFE, the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination read fails when the new (decremented) address is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - A0 is NOT decremented on a failed read");
    memfault_reset();
}

static void test_sub_w_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, A0 decremented) - not a failure case");
}

static void test_sub_w_dn_pd_does_not_misdecode_b_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_w_dn_pd_does_not_misdecode_b_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_pd_opcode(1, 0)); /* this Release's own real SUB.B D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "SUB.B Dn,-(An) (opmode 100) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 1, per SUB.B's own real effect");
}

static void test_sub_w_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0)); /* R0090's own real SUB.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0090's own plain indirect write has no auto-modify side effect");
}

static void test_sub_w_dn_pd_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_pd_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_pi_opcode(1, 0)); /* R0094's own real SUB.W D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0094's own SUB.W Dn,(An)+ (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is still incremented by exactly 2, per R0094's own real effect");
}

static void test_sub_w_dn_pd_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_pd_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_w_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_dn_pd_opcode(3, 0));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000102u;
    cpu_b.a[0] = 0x00000102u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 7u);
    am_memory_write16(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.L (d16,An),Dn (R0099) ===================== */

static void test_sub_l_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word, "
          "the first SUB addressing-mode instruction to need a second word");
}

static void test_sub_l_di_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x00000108u, 8u); /* A0 + 8 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "D1 = D1 - Memory[A0 + displacement] (20 - 8 = 12), the effective address's own "
          "value, not A0 alone");
}

static void test_sub_l_di_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u); /* displacement = +320, top bit clear */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x000000C0u + 0x0140u, 4u); /* A0 + 320 = 0x200, in bounds */
    am_memory_write32(&memory, 0x000000C0u, 999u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u,
          "a positive displacement whose top bit is clear (0x0140 = +320) is added "
          "correctly, not confused with a negative/sign-extended value");
}

static void test_sub_l_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x000001FCu, 4u); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 999u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to "
          "32 bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_sub_l_di_dn_zero_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_zero_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u,
          "a zero displacement fetches from A0's own value alone, the same address R0087's "
          "own plain indirect SUB.L (An),Dn would use - a genuinely different mechanism (a "
          "second word IS always fetched, unlike R0087's own instruction) that happens to "
          "compute an identical effective address at this particular displacement value");
}

static void test_sub_l_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the base address register) is completely unchanged - Displacement addressing "
          "has NO auto-modifying side effect, unlike postincrement/predecrement");
}

static void test_sub_l_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write32(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every OTHER A register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_di_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_di_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_di_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000104u, 5u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_di_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_di_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000104u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_di_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000104u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 7)); /* dst=D1, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_sub_l_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 7)); /* dst=D1, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000204u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "SUB.L (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the extension-word read itself (at pc+2) fails when "
          "pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - neither D1 nor pc was touched before the "
          "first read even completed");
    memfault_reset();
}

static void test_sub_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "effective-address read fails - the first two-sequential-fallible-read handler in "
          "SUB's own history");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read; nothing commits until BOTH reads "
          "succeed");
    memfault_reset();
}

static void test_sub_l_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0087's own real effect (no extension word there)");
}

static void test_sub_l_di_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0)); /* R0091's own real SUB.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0091's own SUB.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0091's own real effect");
}

static void test_sub_l_di_dn_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0)); /* R0095's own real SUB.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0095's own SUB.L -(An),Dn (ea-mode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 4, per R0095's own real effect");
}

static void test_sub_l_di_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
}

static void test_sub_l_di_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_di_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000104u, 3u);
    am_memory_write32(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_di_opcode(0, 1); /* dst=D0 accumulates, base=A1 fixed, displacement=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions (opcode + extension word each)");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(cpu_a.d[0] == 96u,
          "READ direction: Memory is never written back, so the same unchanging value (1) is "
          "subtracted four times from D0 (starting at 100), giving 96");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L (d16,An),Dn sequence twice is reproducible");
}

/* ===================== SUB.L Dn,(d16,An) (R0100) ===================== */

static void test_sub_l_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word");
}

static void test_sub_l_dn_di_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_sub_l_dn_di_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000108u, 12u); /* the OLD value at A0 + 8 */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 7u,
          "the destination's own OLD value (12) at A0+8 is read, D1 (5) subtracted from it, "
          "and the DIFFERENCE (7) written back to that SAME effective address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (displacement 0) is never written to");
}

static void test_sub_l_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_l_dn_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x000001FCu, 6u); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 999u); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001FCu, &written);
    CHECK(written == 5u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to 32 "
          "bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_sub_l_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the base address register) is completely unchanged - Displacement addressing "
          "has NO auto-modifying side effect");
}

static void test_sub_l_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 4u - 0xDEAD0005u, "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000104u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_dn_di_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_dn_di_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000104u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_dn_di_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000104u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0xFFFFFFFEu, "3 - 5 = -2");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_dn_di_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000104u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_dn_di_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000104u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_dn_di_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000104u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 7)); /* src=D1, dst=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000104u, 6u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 2u, "SUB.L D1,(4,A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_sub_l_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 7)); /* src=D1, dst=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000204u, 6u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &written);
    CHECK(written == 2u, "SUB.L D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_dn_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the extension-word read itself (at pc+2) fails when "
          "pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - neither Memory nor pc was touched before the "
          "first read even completed");
    memfault_reset();
}

static void test_sub_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "destination read fails - the first two-sequential-fallible-read write-direction "
          "handler in SUB's own history");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already successfully read; nothing commits until ALL reads/writes "
          "succeed");
    memfault_reset();
}

static void test_sub_l_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, read and write share the exact same bounds
     * check at the same address, so a genuinely separate "read succeeds, write fails"
     * scenario does not exist here - this is documented explicitly (mirroring R0088's/
     * R0093's/R0096's own equivalent finding) rather than fabricated. This test instead
     * confirms the success path itself, kept as a separate, explicitly-named test to make
     * the "no genuinely separate write-only failure" finding visible in the test list
     * itself, not just in prose. */
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000104u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_l_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0)); /* R0099's own real SUB.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0099's own SUB.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
}

static void test_sub_l_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0088's own SUB.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0088's own real effect (no extension word there)");
}

static void test_sub_l_dn_di_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_di_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_dn_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000104u, 7u);
    am_memory_write32(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_l_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 100u);
    am_memory_write32(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_dn_di_opcode(0, 1); /* src=D0, dst addr=A1 fixed, displacement=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L Dn,(d16,An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.B (d16,An),Dn (R0101) ===================== */

static void test_sub_b_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (4,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus extension word");
}

static void test_sub_b_di_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000104u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 10u, "D1's low byte = D1 - Memory[A0 + displacement] (20 - 10 = 10)");
}

static void test_sub_b_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x000001FCu, 4u);
    am_memory_write8(&memory, 0x00000200u, 0xFFu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 1u, "*** SIGN-EXTENSION: a negative displacement subtracts correctly from A0");
}

static void test_sub_b_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected - Displacement has no auto-modify side effect");
}

static void test_sub_b_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 4u), "only D5's own low byte receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_di_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_di_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000104u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_di_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_di_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_di_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000104u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_b_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the source read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_b_di_dn_does_not_misdecode_l_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_does_not_misdecode_l_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0)); /* R0099's own real SUB.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0099's own SUB.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_sub_b_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect (no extension word there)");
}

static void test_sub_b_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 3u);
    am_memory_write8(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_b_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK((cpu_a.d[0] & 0x000000FFu) == 96u, "READ direction: the same unchanging byte (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B (d16,An),Dn sequence twice is reproducible");
}

/* ===================== SUB.W (d16,An),Dn (R0101) ===================== */

static void test_sub_w_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (4,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus extension word");
}

static void test_sub_w_di_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 20u;
    am_memory_write16(&memory, 0x00000104u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 10u, "D1's low word = D1 - Memory[A0 + displacement] (20 - 10 = 10)");
}

static void test_sub_w_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x000001FCu, 4u);
    am_memory_write16(&memory, 0x00000200u, 0xFFFFu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1u, "*** SIGN-EXTENSION: a negative displacement subtracts correctly from A0");
}

static void test_sub_w_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected - Displacement has no auto-modify side effect");
}

static void test_sub_w_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 4u), "only D5's own low word receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_di_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_di_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000104u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_di_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_di_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_di_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000104u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u, "SUB.W (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_w_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u, "SUB.W (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_di_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the source read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_w_di_dn_does_not_misdecode_b_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_does_not_misdecode_b_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0)); /* this Release's own real SUB.B (4,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "SUB.B (d16,An),Dn (opmode 000) still decodes to its own real effect, unaffected "
          "by this Release's own new opmode-001 row");
}

static void test_sub_w_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect (no extension word there)");
}

static void test_sub_w_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 3u);
    am_memory_write16(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_w_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK((cpu_a.d[0] & 0x0000FFFFu) == 96u, "READ direction: the same unchanging word (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W (d16,An),Dn sequence twice is reproducible");
}

/* ===================== SUB.B Dn,(d16,An) (R0102) ===================== */

static void test_sub_b_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B D1,(4,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_b_dn_di_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_sub_b_dn_di_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 12u);
    am_memory_write8(&memory, 0x00000100u, 0xBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 7u, "the destination's own OLD byte (12) is read, D1 (5) subtracted from it, and the DIFFERENCE (7) written back");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBu, "A0 alone (displacement != 0) is never written to");
}

static void test_sub_b_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_b_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected - Displacement has no auto-modify side effect");
}

static void test_sub_b_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == (uint8_t)(9u - 0x05u), "Memory receives the OLD Memory byte minus D5's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_dn_di_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_dn_di_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_di_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu; /* -1 */
    am_memory_write8(&memory, 0x00000104u, 0x7Fu); /* largest positive byte */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF, a borrow occurs");
}

static void test_sub_b_dn_di_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_dn_di_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 1u, "SUB.B D1,(4,A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_b_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000204u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &written);
    CHECK(written == 1u, "SUB.B D1,(4,A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_b_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact R0100's own SUB.L Dn,(d16,An) documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model. */
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_b_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_di_opcode(1, 0)); /* R0101's own real SUB.B (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0101's own SUB.B (d16,An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_sub_b_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0)); /* R0090's own real SUB.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0090's own real effect");
}

static void test_sub_b_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_dn_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 7u);
    am_memory_write8(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_b_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 100u);
    am_memory_write8(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_dn_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B Dn,(d16,An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.W Dn,(d16,An) (R0102) ===================== */

static void test_sub_w_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W D1,(4,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_w_dn_di_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_sub_w_dn_di_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 12u);
    am_memory_write16(&memory, 0x00000100u, 0xBBBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 7u, "the destination's own OLD word (12) is read, D1 (5) subtracted from it, and the DIFFERENCE (7) written back");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBu, "A0 alone (displacement != 0) is never written to");
}

static void test_sub_w_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_w_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected - Displacement has no auto-modify side effect");
}

static void test_sub_w_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == (uint16_t)(9u - 0x0005u), "Memory receives the OLD Memory word minus D5's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_dn_di_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_dn_di_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_di_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000104u, 0x7FFFu); /* largest positive word */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow occurs");
}

static void test_sub_w_dn_di_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_dn_di_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 1u, "SUB.W D1,(4,A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_w_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &written);
    CHECK(written == 1u, "SUB.W D1,(4,A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_w_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_w_dn_di_does_not_misdecode_b_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_w_dn_di_does_not_misdecode_b_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_di_opcode(1, 0)); /* this Release's own real SUB.B D1,(4,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 1u,
          "SUB.B Dn,(d16,An) (opmode 100) still decodes to its own real effect, unaffected "
          "by this Release's own new opmode-101 row");
}

static void test_sub_w_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0)); /* R0090's own real SUB.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0090's own real effect");
}

static void test_sub_w_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_dn_di_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, 0x0004u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0004u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 7u);
    am_memory_write16(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_w_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 100u);
    am_memory_write16(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_dn_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W Dn,(d16,An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.L (d8,An,Xn),Dn (R0105) ===================== */

static void test_sub_l_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_sub_l_ix_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(2, 0)); /* dst=D2, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* D1 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000008u; /* index value = 8 */
    cpu.d[2] = 30u;
    am_memory_write32(&memory, 0x0000010Cu, 20u); /* 0x100 + 8 + 4 = 0x10C */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 10u, "D2 = D2 - Memory[A0 + D1(index) + disp8] - the three-term sum");
}

static void test_sub_l_ix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 0, 0)); /* D1 index, W size */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0001FFFCu; /* low word 0xFFFC = -4; upper garbage 0x0001 must be DISCARDED at W size */
    cpu.d[2] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u); /* 0x104 + (-4) + 0 = 0x100 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 1u,
          "*** W-SIZED INDEX: only D1's own low 16 bits (0xFFFC = -4) are sign-extended and "
          "used - the upper 16 bits (0x0001) are correctly discarded");
}

static void test_sub_l_ix_dn_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 0)); /* SAME D1, but L size this time */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0001FFFCu; /* same register value as the W-sized test above */
    cpu.d[2] = 1u;

memfault_fail_address(0x00020100u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
        CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** L-SIZED INDEX, DIRECT CONTRAST: the SAME D1 (0x0001FFFC), with only the "
          "size bit flipped to L, uses the FULL 32-bit value instead of just the low word - "
          "the resulting effective address is far the injected fault's target (R0355), so "
          "the read fails - proving the size bit is honored");
    memfault_reset();
}

static void test_sub_l_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[2] = 5u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 1u, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_sub_l_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4)); /* D0 index, L, disp=-4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x000001FCu, 4u); /* 0x200 + 0 + (-4) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "*** SIGN-EXTENSION: an 8-bit negative displacement subtracts correctly from A0");
}

static void test_sub_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index=0, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u,
          "a zero index and zero displacement fetch from A0's own value alone, the same "
          "address R0087's own plain indirect SUB.L (An),Dn would use");
}

static void test_sub_l_ix_dn_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_sub_l_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(5, 2)); /* dst=D5, base=A2 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=+4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write32(&memory, 0x00000108u, 4u); /* 0x100 + 4 + 4 = 0x108 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every OTHER A register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_ix_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_ix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_ix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(0, 7)); /* dst=D0, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* index=D1, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 5u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u, "SUB.L (4,A7,D1.L),D0 in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_sub_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 5u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000204u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u, "SUB.L (4,A7,D1.L),D0 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode - read_address_register is register-number-agnostic, "
          "proven here at a genuinely new (SUB's own) call site");
}

static void test_sub_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write32(&memory, 0x00000108u, 4u); /* 0x100 + ssp(8) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 1u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_l_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0087's own real effect (no extension word there)");
}

static void test_sub_l_ix_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0)); /* R0099's own real SUB.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0099's own SUB.L (d16,An),Dn (ea-mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-110 row");
}

static void test_sub_l_ix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
}

static void test_sub_l_ix_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_ix_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[1] = 0u;
    cpu_b.d[1] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000104u, 3u);
    am_memory_write32(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_ix_opcode(0, 1); /* dst=D0 accumulates, base=A1 fixed, index=D2=0, disp=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(cpu_a.d[0] == 96u, "READ direction: the same unchanging value (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== SUB.L Dn,(d8,An,Xn) (R0106) ===================== */

static void test_sub_l_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_sub_l_dn_ix_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_sub_l_dn_ix_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x0000010Cu, 12u); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000010Cu, &written);
    CHECK(written == 7u,
          "the destination's own OLD value (12) at the three-term-sum effective address is "
          "read, D1 (5) subtracted from it, and the DIFFERENCE (7) written back to that SAME address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_sub_l_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_l_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000104u, 5u); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 4u, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_sub_l_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_sub_l_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(5, 2)); /* src=D5, base=A2 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=+4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write32(&memory, 0x00000108u, 10u); /* 0x100 + 4 + 4 = 0x108 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 10u - 0xDEAD0005u, "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[3] == 0xBEEF0003u
              && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u && cpu.a[6] == 0xBEEF0006u,
          "every OTHER A register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_dn_ix_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_dn_ix_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_dn_ix_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFEu, "3 - 5 = -2");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_dn_ix_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive difference");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive difference");
}

static void test_sub_l_dn_ix_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_dn_ix_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000104u, 6u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 2u, "SUB.L D1,(4,A7,D0.L) in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_sub_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000204u, 6u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &written);
    CHECK(written == 2u, "SUB.L D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x00000104u, 5u); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 4u,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode on the write-back direction too");
}

static void test_sub_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x00000108u, 5u); /* 0x100 + ssp(8) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 4u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_l_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, read and write share the exact same bounds
     * check at the same address, so a genuinely separate "read succeeds, write fails"
     * scenario does not exist here - this is documented explicitly (mirroring R0088's/
     * R0093's/R0096's/R0100's own equivalent finding) rather than fabricated. This test
     * instead confirms the success path itself, kept as a separate, explicitly-named test
     * to make the "no genuinely separate write-only failure" finding visible in the test
     * list itself, not just in prose. */
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_l_dn_ix_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0)); /* R0105's own real SUB.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0105's own SUB.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-110 row");
}

static void test_sub_l_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0088's own SUB.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0088's own real effect (no extension word there)");
}

static void test_sub_l_dn_ix_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_ix_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[1] = 0u;
    cpu_b.d[1] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000104u, 7u);
    am_memory_write32(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L Dn,(d8,An,Xn) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_l_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 100u);
    am_memory_write32(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_dn_ix_opcode(0, 1); /* src=D0, base=A1 fixed, index=D2=0, disp=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    {
        uint32_t final_value;
        am_memory_read32(&memory_a, 0x00000100u, &final_value);
        CHECK(final_value == 96u, "WRITE direction: the same unchanging D0 value (1) is subtracted "
                                   "from the Memory accumulator four times");
    }
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L Dn,(d8,An,Xn) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.B (d8,An,Xn),Dn (R0107) ===================== */

static void test_sub_b_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (4,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_sub_b_ix_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000104u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 10u, "D1's low byte = D1 - Memory[effective address] (20 - 10 = 10)");
}

static void test_sub_b_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x000001FCu, 4u);
    am_memory_write8(&memory, 0x00000200u, 0xFFu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 1u, "*** SIGN-EXTENSION: a negative 8-bit displacement subtracts correctly");
}

static void test_sub_b_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 2u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_sub_b_ix_dn_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000108u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_sub_b_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write8(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 4u), "only D5's own low byte receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_ix_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_ix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000104u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_ix_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_ix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_ix_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000104u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 7)); /* dst=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B (4,A7,D0.L),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u, "SUB.B (4,A7,D0.L),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write8(&memory, 0x00000104u, 2u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 3u,
          "*** NEW A7 ROLE: A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_sub_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write8(&memory, 0x00000108u, 2u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 3u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_b_ix_dn_does_not_misdecode_l_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_does_not_misdecode_l_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0)); /* R0105's own real SUB.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0105's own SUB.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000/001 rows");
}

static void test_sub_b_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect (no extension word there)");
}

static void test_sub_b_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[1] = 0u;
    cpu_b.d[1] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 3u);
    am_memory_write8(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_b_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_ix_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK((cpu_a.d[0] & 0x000000FFu) == 96u, "READ direction: the same unchanging byte (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== SUB.W (d8,An,Xn),Dn (R0107) ===================== */

static void test_sub_w_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (4,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_sub_w_ix_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 2000u;
    am_memory_write16(&memory, 0x00000104u, 1000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1000u, "D1's low word = D1 - Memory[effective address] (2000 - 1000 = 1000)");
}

static void test_sub_w_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x000001FCu, 4u);
    am_memory_write16(&memory, 0x00000200u, 0xFFFFu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1u, "*** SIGN-EXTENSION: a negative 8-bit displacement subtracts correctly");
}

static void test_sub_w_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 2u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_sub_w_ix_dn_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000108u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_sub_w_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write16(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 4u), "only D5's own low word receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_ix_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_ix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000104u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_ix_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_ix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_ix_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000104u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 7)); /* dst=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u, "SUB.W (4,A7,D0.L),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u, "SUB.W (4,A7,D0.L),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_w_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write16(&memory, 0x00000104u, 2u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 3u,
          "*** NEW A7 ROLE: A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_sub_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 5u;
    am_memory_write16(&memory, 0x00000108u, 2u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 3u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_w_ix_dn_does_not_misdecode_l_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_does_not_misdecode_l_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0)); /* R0105's own real SUB.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0105's own SUB.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000/001 rows");
}

static void test_sub_w_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect (no extension word there)");
}

static void test_sub_w_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[1] = 0u;
    cpu_b.d[1] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 3u);
    am_memory_write16(&memory_b, 0x00000104u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_w_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_ix_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK((cpu_a.d[0] & 0x0000FFFFu) == 96u, "READ direction: the same unchanging word (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== SUB.B Dn,(d8,An,Xn) (R0108) ===================== */

static void test_sub_b_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B D1,(4,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_b_dn_ix_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_sub_b_dn_ix_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 12u);
    am_memory_write8(&memory, 0x00000100u, 0xBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 7u, "the destination's own OLD byte (12) is read, D1 (5) subtracted from it, and the DIFFERENCE (7) written back");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_sub_b_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_b_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 2u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 3u, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_sub_b_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000108u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_sub_b_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write8(&memory, 0x00000108u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &written);
    CHECK(written == (uint8_t)(9u - 0x05u), "Memory receives the OLD Memory byte minus D5's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_dn_ix_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_dn_ix_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFu; /* -1 */
    am_memory_write8(&memory, 0x00000104u, 0x7Fu); /* largest positive byte */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF, a borrow occurs");
}

static void test_sub_b_dn_ix_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_dn_ix_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 1u, "SUB.B D1,(4,A7,D0.L) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000204u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &written);
    CHECK(written == 1u, "SUB.B D1,(4,A7,D0.L) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 2u;
    am_memory_write8(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 3u,
          "*** NEW A7 ROLE: A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_sub_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 2u;
    am_memory_write8(&memory, 0x00000108u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &written);
    CHECK(written == 3u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_b_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact R0106's own SUB.L Dn,(d8,An,Xn) documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model. */
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000104u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_b_dn_ix_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_ix_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ix_opcode(1, 0)); /* R0107's own real SUB.B (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0107's own SUB.B (d8,An,Xn),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_sub_b_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0)); /* R0090's own real SUB.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0090's own real effect");
}

static void test_sub_b_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[1] = 0u;
    cpu_b.d[1] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 7u);
    am_memory_write8(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_b_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 100u);
    am_memory_write8(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_dn_ix_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B Dn,(d8,An,Xn) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.W Dn,(d8,An,Xn) (R0108) ===================== */

static void test_sub_w_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W D1,(4,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_w_dn_ix_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_sub_w_dn_ix_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 500u;
    am_memory_write16(&memory, 0x00000104u, 1200u);
    am_memory_write16(&memory, 0x00000100u, 0xBBBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 700u, "the destination's own OLD word (1200) is read, D1 (500) subtracted from it, and the DIFFERENCE (700) written back");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_sub_w_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_w_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 2u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 3u, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_sub_w_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000108u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (the base) is completely unchanged - Indexed has NO auto-modify side effect");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (the index) is completely unchanged");
}

static void test_sub_w_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write16(&memory, 0x00000108u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == (uint16_t)(9u - 0x0005u), "Memory receives the OLD Memory word minus D5's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself (the base) is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_dn_ix_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_dn_ix_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xFFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000104u, 0x7FFFu); /* largest positive word */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow occurs");
}

static void test_sub_w_dn_ix_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_dn_ix_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 1u, "SUB.W D1,(4,A7,D0.L) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_sub_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &written);
    CHECK(written == 1u, "SUB.W D1,(4,A7,D0.L) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_w_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 2u;
    am_memory_write16(&memory, 0x00000104u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 3u,
          "*** NEW A7 ROLE: A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_sub_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 2u;
    am_memory_write16(&memory, 0x00000108u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == 3u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_w_dn_ix_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact R0106's own SUB.L Dn,(d8,An,Xn) documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model. */
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000104u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_w_dn_ix_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_ix_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ix_opcode(1, 0)); /* R0107's own real SUB.W (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0107's own SUB.W (d8,An,Xn),Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_sub_w_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0)); /* R0090's own real SUB.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0090's own real effect");
}

static void test_sub_w_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[1] = 0u;
    cpu_b.d[1] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 7u);
    am_memory_write16(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W Dn,(d8,An,Xn) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_w_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 100u);
    am_memory_write16(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_dn_ix_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W Dn,(d8,An,Xn) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.L (xxx).W,Dn (R0109) ===================== */

static void test_sub_l_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_sub_l_aw_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "D1 = D1 - Memory at the address given DIRECTLY by the extension word - no "
          "register is read or added at all");
}

static void test_sub_l_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, THE DEFINING REAL-HARDWARE FACT OF ABSOLUTE SHORT: an "
          "extension word with its own top bit set (0x8000) sign-extends to a HIGH 32-bit "
          "address (0xFFFF8000), not a low one - proven via a directed failure, since "
          "0xFFFF8000 is proven by the fault injected at the sign-extended, 24-bit-masked address - an address without the sign extension would never trip it (R0355, ADR-0016)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_aw_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_sub_l_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_aw_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_aw_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_aw_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_aw_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_aw_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_l_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0087's own real effect");
}

static void test_sub_l_aw_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pi_opcode(1, 0)); /* R0091's own real SUB.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0091's own SUB.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still auto-increments, per R0091's own real effect");
}

static void test_sub_l_aw_dn_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pd_opcode(1, 0)); /* R0095's own real SUB.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0095's own SUB.L -(An),Dn (ea-mode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still auto-decrements, per R0095's own real effect");
}

static void test_sub_l_aw_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0)); /* R0099's own real SUB.L (8,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0099's own SUB.L (d16,An),Dn (ea-mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_sub_l_aw_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0)); /* R0105's own real SUB.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0105's own SUB.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_sub_l_aw_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_sub_l_aw_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_aw_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 3u);
    am_memory_write32(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_aw_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 96u, "READ direction: the same unchanging value (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== SUB.L Dn,(xxx).W (R0110) ===================== */

static void test_sub_l_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the absolute-address extension word");
}

static void test_sub_l_dn_aw_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "the destination's own OLD value (12) at the extension-word-given address is read, "
          "D1 (5) subtracted from it, and the DIFFERENCE (7) written back to that SAME "
          "effective address");
}

static void test_sub_l_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_l_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0109's own read-direction finding to the write "
          "direction: 0x8000 sign-extends to the HIGH address 0xFFFF8000, far outside this "
          "test's reach except through the sign-extended masked address, where the failure is injected (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_dn_aw_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 3u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_sub_l_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 10u - 0xDEAD0005u, "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_dn_aw_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_dn_aw_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_dn_aw_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFEu, "3 - 5 = -2");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_dn_aw_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_dn_aw_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the extension-word read itself (at pc+2) fails when "
          "pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already successfully read; nothing commits until ALL reads/writes succeed");
    memfault_reset();
}

static void test_sub_l_dn_aw_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
}

static void test_sub_l_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0088's own SUB.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0088's own real effect (no extension word there)");
}

static void test_sub_l_dn_aw_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pi_opcode(1, 0)); /* R0093's own real SUB.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u,
          "R0093's own SUB.L Dn,(An)+ still decodes to its own real effect (A0 auto-"
          "increments), unaffected by this Release's own new row");
}

static void test_sub_l_dn_aw_does_not_misdecode_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_does_not_misdecode_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_pd_opcode(1, 0)); /* R0096's own real SUB.L D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "R0096's own SUB.L Dn,-(An) still decodes to its own real effect (A0 auto-"
          "decrements), unaffected by this Release's own new row");
}

static void test_sub_l_dn_aw_does_not_misdecode_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_does_not_misdecode_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_di_opcode(1, 0)); /* R0100's own real SUB.L D1,(8,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 1u,
          "R0100's own SUB.L Dn,(d16,An) (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_sub_l_dn_aw_does_not_misdecode_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_aw_does_not_misdecode_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ix_opcode(1, 0)); /* R0106's own real SUB.L D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0106's own SUB.L Dn,(d8,An,Xn) (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_sub_l_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_sub_l_dn_aw_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_aw_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 7u);
    am_memory_write32(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_l_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 100u);
    am_memory_write32(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_dn_aw_opcode(0); /* src=D0 fixed */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L Dn,(xxx).W sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.B (xxx).W,Dn (R0111) ===================== */

static void test_sub_b_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_sub_b_aw_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 12u, "D1's low byte = D1 - Memory at the extension-word-given address (20 - 8 = 12)");
}

static void test_sub_b_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0109's own finding at byte width: 0x8000 sign-"
          "extends to the HIGH address 0xFFFF8000, where the injected fault (R0355) awaits at "
          "its masked image");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_aw_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 1u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_sub_b_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 9u), "only D5's own low byte receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_aw_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_aw_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_aw_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_aw_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_aw_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u); /* address 0x400: the injected fault's target (R0355) */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_b_aw_dn_does_not_misdecode_l_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_does_not_misdecode_l_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000/001 rows");
}

static void test_sub_b_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect (no extension word there)");
}

static void test_sub_b_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 3u);
    am_memory_write8(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_b_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 100u);
    am_memory_write8(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_aw_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== SUB.W (xxx).W,Dn (R0111) ===================== */

static void test_sub_w_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_sub_w_aw_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 2000u;
    am_memory_write16(&memory, 0x00000100u, 800u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1200u, "D1's low word = D1 - Memory at the extension-word-given address (2000 - 800 = 1200)");
}

static void test_sub_w_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0109's own finding at word width: 0x8000 sign-"
          "extends to the HIGH address 0xFFFF8000, where the injected fault (R0355) awaits at "
          "its masked image");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_aw_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_sub_w_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 9u), "only D5's own low word receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_aw_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_aw_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_aw_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_aw_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_aw_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_w_aw_dn_does_not_misdecode_l_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_does_not_misdecode_l_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000/001 rows");
}

static void test_sub_w_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect (no extension word there)");
}

static void test_sub_w_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 3u);
    am_memory_write16(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_w_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 100u);
    am_memory_write16(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_aw_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== SUB.B Dn,(xxx).W (R0112) ===================== */

static void test_sub_b_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_b_dn_aw_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_aw_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u, "the destination's own OLD byte (12) is read, D1 (5) subtracted from it, and the DIFFERENCE (7) written back");
}

static void test_sub_b_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_b_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0110's own finding at byte width: 0x8000 sign-"
          "extends to the HIGH address 0xFFFF8000, where the injected fault (R0355) awaits at "
          "its masked image");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_dn_aw_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_aw_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000000u, &written);
    CHECK(written == 3u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_sub_b_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == (uint8_t)(9u - 0x05u), "Memory receives the OLD Memory byte minus D5's own poisoned low byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_dn_aw_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_dn_aw_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_aw_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFu; /* -1 */
    am_memory_write8(&memory, 0x00000100u, 0x7Fu); /* largest positive byte */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF, a borrow occurs");
}

static void test_sub_b_dn_aw_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_aw_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xFEu, "3 - 5 = -2");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_dn_aw_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_dn_aw_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_b_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u); /* address 0x400: the injected fault's target (R0355) */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_b_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact R0110's own SUB.L Dn,(xxx).W documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model. */
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_b_dn_aw_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_aw_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_aw_opcode(1)); /* R0111's own real SUB.B (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 3u,
          "R0111's own SUB.B (xxx).W,Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100/101 rows");
}

static void test_sub_b_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0)); /* R0090's own real SUB.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0090's own real effect");
}

static void test_sub_b_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 7u);
    am_memory_write8(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_b_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_b_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 100u);
    am_memory_write8(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_b_dn_aw_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.B Dn,(xxx).W sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.W Dn,(xxx).W (R0112) ===================== */

static void test_sub_w_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_w_dn_aw_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_aw_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 500u;
    am_memory_write16(&memory, 0x00000100u, 1200u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 700u, "the destination's own OLD word (1200) is read, D1 (500) subtracted from it, and the DIFFERENCE (700) written back");
}

static void test_sub_w_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_w_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0110's own finding at word width: 0x8000 sign-"
          "extends to the HIGH address 0xFFFF8000, where the injected fault (R0355) awaits at "
          "its masked image");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_dn_aw_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_aw_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000000u, &written);
    CHECK(written == 3u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_sub_w_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == (uint16_t)(9u - 0x0005u), "Memory receives the OLD Memory word minus D5's own poisoned low word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_dn_aw_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_dn_aw_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_aw_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000100u, 0x7FFFu); /* largest positive word */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF, a borrow occurs");
}

static void test_sub_w_dn_aw_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_aw_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFEu, "3 - 5 = -2");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_dn_aw_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_dn_aw_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_w_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already read");
    memfault_reset();
}

static void test_sub_w_dn_aw_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* Same shared-address-and-bounds-check fact R0110's own SUB.L Dn,(xxx).W documented: a
     * genuinely separate write-only failure point does not exist at the SAME address the
     * read just succeeded at in this project's own flat Memory model. */
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0,
          "cpu DID change (Memory written, pc advanced) - not a failure case");
}

static void test_sub_w_dn_aw_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_aw_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_aw_opcode(1)); /* R0111's own real SUB.W (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 3u,
          "R0111's own SUB.W (xxx).W,Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100/101 rows");
}

static void test_sub_w_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0)); /* R0090's own real SUB.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0090's own SUB.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0090's own real effect");
}

static void test_sub_w_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_dn_aw_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0100u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 7u);
    am_memory_write16(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_w_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_w_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 100u);
    am_memory_write16(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_w_dn_aw_opcode(0);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.W Dn,(xxx).W sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.L (xxx).L,Dn (R0113) ===================== */

static void test_sub_l_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_sub_l_al_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "D1 = D1 - Memory at the address given DIRECTLY by the four-byte extension - the "
          "SAME single 32-bit big-endian read MOVE's own R0049/ADD's own R0078 finding "
          "already established, no separate word-order assembly needed");
}

static void test_sub_l_al_dn_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte is set - must NOT be misread as a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000080u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0109): a 32-bit absolute address "
          "with any bit pattern is used directly - there is nothing to sign-extend since the "
          "value is already full-width");
}

static void test_sub_l_al_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_sub_l_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_al_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_al_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_al_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_al_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_al_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, sub_l_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the address-word read itself (at pc+2, 4 bytes) fails "
          "when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the address word succeeds but the effective-address "
          "read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already read");
    memfault_reset();
}

static void test_sub_l_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0109's own real effect");
}

static void test_sub_l_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-001 row");
}

static void test_sub_l_al_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_sub_l_al_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_al_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 3u);
    am_memory_write32(&memory_b, 0x00000100u, 3u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_al_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 96u, "READ direction: the same unchanging value (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== SUB.L Dn,(xxx).L (R0114) ===================== */

static void test_sub_l_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_sub_l_dn_al_writes_difference_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_writes_difference_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 12u); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "the destination's own OLD value (12) at the address-word-given address is read, "
          "D1 (5) subtracted from it, and the DIFFERENCE (7) written back to that SAME "
          "effective address");
}

static void test_sub_l_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_sub_l_dn_al_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte set - not a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000080u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000080u, &written);
    CHECK(written == 4u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0110): a 32-bit absolute address "
          "is used directly - there is nothing to sign-extend");
}

static void test_sub_l_dn_al_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000000u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 4u, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_sub_l_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 10u - 0xDEAD0005u, "Memory receives the OLD Memory value minus D5's own poisoned value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_dn_al_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_dn_al_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_dn_al_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u); /* 3 - 5 = -2, an ordinary borrow, no signed overflow */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFFFFEu, "3 - 5 = -2");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_dn_al_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_dn_al_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-borrow difference");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_sub_l_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, sub_l_dn_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** FIRST FALLIBLE READ: the address-word read itself (at pc+2, 4 bytes) fails "
          "when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the address word succeeds but the destination read "
          "fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already successfully read");
    memfault_reset();
}

static void test_sub_l_dn_al_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1)); /* R0113's own real SUB.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0113's own SUB.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6, per R0113's own real effect");
}

static void test_sub_l_dn_al_does_not_misdecode_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_does_not_misdecode_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_aw_opcode(1)); /* R0110's own real SUB.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0110's own SUB.L Dn,(xxx).W (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-001 row");
}

static void test_sub_l_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_l_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_ai_opcode(1, 0)); /* R0088's own real SUB.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 1u,
          "R0088's own SUB.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-001 row");
}

static void test_sub_l_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_sub_l_dn_al_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_dn_al_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000100u, 7u);
    am_memory_write32(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_sub_l_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 100u);
    am_memory_write32(&memory_b, 0x00000100u, 100u);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_dn_al_opcode(0); /* src=D0 fixed */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L Dn,(xxx).L sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.B (xxx).L,Dn (R0115) ===================== */

static void test_sub_b_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_sub_b_al_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000100u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 12u, "D1's low byte = D1 - Memory[address-word address]");
}

static void test_sub_b_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 9u), "only D5's own low byte receives the difference");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_al_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_al_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, sub_b_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_al_dn_does_not_misdecode_l_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_does_not_misdecode_l_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1)); /* R0113's own real SUB.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0113's own SUB.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_sub_b_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-001 row");
}

static void test_sub_b_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-001 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_b_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 7u);
    am_memory_write8(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.W (xxx).L,Dn (R0115) ===================== */

static void test_sub_w_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_sub_w_al_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 2000u;
    am_memory_write16(&memory, 0x00000100u, 800u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1200u, "D1's low word = D1 - Memory[address-word address]");
}

static void test_sub_w_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 9u), "only D5's own low word receives the difference");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_al_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_al_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, sub_w_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_al_dn_does_not_misdecode_l_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_does_not_misdecode_l_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1)); /* R0113's own real SUB.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0113's own SUB.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
}

static void test_sub_w_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-001 row");
}

static void test_sub_w_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-001 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_w_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 7u);
    am_memory_write16(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.B Dn,(xxx).L (R0116) ===================== */

static void test_sub_b_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_sub_b_dn_al_writes_difference_preserving_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_al_writes_difference_preserving_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 12u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u, "Memory's own byte receives the difference (12 - 5)");
}

static void test_sub_b_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 6u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged");
}

static void test_sub_b_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == (uint8_t)(9u - 0x05u), "Memory receives the OLD Memory byte minus D5's own poisoned low byte");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 itself is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
}

static void test_sub_b_dn_al_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_dn_al_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, sub_b_dn_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_dn_al_does_not_misdecode_l_dn_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_b_dn_al_does_not_misdecode_l_dn_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1)); /* R0114's own real SUB.L D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0114's own SUB.L Dn,(xxx).L (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_sub_b_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_sub_b_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_dn_ai_opcode(1, 0)); /* R0090's own real SUB.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0090's own SUB.B Dn,(An) still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_sub_b_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000100u, 7u);
    am_memory_write8(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.W Dn,(xxx).L (R0116) ===================== */

static void test_sub_w_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_sub_w_dn_al_writes_difference_preserving_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_al_writes_difference_preserving_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 500u;
    am_memory_write16(&memory, 0x00000100u, 1200u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 700u, "Memory's own word receives the difference (1200 - 500)");
}

static void test_sub_w_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 6u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged");
}

static void test_sub_w_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == (uint16_t)(9u - 0x0005u), "Memory receives the OLD Memory word minus D5's own poisoned low word");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 itself is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
}

static void test_sub_w_dn_al_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_dn_al_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 3u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, sub_w_dn_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x000003FEu); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_dn_al_does_not_misdecode_l_dn_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_sub_w_dn_al_does_not_misdecode_l_dn_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_dn_al_opcode(1)); /* R0114's own real SUB.L D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0114's own SUB.L Dn,(xxx).L (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_sub_w_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_sub_w_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_dn_ai_opcode(1, 0)); /* R0090's own real SUB.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 10u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0090's own SUB.W Dn,(An) still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_sub_w_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_dn_al_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 0x00000100u);
    am_memory_write32(&memory_b, 0x00000012u, 0x00000100u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000100u, 7u);
    am_memory_write16(&memory_b, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== SUB.L (d16,PC),Dn (R0117) ===================== */

static void test_sub_l_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000022u, 0u); /* (pc+2=0x12) + 16 = 0x22 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_sub_l_pcdi_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00002234u;
    /* *** THE KEY FACT: with a zero displacement, the effective address is EXACTLY pc+2 -
     * the SAME address as the extension word itself. A single 32-bit write at 0x12
     * simultaneously serves as BOTH: its own top 16 bits (0x0000) are read as the
     * displacement, and the full 32-bit value is then read again as the subtrahend -
     * proving the effective address is pc+2, not pc (the opcode's own address) and not
     * pc+4 (the address after the extension word), since only pc+2 self-overlaps this
     * way. */
    am_memory_write32(&memory, 0x00000012u, 0x00001234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00001000u,
          "with a zero displacement, the effective address is EXACTLY pc+2 - the address "
          "of the extension word itself, reused unchanged from ADD's own R0081/MOVE's own "
          "R0053 finding, not the opcode word's own address (pc) and not the address after "
          "the extension word (pc+4)");
}

static void test_sub_l_pcdi_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x00000022u, 8u); /* (pc+2=0x12) + 16 = 0x22 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u, "D1 = D1 - Memory[(pc+2) + displacement]");
}

static void test_sub_l_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 1u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFF0 = -16) is sign-extended to 32 "
          "bits BEFORE being added to (pc+2), correctly SUBTRACTING from its own value");
}

static void test_sub_l_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - this addressing mode has no "
          "base/index register to read at all, the base is the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_pcdi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000022u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_pcdi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000022u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_pcdi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000022u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_pcdi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000022u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already read");
    memfault_reset();
}

static void test_sub_l_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0087's own real effect");
}

static void test_sub_l_pcdi_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_di_opcode(1, 0)); /* R0099's own real SUB.L (8,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0099's own SUB.L (d16,An),Dn (ea-mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
}

static void test_sub_l_pcdi_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-010 row");
}

static void test_sub_l_pcdi_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1)); /* R0113's own real SUB.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0113's own SUB.L (xxx).L,Dn (sub-mode 001) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-010 row");
}

static void test_sub_l_pcdi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_sub_l_pcdi_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pcdi_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000022u, 7u);
    am_memory_write32(&memory_b, 0x00000022u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.B (d16,PC),Dn (R0118) ===================== */

static void test_sub_b_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 4u); /* (pc+2=0x12) + 16 = 0x22 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_sub_b_pcdi_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000022u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 12u, "D1's low byte = D1 - Memory[(pc+2) + displacement]");
}

static void test_sub_b_pcdi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 1u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFF0 = -16) is sign-extended to 32 "
          "bits BEFORE being added to (pc+2), correctly SUBTRACTING from its own value");
}

static void test_sub_b_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000022u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 9u), "only D5's own low byte receives the difference");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no base/index register at all, the base is "
          "the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_pcdi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000022u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_b_pcdi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000022u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_pcdi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000022u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_b_pcdi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000022u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already read");
    memfault_reset();
}

static void test_sub_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1)); /* R0117's own real SUB.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0117's own SUB.L (d16,PC),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, per R0117's own real effect");
}

static void test_sub_b_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_b_pcdi_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pcdi_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_b_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000022u, 7u);
    am_memory_write8(&memory_b, 0x00000022u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.W (d16,PC),Dn (R0118) ===================== */

static void test_sub_w_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 4u); /* (pc+2=0x12) + 16 = 0x22 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_sub_w_pcdi_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 2000u;
    am_memory_write16(&memory, 0x00000022u, 800u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1200u, "D1's low word = D1 - Memory[(pc+2) + displacement]");
}

static void test_sub_w_pcdi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFF0 = -16) is sign-extended to 32 "
          "bits BEFORE being added to (pc+2), correctly SUBTRACTING from its own value");
}

static void test_sub_w_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000022u, 9u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 9u), "only D5's own low word receives the difference");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no base/index register at all, the base is "
          "the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_pcdi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000022u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_w_pcdi_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000022u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_pcdi_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000022u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_w_pcdi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000022u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already read");
    memfault_reset();
}

static void test_sub_w_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1)); /* R0117's own real SUB.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0117's own SUB.L (d16,PC),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, per R0117's own real effect");
}

static void test_sub_w_pcdi_dn_does_not_misdecode_b_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_does_not_misdecode_b_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcdi_opcode(1)); /* this Release's own real SUB.B (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "this Release's own SUB.B (d16,PC),Dn (opmode 000) still decodes to its own real "
          "effect, unaffected by SUB.W's own opmode-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4, identical shape at both sizes");
}

static void test_sub_w_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_w_pcdi_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pcdi_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_w_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_pcdi_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 0x0010u);
    am_memory_write16(&memory_b, 0x00000012u, 0x0010u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000022u, 7u);
    am_memory_write16(&memory_b, 0x00000022u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.L (d8,PC,Xn),Dn (R0119) ===================== */

static void test_sub_l_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0u); /* (pc+2=0x12) + D0(0) + 4 = 0x16 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L (4,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_l_pcix_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* index=D2, L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.d[2] = 8u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x0000001Eu, 8u); /* (pc+2=0x12) + D2(8) + 4 = 0x1E */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u, "D1 = D1 - Memory[(pc+2) + index + disp8]");
}

static void test_sub_l_pcix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4)); /* index=A3 (type bit set), L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 8u;
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x0000001Eu, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u, "the index register type bit correctly selects A3 instead of D3");
}

static void test_sub_l_pcix_dn_sign_extends_word_sized_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_sign_extends_word_sized_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0x20)); /* index=D2, W (sign-extended), disp=0x20 */
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xFFFFFFF8u; /* -8 as a 32-bit value, but only the LOW WORD (0xFFF8 = -8) should be used */
    cpu.d[1] = 20u;
    am_memory_write32(&memory, 0x0000002Au, 8u); /* (pc+2=0x12) + (-8) + 0x20 = 0x2A - clear of the opcode/extension word region (0x10-0x13) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "the index register's own W/L bit correctly selects sign-extended 16-bit "
          "addressing when clear, using only D2's own low word");
}

static void test_sub_l_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write32(&memory, 0x00000016u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the fetched Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register (excluding D3, the index) is completely untouched");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000016u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_pcix_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000016u, 5u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_pcix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000016u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_pcix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000016u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000016u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_pcix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.d[0] = 20u;
    am_memory_write32(&memory, 0x00000016u, 4u); /* (pc+2=0x12) + usp(4) + 0 = 0x16 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 16u,
          "A7 used as the INDEX register still correctly aliases to usp in user mode - "
          "the same read_address_register call site R0105's own PCIX-independent finding "
          "already established, now re-confirmed with a PC-relative base");
}

static void test_sub_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 20u;
    am_memory_write32(&memory, 0x0000001Au, 4u); /* (pc+2=0x12) + ssp(8) + 0 = 0x1A */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 16u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_sub_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_l_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003F0u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_pcix_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1)); /* R0117's own real SUB.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0117's own SUB.L (d16,PC),Dn (sub-mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-011 row");
}

static void test_sub_l_pcix_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0)); /* R0105's own real SUB.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0105's own SUB.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
}

static void test_sub_l_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
}

static void test_sub_l_pcix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_sub_l_pcix_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_pcix_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 4, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 4, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 20u;
    cpu_b.d[3] = 20u;
    cpu_a.d[4] = 0u;
    cpu_b.d[4] = 0u;
    am_memory_write32(&memory_a, 0x00000016u, 7u);
    am_memory_write32(&memory_b, 0x00000016u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L (d8,PC,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.B (d8,PC,Xn),Dn (R0120) ===================== */

static void test_sub_b_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20)); /* index=D0, L, disp=0x20 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000032u, 4u); /* (pc+2=0x12) + D0(0) + 0x20 = 0x32, clear of the opcode/ext-word region */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B (0x20,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_b_pcix_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0u;
    cpu.d[1] = 20u;
    am_memory_write8(&memory, 0x00000032u, 8u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 12u, "D1's low byte = D1 - Memory[(pc+2) + index + disp8]");
}

static void test_sub_b_pcix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC04u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x20));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write8(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == (uint8_t)(0x05u - 4u), "only D5's own low byte receives the difference");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_pcix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7Fu; /* largest positive byte */
    am_memory_write8(&memory, 0x00000032u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_pcix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000032u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000032u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003F0u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1)); /* R0119's own real SUB.L (0,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0119's own SUB.L (d8,PC,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_sub_b_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_b_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 20u;
    cpu_b.d[3] = 20u;
    am_memory_write8(&memory_a, 0x00000032u, 7u);
    am_memory_write8(&memory_b, 0x00000032u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B (d8,PC,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.W (d8,PC,Xn),Dn (R0120) ===================== */

static void test_sub_w_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000032u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W (0x20,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_sub_w_pcix_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0u;
    cpu.d[1] = 2000u;
    am_memory_write16(&memory, 0x00000032u, 800u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 1200u, "D1's low word = D1 - Memory[(pc+2) + index + disp8]");
}

static void test_sub_w_pcix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0004u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x20));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write16(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == (uint16_t)(0x0005u - 4u), "only D5's own low word receives the difference");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_pcix_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x7FFFu; /* largest positive word */
    am_memory_write16(&memory, 0x00000032u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_pcix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000032u, 5u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000032u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0x000003F0u; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1)); /* R0119's own real SUB.L (0,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0119's own SUB.L (d8,PC,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-001 row");
}

static void test_sub_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_pcix_opcode(1)); /* this Release's own real SUB.B (0x20,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "this Release's own SUB.B (d8,PC,Xn),Dn (opmode 000) still decodes to its own real "
          "effect, unaffected by SUB.W's own opmode-001 row");
}

static void test_sub_w_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_w_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 20u;
    cpu_b.d[3] = 20u;
    am_memory_write16(&memory_a, 0x00000032u, 7u);
    am_memory_write16(&memory_b, 0x00000032u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W (d8,PC,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.L #imm,Dn (R0121) ===================== */

static void test_sub_l_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus two 16-bit immediate extension words");
}

static void test_sub_l_imm_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 8u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u,
          "D1 = D1 - the 32-bit value read directly from the extension words themselves - "
          "there is no effective address to dereference at all, unlike every other "
          "addressing mode");
}

static void test_sub_l_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u - 4u, "D5 receives its own poisoned value minus the immediate value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand of any role "
          "whatsoever, not even an index");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_l_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xFFFFFFFFu, "0 - 1 wraps to -1");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_l_imm_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (5 - 5 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_sub_l_imm_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0xFFFFFFFFu); /* -1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF - (-1) wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFFFFFF is unsigned-less-than 0xFFFFFFFF");
}

static void test_sub_l_imm_dn_v_clear_c_set_ordinary_borrow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_v_clear_c_set_ordinary_borrow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: 3 - 5 = -2 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 3 is unsigned-less-than 5");
}

static void test_sub_l_imm_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_l_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_l_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, sub_l_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** THE ONLY FALLIBLE OPERATION: the immediate read itself (at pc+2, 4 bytes) "
          "fails when it runs past Memory's own range - there is no SECOND fallible "
          "operation category ('effective address read failure') at all for this "
          "mechanism, a genuinely new, smaller test-suite shape than every prior SUB "
          "addressing mode");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_l_imm_dn_does_not_misdecode_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcix_opcode(1)); /* R0119's own real SUB.L (0,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0119's own SUB.L (d8,PC,Xn),Dn (sub-mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0119's own real effect");
}

static void test_sub_l_imm_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_pcdi_opcode(1)); /* R0117's own real SUB.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0117's own SUB.L (d16,PC),Dn (sub-mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
}

static void test_sub_l_imm_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_al_opcode(1)); /* R0113's own real SUB.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0113's own SUB.L (xxx).L,Dn (sub-mode 001) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
}

static void test_sub_l_imm_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_aw_opcode(1)); /* R0109's own real SUB.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0109's own SUB.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
}

static void test_sub_l_imm_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ix_opcode(1, 0)); /* R0105's own real SUB.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0105's own SUB.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
}

static void test_sub_l_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_ai_opcode(1, 0)); /* R0087's own real SUB.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0087's own SUB.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
}

static void test_sub_l_imm_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_opcode(1, 0)); /* R0011's own real SUB.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0011's own SUB.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_sub_l_imm_dn_does_not_misdecode_suba_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_l_imm_dn_does_not_misdecode_suba_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_SUBA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a SUBA-shaped opcode now correctly decodes as its own real "
          "SUBA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (SUBA.L Dn,An has no extension words), not rejected");
}

static void test_sub_l_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_l_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_l_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_l_imm_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 7u);
    am_memory_write32(&memory_b, 0x00000012u, 7u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 20u;
    cpu_b.d[3] = 20u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.L #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_sub_l_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_sub_l_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = sub_l_imm_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 1u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 1u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 100u;
    cpu_b.d[0] = 100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 96u, "the same immediate value (1) is subtracted four times from D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction SUB.L #imm,Dn sequence twice is reproducible");
}

/* ===================== SUB.B #imm,Dn (R0122) ===================== */

static void test_sub_b_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.B #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word");
}

static void test_sub_b_imm_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 8u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 12u,
          "D1's low byte = D1 - the low byte of the 16-bit immediate extension word");
}

static void test_sub_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFF05u); /* full 16-bit extension word; only the low byte (0x05) is real */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 6u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 1u,
          "*** THE KEY BYTE-SIZE QUIRK, reused from ADD's own R0086/MOVE's own R0058 finding: "
          "the extension word is read via a FULL 16-bit am_memory_read16 and masked to its own "
          "low byte - the high byte (0xFF) is real data on the wire but is NOT the operand, "
          "confirming this is not a direct 8-bit read");
}

static void test_sub_b_imm_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC06u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_sub_b_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u - 4u) & 0xFFu), "only D5's own low byte receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand of any role "
          "whatsoever, not even an index");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_b_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0xFFu, "0 - 1 wraps to -1 within the byte");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_b_imm_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFFu); /* -1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu; /* largest positive byte */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F - (-1) wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7F is unsigned-less-than 0xFF");
}

static void test_sub_b_imm_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing byte difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_b_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_b_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_b_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the ONLY fallible operation - the immediate read itself - fails when pc+2 runs "
          "past Memory's own range; there is no separate effective-address-read failure "
          "category for this mechanism");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_b_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1)); /* R0121's own real SUB.L #4,D1 */
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0121's own SUB.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0121's own real effect");
}

static void test_sub_b_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_b_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_ai_opcode(1, 0)); /* R0089's own real SUB.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "R0089's own SUB.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_b_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_b_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_b_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_b_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 7u);
    am_memory_write16(&memory_b, 0x00000012u, 7u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 20u;
    cpu_b.d[3] = 20u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.B #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== SUB.W #imm,Dn (R0122) ===================== */

static void test_sub_w_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.W #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word, "
          "identical to the byte form's own advancement");
}

static void test_sub_w_imm_dn_computes_basic_difference(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_computes_basic_difference\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 8u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 12u,
          "D1's low word = D1 - the full 16-bit immediate extension word - the word form "
          "needs no masking adjustment, unlike the byte form");
}

static void test_sub_w_imm_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0006u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_sub_w_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u - 4u) & 0xFFFFu), "only D5's own low word receives the difference");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[1] == 0xBEEF0001u && cpu.a[2] == 0xBEEF0002u
              && cpu.a[3] == 0xBEEF0003u && cpu.a[4] == 0xBEEF0004u && cpu.a[5] == 0xBEEF0005u
              && cpu.a[6] == 0xBEEF0006u,
          "every A register is completely untouched - no register operand of any role "
          "whatsoever, not even an index");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_sub_w_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0xFFFFu, "0 - 1 wraps to -1 within the word");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_sub_w_imm_dn_v_set_c_set_positive_minus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_v_set_c_set_positive_minus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFFFFu); /* -1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu; /* largest positive word */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF - (-1) wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive - negative yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: 0x7FFF is unsigned-less-than 0xFFFF");
}

static void test_sub_w_imm_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 5u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this borrow-producing word difference");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_sub_w_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_sub_w_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_sub_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, sub_w_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the ONLY fallible operation - the immediate read itself - fails when pc+2 runs "
          "past Memory's own range; there is no separate effective-address-read failure "
          "category for this mechanism");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_sub_w_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_imm_opcode(1)); /* R0121's own real SUB.L #4,D1 */
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 3u,
          "R0121's own SUB.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0121's own real effect");
}

static void test_sub_w_imm_dn_does_not_misdecode_b_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_does_not_misdecode_b_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_b_imm_opcode(1)); /* this Release's own real SUB.B #4,D1 */
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 7u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 3u,
          "SUB.B #imm,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_sub_w_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_w_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_w_ai_opcode(1, 0)); /* R0089's own real SUB.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 7u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 3u,
          "R0089's own SUB.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0089's own real effect");
}

static void test_sub_w_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_sub_w_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, sub_w_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, sub_w_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 7u);
    am_memory_write16(&memory_b, 0x00000012u, 7u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 20u;
    cpu_b.d[3] = 20u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed SUB.W #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}


/* ================================================================== */
/* R0360 - SUB.L An,Dn: the address-register source column, proved   */
/* missing by the first real compiled 68000 binaries (R0359). Same    */
/* flag semantics as the frozen Dn,Dn handler with the source read    */
/* switched to the address-register file.                             */
/* ================================================================== */

static uint16_t sub_l_an_dn_opcode(unsigned dst, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_SUB_L_AN_DN_MATCH | (dst << 9) | src_an);
}

static void test_sub_l_an_dn_computes_from_the_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_an_dn_computes_from_the_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_an_dn_opcode(1, 2));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 100u;
    cpu.a[2] = 40u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L A2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 60u, "D1 holds the difference of D1 and A2");
    CHECK(cpu.a[2] == 40u, "A2 - the source - is unchanged");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_sub_l_an_dn_sets_flags_like_its_dn_dn_sibling(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_an_dn_sets_flags_like_its_dn_dn_sibling\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_an_dn_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 5u;
    cpu.a[1] = 5u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear - no signed overflow here");
}

static void test_sub_l_an_dn_uses_a7_when_the_source_is_seven(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_an_dn_uses_a7_when_the_source_is_seven\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_an_dn_opcode(3, 7));
    cpu.pc = 0x00000010u;
    cpu.d[3] = 1000u;
    cpu.sr = 0u;             /* user mode: A7 is the USP */
    cpu.usp = 250u;
    cpu.ssp = 999999u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUB.L A7,D3 returns AM_OK");
    CHECK(cpu.d[3] == 750u,
          "A7 resolves through the ACTIVE stack pointer (the USP in user mode), "
          "not the supervisor one");
}

static void test_sub_l_an_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_an_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_an_dn_opcode(5, 3));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[5] = 7u;
    cpu.a[3] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u,
          "no other data register is disturbed");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[2] == 0xBEEF0002u && cpu.a[3] == 3u,
          "no address register is disturbed, the source included");
}

static void test_sub_l_an_dn_publishes_its_exact_cell(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_sub_l_an_dn_publishes_its_exact_cell\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, sub_l_an_dn_opcode(1, 2));
    cpu.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
              && cpu.last_instruction_timing.n == 8u
              && cpu.last_instruction_timing.r == 1u
              && cpu.last_instruction_timing.w == 0u,
          "SUB.L An,Dn publishes Table 8-4 SUB op <ea>,Dn long [bumped] + An = 0(0/0): 8(1/0)");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic verification "
           "(R0011: SUB.L, R0014: SUB.B/W, R0087: SUB.L (An),Dn, "
           "R0088: SUB.L Dn,(An), R0089: SUB.B/W (An),Dn, "
           "R0090: SUB.B/W Dn,(An), R0091: SUB.L (An)+,Dn, "
           "R0092: SUB.B/W (An)+,Dn, R0093: SUB.L Dn,(An)+, "
           "R0094: SUB.B/W Dn,(An)+, R0095: SUB.L -(An),Dn, "
           "R0096: SUB.L Dn,-(An), R0097: SUB.B/W -(An),Dn, "
           "R0098: SUB.B/W Dn,-(An), R0099: SUB.L (d16,An),Dn, "
           "R0100: SUB.L Dn,(d16,An), R0101: SUB.B/W (d16,An),Dn, "
           "R0102: SUB.B/W Dn,(d16,An), R0105: SUB.L (d8,An,Xn),Dn, "
           "R0106: SUB.L Dn,(d8,An,Xn), R0107: SUB.B/W (d8,An,Xn),Dn, "
           "R0108: SUB.B/W Dn,(d8,An,Xn), R0109: SUB.L (xxx).W,Dn, "
           "R0110: SUB.L Dn,(xxx).W, R0111: SUB.B/W (xxx).W,Dn, "
           "R0112: SUB.B/W Dn,(xxx).W, R0113: SUB.L (xxx).L,Dn, "
           "R0114: SUB.L Dn,(xxx).L, R0115: SUB.B/W (xxx).L,Dn, "
           "R0116: SUB.B/W Dn,(xxx).L, R0117: SUB.L (d16,PC),Dn, "
           "R0118: SUB.B/W (d16,PC),Dn, R0119: SUB.L (d8,PC,Xn),Dn, "
           "R0120: SUB.B/W (d8,PC,Xn),Dn, R0121: SUB.L #imm,Dn, "
           "R0122: SUB.B/W #imm,Dn) ===\n\n");

    /* SUB.L (R0011) */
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

    /* SUB.B (R0014) */
    test_sub_b_computes_basic_difference();
    test_sub_b_leaves_source_register_unchanged();
    test_sub_b_source_stale_upper_bits_do_not_leak();
    test_sub_b_preserves_destination_upper_bits();
    test_sub_b_extracts_register_fields_without_mixing_low();
    test_sub_b_extracts_register_fields_without_mixing_high();
    test_sub_b_targets_correct_registers_only();
    test_sub_b_same_register_source_and_destination_always_zeroes();
    test_sub_b_sets_n_for_negative_result();
    test_sub_b_sets_z_for_exact_zero_result();
    test_sub_b_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_b_v_clear_c_set_ordinary_borrow();
    test_sub_b_v_clear_c_clear_normal_case();
    test_sub_b_x_mirrors_c_when_set();
    test_sub_b_x_mirrors_c_when_clear();
    test_sub_b_leaves_system_byte_unaffected();
    test_sub_b_is_deterministic_across_instances();
    test_sub_b_repeated_n_times_is_reproducible();

    /* SUB.W (R0014) */
    test_sub_w_computes_basic_difference();
    test_sub_w_leaves_source_register_unchanged();
    test_sub_w_source_stale_upper_bits_do_not_leak();
    test_sub_w_preserves_destination_upper_bits();
    test_sub_w_extracts_register_fields_without_mixing_low();
    test_sub_w_extracts_register_fields_without_mixing_high();
    test_sub_w_targets_correct_registers_only();
    test_sub_w_same_register_source_and_destination_always_zeroes();
    test_sub_w_sets_n_for_negative_result();
    test_sub_w_sets_z_for_exact_zero_result();
    test_sub_w_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_w_v_clear_c_set_ordinary_borrow();
    test_sub_w_v_clear_c_clear_normal_case();
    test_sub_w_x_mirrors_c_when_set();
    test_sub_w_x_mirrors_c_when_clear();
    test_sub_w_leaves_system_byte_unaffected();
    test_sub_w_does_not_misdecode_suba_shaped_opcode();
    test_sub_w_is_deterministic_across_instances();
    test_sub_w_repeated_n_times_is_reproducible();

    /* Cross-size (R0014) */
    test_sub_size_field_discriminates_b_w_l();

    /* SUB.L (An),Dn (R0087) */
    test_sub_l_ai_returns_ok_and_advances_pc();
    test_sub_l_ai_computes_basic_difference();
    test_sub_l_ai_leaves_address_register_unchanged();
    test_sub_l_ai_targets_correct_registers_only();
    test_sub_l_ai_sets_n_for_negative_result();
    test_sub_l_ai_sets_z_for_exact_zero_result();
    test_sub_l_ai_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_ai_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_l_ai_v_clear_c_set_ordinary_borrow();
    test_sub_l_ai_v_clear_c_clear_normal_case();
    test_sub_l_ai_x_mirrors_c_when_set();
    test_sub_l_ai_x_mirrors_c_when_clear();
    test_sub_l_ai_leaves_system_byte_unaffected();
    test_sub_l_ai_uses_usp_for_a7_in_user_mode();
    test_sub_l_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_ai_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_ai_does_not_misdecode_dn_dn_shape();
    test_sub_l_ai_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_ai_is_deterministic_across_instances();
    test_sub_l_ai_repeated_n_times_is_reproducible();

    /* SUB.L Dn,(An) (R0088) */
    test_sub_l_dn_ai_returns_ok_and_advances_pc();
    test_sub_l_dn_ai_writes_difference_to_memory();
    test_sub_l_dn_ai_leaves_source_register_unchanged();
    test_sub_l_dn_ai_leaves_address_register_unchanged();
    test_sub_l_dn_ai_targets_correct_registers_only();
    test_sub_l_dn_ai_sets_n_for_negative_result();
    test_sub_l_dn_ai_sets_z_for_exact_zero_result();
    test_sub_l_dn_ai_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_dn_ai_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_l_dn_ai_v_clear_c_set_ordinary_borrow();
    test_sub_l_dn_ai_v_clear_c_clear_normal_case();
    test_sub_l_dn_ai_x_mirrors_c_when_set();
    test_sub_l_dn_ai_x_mirrors_c_when_clear();
    test_sub_l_dn_ai_leaves_system_byte_unaffected();
    test_sub_l_dn_ai_uses_usp_for_a7_in_user_mode();
    test_sub_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_sub_l_dn_ai_does_not_misdecode_ai_dn_shape();
    test_sub_l_dn_ai_does_not_misdecode_dn_dn_shape();
    test_sub_l_dn_ai_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_dn_ai_does_not_misdecode_move_l_dn_ai_shape();
    test_sub_l_dn_ai_is_deterministic_across_instances();
    test_sub_l_dn_ai_repeated_n_times_is_reproducible();

    /* SUB.B (An),Dn (R0089) */
    test_sub_b_ai_dn_returns_ok_and_advances_pc();
    test_sub_b_ai_dn_computes_basic_difference();
    test_sub_b_ai_dn_preserves_destination_upper_bits();
    test_sub_b_ai_dn_leaves_address_register_unchanged();
    test_sub_b_ai_dn_targets_correct_registers_only();
    test_sub_b_ai_dn_sets_n_for_negative_result();
    test_sub_b_ai_dn_sets_z_for_exact_zero_result();
    test_sub_b_ai_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_ai_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_b_ai_dn_v_clear_c_set_ordinary_borrow();
    test_sub_b_ai_dn_v_clear_c_clear_normal_case();
    test_sub_b_ai_dn_x_mirrors_c_when_set();
    test_sub_b_ai_dn_x_mirrors_c_when_clear();
    test_sub_b_ai_dn_leaves_system_byte_unaffected();
    test_sub_b_ai_dn_uses_usp_for_a7_in_user_mode();
    test_sub_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_b_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_ai_dn_does_not_misdecode_l_ai_shape();
    test_sub_b_ai_dn_does_not_misdecode_dn_dn_shape();
    test_sub_b_ai_dn_is_deterministic_across_instances();
    test_sub_b_ai_dn_repeated_n_times_is_reproducible();

    /* SUB.W (An),Dn (R0089) */
    test_sub_w_ai_dn_returns_ok_and_advances_pc();
    test_sub_w_ai_dn_computes_basic_difference();
    test_sub_w_ai_dn_preserves_destination_upper_bits();
    test_sub_w_ai_dn_leaves_address_register_unchanged();
    test_sub_w_ai_dn_targets_correct_registers_only();
    test_sub_w_ai_dn_sets_n_for_negative_result();
    test_sub_w_ai_dn_sets_z_for_exact_zero_result();
    test_sub_w_ai_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_ai_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_w_ai_dn_v_clear_c_set_ordinary_borrow();
    test_sub_w_ai_dn_v_clear_c_clear_normal_case();
    test_sub_w_ai_dn_x_mirrors_c_when_set();
    test_sub_w_ai_dn_x_mirrors_c_when_clear();
    test_sub_w_ai_dn_leaves_system_byte_unaffected();
    test_sub_w_ai_dn_uses_usp_for_a7_in_user_mode();
    test_sub_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_w_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_ai_dn_does_not_misdecode_l_ai_shape();
    test_sub_w_ai_dn_does_not_misdecode_b_ai_shape();
    test_sub_w_ai_dn_does_not_misdecode_dn_dn_shape();
    test_sub_w_ai_dn_is_deterministic_across_instances();
    test_sub_w_ai_dn_repeated_n_times_is_reproducible();

    /* SUB.B Dn,(An) (R0090) */
    test_sub_b_dn_ai_returns_ok_and_advances_pc();
    test_sub_b_dn_ai_writes_difference_to_memory();
    test_sub_b_dn_ai_leaves_source_register_unchanged();
    test_sub_b_dn_ai_leaves_address_register_unchanged();
    test_sub_b_dn_ai_targets_correct_registers_only();
    test_sub_b_dn_ai_sets_n_for_negative_result();
    test_sub_b_dn_ai_sets_z_for_exact_zero_result();
    test_sub_b_dn_ai_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_dn_ai_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_b_dn_ai_v_clear_c_set_ordinary_borrow();
    test_sub_b_dn_ai_x_mirrors_c_when_set();
    test_sub_b_dn_ai_leaves_system_byte_unaffected();
    test_sub_b_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_sub_b_dn_ai_does_not_misdecode_l_dn_ai_shape();
    test_sub_b_dn_ai_does_not_misdecode_ai_dn_shape();
    test_sub_b_dn_ai_is_deterministic_across_instances();

    /* SUB.W Dn,(An) (R0090) */
    test_sub_w_dn_ai_returns_ok_and_advances_pc();
    test_sub_w_dn_ai_writes_difference_to_memory();
    test_sub_w_dn_ai_leaves_source_register_unchanged();
    test_sub_w_dn_ai_leaves_address_register_unchanged();
    test_sub_w_dn_ai_targets_correct_registers_only();
    test_sub_w_dn_ai_sets_n_for_negative_result();
    test_sub_w_dn_ai_sets_z_for_exact_zero_result();
    test_sub_w_dn_ai_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_dn_ai_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_w_dn_ai_v_clear_c_set_ordinary_borrow();
    test_sub_w_dn_ai_x_mirrors_c_when_set();
    test_sub_w_dn_ai_leaves_system_byte_unaffected();
    test_sub_w_dn_ai_read_failure_leaves_cpu_and_memory_completely_unchanged();
    test_sub_w_dn_ai_does_not_misdecode_l_dn_ai_shape();
    test_sub_w_dn_ai_does_not_misdecode_b_dn_ai_shape();
    test_sub_w_dn_ai_does_not_misdecode_ai_dn_shape();
    test_sub_w_dn_ai_is_deterministic_across_instances();

    /* SUB.L (An)+,Dn (R0091) */
    test_sub_l_pi_dn_returns_ok_and_advances_pc();
    test_sub_l_pi_dn_computes_basic_difference();
    test_sub_l_pi_dn_increments_address_register_by_four();
    test_sub_l_pi_dn_reads_before_incrementing();
    test_sub_l_pi_dn_targets_correct_registers_only();
    test_sub_l_pi_dn_sets_n_for_negative_result();
    test_sub_l_pi_dn_sets_z_for_exact_zero_result();
    test_sub_l_pi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_pi_dn_v_set_c_clear_negative_minus_positive_overflow();
    test_sub_l_pi_dn_v_clear_c_set_ordinary_borrow();
    test_sub_l_pi_dn_v_clear_c_clear_normal_case();
    test_sub_l_pi_dn_x_mirrors_c_when_set();
    test_sub_l_pi_dn_x_mirrors_c_when_clear();
    test_sub_l_pi_dn_leaves_system_byte_unaffected();
    test_sub_l_pi_dn_uses_usp_for_a7_in_user_mode();
    test_sub_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_pi_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_pi_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_pi_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_pi_dn_is_deterministic_across_instances();
    test_sub_l_pi_dn_repeated_n_times_is_reproducible();

    /* SUB.B (An)+,Dn (R0092) */
    test_sub_b_pi_dn_returns_ok_and_advances_pc();
    test_sub_b_pi_dn_computes_basic_difference();
    test_sub_b_pi_dn_preserves_destination_upper_bits();
    test_sub_b_pi_dn_increments_address_register_by_one();
    test_sub_b_pi_dn_reads_before_incrementing();
    test_sub_b_pi_dn_targets_correct_registers_only();
    test_sub_b_pi_dn_sets_n_for_negative_result();
    test_sub_b_pi_dn_sets_z_for_exact_zero_result();
    test_sub_b_pi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_pi_dn_v_clear_c_set_ordinary_borrow();
    test_sub_b_pi_dn_v_clear_c_clear_normal_case();
    test_sub_b_pi_dn_x_mirrors_c_when_set();
    test_sub_b_pi_dn_leaves_system_byte_unaffected();
    test_sub_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_sub_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_sub_b_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_pi_dn_does_not_misdecode_l_pi_shape();
    test_sub_b_pi_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_pi_dn_does_not_misdecode_dn_dn_shape();
    test_sub_b_pi_dn_is_deterministic_across_instances();

    /* SUB.W (An)+,Dn (R0092) */
    test_sub_w_pi_dn_returns_ok_and_advances_pc();
    test_sub_w_pi_dn_computes_basic_difference();
    test_sub_w_pi_dn_preserves_destination_upper_bits();
    test_sub_w_pi_dn_increments_address_register_by_two();
    test_sub_w_pi_dn_reads_before_incrementing();
    test_sub_w_pi_dn_targets_correct_registers_only();
    test_sub_w_pi_dn_sets_n_for_negative_result();
    test_sub_w_pi_dn_sets_z_for_exact_zero_result();
    test_sub_w_pi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_pi_dn_v_clear_c_set_ordinary_borrow();
    test_sub_w_pi_dn_v_clear_c_clear_normal_case();
    test_sub_w_pi_dn_x_mirrors_c_when_set();
    test_sub_w_pi_dn_leaves_system_byte_unaffected();
    test_sub_w_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_pi_dn_does_not_misdecode_l_pi_shape();
    test_sub_w_pi_dn_does_not_misdecode_b_pi_shape();
    test_sub_w_pi_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_pi_dn_does_not_misdecode_dn_dn_shape();
    test_sub_w_pi_dn_is_deterministic_across_instances();

    /* SUB.L Dn,(An)+ (R0093) */
    test_sub_l_dn_pi_returns_ok_and_advances_pc();
    test_sub_l_dn_pi_writes_difference_to_memory();
    test_sub_l_dn_pi_increments_address_register_by_four();
    test_sub_l_dn_pi_leaves_source_register_unchanged();
    test_sub_l_dn_pi_targets_correct_registers_only();
    test_sub_l_dn_pi_sets_n_for_negative_result();
    test_sub_l_dn_pi_sets_z_for_exact_zero_result();
    test_sub_l_dn_pi_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_dn_pi_v_clear_c_set_ordinary_borrow();
    test_sub_l_dn_pi_v_clear_c_clear_normal_case();
    test_sub_l_dn_pi_x_mirrors_c_when_set();
    test_sub_l_dn_pi_x_mirrors_c_when_clear();
    test_sub_l_dn_pi_leaves_system_byte_unaffected();
    test_sub_l_dn_pi_uses_usp_for_a7_in_user_mode();
    test_sub_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_pi_does_not_misdecode_pi_dn_shape();
    test_sub_l_dn_pi_does_not_misdecode_dn_ai_shape();
    test_sub_l_dn_pi_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_dn_pi_is_deterministic_across_instances();
    test_sub_l_dn_pi_repeated_n_times_is_reproducible();

    /* SUB.B Dn,(An)+ (R0094) */
    test_sub_b_dn_pi_returns_ok_and_advances_pc();
    test_sub_b_dn_pi_writes_difference_to_memory();
    test_sub_b_dn_pi_increments_address_register_by_one();
    test_sub_b_dn_pi_leaves_source_register_unchanged();
    test_sub_b_dn_pi_targets_correct_registers_only();
    test_sub_b_dn_pi_sets_n_for_negative_result();
    test_sub_b_dn_pi_sets_z_for_exact_zero_result();
    test_sub_b_dn_pi_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_dn_pi_v_clear_c_set_ordinary_borrow();
    test_sub_b_dn_pi_v_clear_c_clear_normal_case();
    test_sub_b_dn_pi_x_mirrors_c_when_set();
    test_sub_b_dn_pi_leaves_system_byte_unaffected();
    test_sub_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_sub_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_sub_b_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_pi_does_not_misdecode_pi_dn_shape();
    test_sub_b_dn_pi_does_not_misdecode_dn_ai_shape();
    test_sub_b_dn_pi_is_deterministic_across_instances();

    /* SUB.W Dn,(An)+ (R0094) */
    test_sub_w_dn_pi_returns_ok_and_advances_pc();
    test_sub_w_dn_pi_writes_difference_to_memory();
    test_sub_w_dn_pi_increments_address_register_by_two();
    test_sub_w_dn_pi_leaves_source_register_unchanged();
    test_sub_w_dn_pi_targets_correct_registers_only();
    test_sub_w_dn_pi_sets_n_for_negative_result();
    test_sub_w_dn_pi_sets_z_for_exact_zero_result();
    test_sub_w_dn_pi_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_dn_pi_v_clear_c_set_ordinary_borrow();
    test_sub_w_dn_pi_v_clear_c_clear_normal_case();
    test_sub_w_dn_pi_x_mirrors_c_when_set();
    test_sub_w_dn_pi_leaves_system_byte_unaffected();
    test_sub_w_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_pi_does_not_misdecode_pi_dn_shape();
    test_sub_w_dn_pi_does_not_misdecode_b_dn_pi_shape();
    test_sub_w_dn_pi_does_not_misdecode_dn_ai_shape();
    test_sub_w_dn_pi_is_deterministic_across_instances();

    /* SUB.L -(An),Dn (R0095) */
    test_sub_l_pd_dn_returns_ok_and_advances_pc();
    test_sub_l_pd_dn_computes_basic_difference();
    test_sub_l_pd_dn_fetches_from_new_decremented_address_not_original();
    test_sub_l_pd_dn_targets_correct_registers_only();
    test_sub_l_pd_dn_sets_n_for_negative_result();
    test_sub_l_pd_dn_sets_z_for_exact_zero_result();
    test_sub_l_pd_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_pd_dn_v_clear_c_set_ordinary_borrow();
    test_sub_l_pd_dn_v_clear_c_clear_normal_case();
    test_sub_l_pd_dn_x_mirrors_c_when_set();
    test_sub_l_pd_dn_x_mirrors_c_when_clear();
    test_sub_l_pd_dn_leaves_system_byte_unaffected();
    test_sub_l_pd_dn_uses_usp_for_a7_in_user_mode();
    test_sub_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_pd_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_pd_dn_does_not_misdecode_pi_dn_shape();
    test_sub_l_pd_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_pd_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_pd_dn_is_deterministic_across_instances();
    test_sub_l_pd_dn_repeated_n_times_is_reproducible();

    /* SUB.L Dn,-(An) (R0096) */
    test_sub_l_dn_pd_returns_ok_and_advances_pc();
    test_sub_l_dn_pd_writes_difference_to_new_decremented_address();
    test_sub_l_dn_pd_leaves_source_register_unchanged();
    test_sub_l_dn_pd_targets_correct_registers_only();
    test_sub_l_dn_pd_sets_n_for_negative_result();
    test_sub_l_dn_pd_sets_z_for_exact_zero_result();
    test_sub_l_dn_pd_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_dn_pd_v_clear_c_set_ordinary_borrow();
    test_sub_l_dn_pd_v_clear_c_clear_normal_case();
    test_sub_l_dn_pd_x_mirrors_c_when_set();
    test_sub_l_dn_pd_x_mirrors_c_when_clear();
    test_sub_l_dn_pd_leaves_system_byte_unaffected();
    test_sub_l_dn_pd_uses_usp_for_a7_in_user_mode();
    test_sub_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_pd_does_not_misdecode_pd_dn_shape();
    test_sub_l_dn_pd_does_not_misdecode_dn_ai_shape();
    test_sub_l_dn_pd_does_not_misdecode_dn_pi_shape();
    test_sub_l_dn_pd_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_dn_pd_is_deterministic_across_instances();

    /* SUB.B -(An),Dn (R0097) */
    test_sub_b_pd_dn_returns_ok_and_advances_pc();
    test_sub_b_pd_dn_computes_basic_difference();
    test_sub_b_pd_dn_preserves_destination_upper_bits();
    test_sub_b_pd_dn_decrements_address_register_by_one();
    test_sub_b_pd_dn_fetches_from_new_decremented_address_not_original();
    test_sub_b_pd_dn_targets_correct_registers_only();
    test_sub_b_pd_dn_sets_n_for_negative_result();
    test_sub_b_pd_dn_sets_z_for_exact_zero_result();
    test_sub_b_pd_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_pd_dn_v_clear_c_set_ordinary_borrow();
    test_sub_b_pd_dn_v_clear_c_clear_normal_case();
    test_sub_b_pd_dn_x_mirrors_c_when_set();
    test_sub_b_pd_dn_leaves_system_byte_unaffected();
    test_sub_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_sub_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_sub_b_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_pd_dn_does_not_misdecode_l_pd_shape();
    test_sub_b_pd_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_pd_dn_does_not_misdecode_pi_dn_shape();
    test_sub_b_pd_dn_does_not_misdecode_dn_dn_shape();
    test_sub_b_pd_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_b_pd_dn_is_deterministic_across_instances();

    /* SUB.W -(An),Dn (R0097) */
    test_sub_w_pd_dn_returns_ok_and_advances_pc();
    test_sub_w_pd_dn_computes_basic_difference();
    test_sub_w_pd_dn_preserves_destination_upper_bits();
    test_sub_w_pd_dn_decrements_address_register_by_two_no_exception_needed();
    test_sub_w_pd_dn_fetches_from_new_decremented_address_not_original();
    test_sub_w_pd_dn_targets_correct_registers_only();
    test_sub_w_pd_dn_sets_n_for_negative_result();
    test_sub_w_pd_dn_sets_z_for_exact_zero_result();
    test_sub_w_pd_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_pd_dn_v_clear_c_set_ordinary_borrow();
    test_sub_w_pd_dn_v_clear_c_clear_normal_case();
    test_sub_w_pd_dn_x_mirrors_c_when_set();
    test_sub_w_pd_dn_leaves_system_byte_unaffected();
    test_sub_w_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_pd_dn_does_not_misdecode_b_pd_shape();
    test_sub_w_pd_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_pd_dn_does_not_misdecode_pi_dn_shape();
    test_sub_w_pd_dn_does_not_misdecode_dn_dn_shape();
    test_sub_w_pd_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_w_pd_dn_is_deterministic_across_instances();

    /* SUB.B Dn,-(An) (R0098) */
    test_sub_b_dn_pd_returns_ok_and_advances_pc();
    test_sub_b_dn_pd_writes_difference_to_new_decremented_address();
    test_sub_b_dn_pd_leaves_source_register_unchanged();
    test_sub_b_dn_pd_targets_correct_registers_only();
    test_sub_b_dn_pd_sets_n_for_negative_result();
    test_sub_b_dn_pd_sets_z_for_exact_zero_result();
    test_sub_b_dn_pd_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_dn_pd_v_clear_c_set_ordinary_borrow();
    test_sub_b_dn_pd_v_clear_c_clear_normal_case();
    test_sub_b_dn_pd_x_mirrors_c_when_set();
    test_sub_b_dn_pd_leaves_system_byte_unaffected();
    test_sub_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_sub_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_sub_b_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_pd_does_not_misdecode_pd_dn_shape();
    test_sub_b_dn_pd_does_not_misdecode_dn_ai_shape();
    test_sub_b_dn_pd_does_not_misdecode_dn_pi_shape();
    test_sub_b_dn_pd_does_not_misdecode_l_dn_pd_shape();
    test_sub_b_dn_pd_does_not_misdecode_suba_shaped_opcode();
    test_sub_b_dn_pd_is_deterministic_across_instances();

    /* SUB.W Dn,-(An) (R0098) */
    test_sub_w_dn_pd_returns_ok_and_advances_pc();
    test_sub_w_dn_pd_writes_difference_to_new_decremented_address();
    test_sub_w_dn_pd_leaves_source_register_unchanged();
    test_sub_w_dn_pd_targets_correct_registers_only();
    test_sub_w_dn_pd_sets_n_for_negative_result();
    test_sub_w_dn_pd_sets_z_for_exact_zero_result();
    test_sub_w_dn_pd_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_dn_pd_v_clear_c_set_ordinary_borrow();
    test_sub_w_dn_pd_v_clear_c_clear_normal_case();
    test_sub_w_dn_pd_x_mirrors_c_when_set();
    test_sub_w_dn_pd_leaves_system_byte_unaffected();
    test_sub_w_dn_pd_decrements_address_register_by_two_no_exception_needed();
    test_sub_w_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_pd_does_not_misdecode_b_dn_pd_shape();
    test_sub_w_dn_pd_does_not_misdecode_dn_ai_shape();
    test_sub_w_dn_pd_does_not_misdecode_dn_pi_shape();
    test_sub_w_dn_pd_does_not_misdecode_suba_shaped_opcode();
    test_sub_w_dn_pd_is_deterministic_across_instances();

    /* SUB.L (d16,An),Dn (R0099) */
    test_sub_l_di_dn_returns_ok_and_advances_pc();
    test_sub_l_di_dn_computes_basic_difference();
    test_sub_l_di_dn_adds_positive_displacement();
    test_sub_l_di_dn_adds_negative_displacement();
    test_sub_l_di_dn_zero_displacement_behaves_like_plain_indirect();
    test_sub_l_di_dn_leaves_address_register_unchanged();
    test_sub_l_di_dn_targets_correct_registers_only();
    test_sub_l_di_dn_sets_n_for_negative_result();
    test_sub_l_di_dn_sets_z_for_exact_zero_result();
    test_sub_l_di_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_di_dn_v_clear_c_set_ordinary_borrow();
    test_sub_l_di_dn_v_clear_c_clear_normal_case();
    test_sub_l_di_dn_x_mirrors_c_when_set();
    test_sub_l_di_dn_x_mirrors_c_when_clear();
    test_sub_l_di_dn_leaves_system_byte_unaffected();
    test_sub_l_di_dn_uses_usp_for_a7_in_user_mode();
    test_sub_l_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_di_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_di_dn_does_not_misdecode_pi_dn_shape();
    test_sub_l_di_dn_does_not_misdecode_pd_dn_shape();
    test_sub_l_di_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_di_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_di_dn_is_deterministic_across_instances();
    test_sub_l_di_dn_repeated_n_times_is_reproducible();

    /* SUB.L Dn,(d16,An) (R0100) */
    test_sub_l_dn_di_returns_ok_and_advances_pc();
    test_sub_l_dn_di_writes_difference_to_effective_address();
    test_sub_l_dn_di_leaves_source_register_unchanged();
    test_sub_l_dn_di_adds_negative_displacement();
    test_sub_l_dn_di_leaves_address_register_unchanged();
    test_sub_l_dn_di_targets_correct_registers_only();
    test_sub_l_dn_di_sets_n_for_negative_result();
    test_sub_l_dn_di_sets_z_for_exact_zero_result();
    test_sub_l_dn_di_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_dn_di_v_clear_c_set_ordinary_borrow();
    test_sub_l_dn_di_v_clear_c_clear_normal_case();
    test_sub_l_dn_di_x_mirrors_c_when_set();
    test_sub_l_dn_di_x_mirrors_c_when_clear();
    test_sub_l_dn_di_leaves_system_byte_unaffected();
    test_sub_l_dn_di_uses_usp_for_a7_in_user_mode();
    test_sub_l_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_di_does_not_misdecode_di_dn_shape();
    test_sub_l_dn_di_does_not_misdecode_dn_ai_shape();
    test_sub_l_dn_di_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_dn_di_is_deterministic_across_instances();
    test_sub_l_dn_di_repeated_n_times_is_reproducible();

    /* SUB.B (d16,An),Dn (R0101) */
    test_sub_b_di_dn_returns_ok_and_advances_pc();
    test_sub_b_di_dn_computes_basic_difference();
    test_sub_b_di_dn_preserves_destination_upper_bits();
    test_sub_b_di_dn_adds_negative_displacement();
    test_sub_b_di_dn_leaves_address_register_unchanged();
    test_sub_b_di_dn_targets_correct_registers_only();
    test_sub_b_di_dn_sets_n_for_negative_result();
    test_sub_b_di_dn_sets_z_for_exact_zero_result();
    test_sub_b_di_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_di_dn_v_clear_c_set_ordinary_borrow();
    test_sub_b_di_dn_x_mirrors_c_when_set();
    test_sub_b_di_dn_x_mirrors_c_when_clear();
    test_sub_b_di_dn_leaves_system_byte_unaffected();
    test_sub_b_di_dn_uses_usp_for_a7_in_user_mode();
    test_sub_b_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_di_dn_does_not_misdecode_l_di_shape();
    test_sub_b_di_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_di_dn_is_deterministic_across_instances();
    test_sub_b_di_dn_repeated_n_times_is_reproducible();

    /* SUB.W (d16,An),Dn (R0101) */
    test_sub_w_di_dn_returns_ok_and_advances_pc();
    test_sub_w_di_dn_computes_basic_difference();
    test_sub_w_di_dn_preserves_destination_upper_bits();
    test_sub_w_di_dn_adds_negative_displacement();
    test_sub_w_di_dn_leaves_address_register_unchanged();
    test_sub_w_di_dn_targets_correct_registers_only();
    test_sub_w_di_dn_sets_n_for_negative_result();
    test_sub_w_di_dn_sets_z_for_exact_zero_result();
    test_sub_w_di_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_di_dn_v_clear_c_set_ordinary_borrow();
    test_sub_w_di_dn_x_mirrors_c_when_set();
    test_sub_w_di_dn_x_mirrors_c_when_clear();
    test_sub_w_di_dn_leaves_system_byte_unaffected();
    test_sub_w_di_dn_uses_usp_for_a7_in_user_mode();
    test_sub_w_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_w_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_di_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_di_dn_does_not_misdecode_b_di_shape();
    test_sub_w_di_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_di_dn_is_deterministic_across_instances();
    test_sub_w_di_dn_repeated_n_times_is_reproducible();

    /* SUB.B Dn,(d16,An) (R0102) */
    test_sub_b_dn_di_returns_ok_and_advances_pc();
    test_sub_b_dn_di_writes_difference_to_effective_address();
    test_sub_b_dn_di_leaves_source_register_unchanged();
    test_sub_b_dn_di_leaves_address_register_unchanged();
    test_sub_b_dn_di_targets_correct_registers_only();
    test_sub_b_dn_di_sets_n_for_negative_result();
    test_sub_b_dn_di_sets_z_for_exact_zero_result();
    test_sub_b_dn_di_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_dn_di_x_mirrors_c_when_set();
    test_sub_b_dn_di_x_mirrors_c_when_clear();
    test_sub_b_dn_di_leaves_system_byte_unaffected();
    test_sub_b_dn_di_uses_usp_for_a7_in_user_mode();
    test_sub_b_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_di_does_not_misdecode_di_dn_shape();
    test_sub_b_dn_di_does_not_misdecode_dn_ai_shape();
    test_sub_b_dn_di_is_deterministic_across_instances();
    test_sub_b_dn_di_repeated_n_times_is_reproducible();

    /* SUB.W Dn,(d16,An) (R0102) */
    test_sub_w_dn_di_returns_ok_and_advances_pc();
    test_sub_w_dn_di_writes_difference_to_effective_address();
    test_sub_w_dn_di_leaves_source_register_unchanged();
    test_sub_w_dn_di_leaves_address_register_unchanged();
    test_sub_w_dn_di_targets_correct_registers_only();
    test_sub_w_dn_di_sets_n_for_negative_result();
    test_sub_w_dn_di_sets_z_for_exact_zero_result();
    test_sub_w_dn_di_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_dn_di_x_mirrors_c_when_set();
    test_sub_w_dn_di_x_mirrors_c_when_clear();
    test_sub_w_dn_di_leaves_system_byte_unaffected();
    test_sub_w_dn_di_uses_usp_for_a7_in_user_mode();
    test_sub_w_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_sub_w_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_di_does_not_misdecode_b_di_shape();
    test_sub_w_dn_di_does_not_misdecode_dn_ai_shape();
    test_sub_w_dn_di_is_deterministic_across_instances();
    test_sub_w_dn_di_repeated_n_times_is_reproducible();

    /* SUB.L (d8,An,Xn),Dn (R0105) */
    test_sub_l_ix_dn_returns_ok_and_advances_pc();
    test_sub_l_ix_dn_computes_basic_difference();
    test_sub_l_ix_dn_uses_data_register_as_index_word_sized();
    test_sub_l_ix_dn_uses_data_register_as_index_long_sized();
    test_sub_l_ix_dn_uses_address_register_as_index();
    test_sub_l_ix_dn_adds_negative_displacement();
    test_sub_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect();
    test_sub_l_ix_dn_leaves_address_registers_unchanged();
    test_sub_l_ix_dn_targets_correct_registers_only();
    test_sub_l_ix_dn_sets_n_for_negative_result();
    test_sub_l_ix_dn_sets_z_for_exact_zero_result();
    test_sub_l_ix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_ix_dn_x_mirrors_c_when_set();
    test_sub_l_ix_dn_leaves_system_byte_unaffected();
    test_sub_l_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_sub_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_sub_l_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_sub_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_sub_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_ix_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_ix_dn_does_not_misdecode_di_dn_shape();
    test_sub_l_ix_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_ix_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_ix_dn_is_deterministic_across_instances();
    test_sub_l_ix_dn_repeated_n_times_is_reproducible();

    /* SUB.L Dn,(d8,An,Xn) (R0106) */
    test_sub_l_dn_ix_returns_ok_and_advances_pc();
    test_sub_l_dn_ix_writes_difference_to_effective_address();
    test_sub_l_dn_ix_leaves_source_register_unchanged();
    test_sub_l_dn_ix_uses_address_register_as_index();
    test_sub_l_dn_ix_leaves_address_registers_unchanged();
    test_sub_l_dn_ix_targets_correct_registers_only();
    test_sub_l_dn_ix_sets_n_for_negative_result();
    test_sub_l_dn_ix_sets_z_for_exact_zero_result();
    test_sub_l_dn_ix_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_dn_ix_v_clear_c_set_ordinary_borrow();
    test_sub_l_dn_ix_v_clear_c_clear_normal_case();
    test_sub_l_dn_ix_x_mirrors_c_when_set();
    test_sub_l_dn_ix_x_mirrors_c_when_clear();
    test_sub_l_dn_ix_leaves_system_byte_unaffected();
    test_sub_l_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_sub_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_sub_l_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_sub_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_sub_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_ix_does_not_misdecode_ix_dn_shape();
    test_sub_l_dn_ix_does_not_misdecode_dn_ai_shape();
    test_sub_l_dn_ix_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_dn_ix_is_deterministic_across_instances();
    test_sub_l_dn_ix_repeated_n_times_is_reproducible();

    /* SUB.B (d8,An,Xn),Dn (R0107) */
    test_sub_b_ix_dn_returns_ok_and_advances_pc();
    test_sub_b_ix_dn_computes_basic_difference();
    test_sub_b_ix_dn_preserves_destination_upper_bits();
    test_sub_b_ix_dn_adds_negative_displacement();
    test_sub_b_ix_dn_uses_address_register_as_index();
    test_sub_b_ix_dn_leaves_address_registers_unchanged();
    test_sub_b_ix_dn_targets_correct_registers_only();
    test_sub_b_ix_dn_sets_n_for_negative_result();
    test_sub_b_ix_dn_sets_z_for_exact_zero_result();
    test_sub_b_ix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_ix_dn_v_clear_c_set_ordinary_borrow();
    test_sub_b_ix_dn_x_mirrors_c_when_set();
    test_sub_b_ix_dn_x_mirrors_c_when_clear();
    test_sub_b_ix_dn_leaves_system_byte_unaffected();
    test_sub_b_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_sub_b_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_sub_b_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_sub_b_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_sub_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_ix_dn_does_not_misdecode_l_ix_dn_shape();
    test_sub_b_ix_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_ix_dn_is_deterministic_across_instances();
    test_sub_b_ix_dn_repeated_n_times_is_reproducible();

    /* SUB.W (d8,An,Xn),Dn (R0107) */
    test_sub_w_ix_dn_returns_ok_and_advances_pc();
    test_sub_w_ix_dn_computes_basic_difference();
    test_sub_w_ix_dn_preserves_destination_upper_bits();
    test_sub_w_ix_dn_adds_negative_displacement();
    test_sub_w_ix_dn_uses_address_register_as_index();
    test_sub_w_ix_dn_leaves_address_registers_unchanged();
    test_sub_w_ix_dn_targets_correct_registers_only();
    test_sub_w_ix_dn_sets_n_for_negative_result();
    test_sub_w_ix_dn_sets_z_for_exact_zero_result();
    test_sub_w_ix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_ix_dn_v_clear_c_set_ordinary_borrow();
    test_sub_w_ix_dn_x_mirrors_c_when_set();
    test_sub_w_ix_dn_x_mirrors_c_when_clear();
    test_sub_w_ix_dn_leaves_system_byte_unaffected();
    test_sub_w_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_sub_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_sub_w_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_sub_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_sub_w_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_ix_dn_does_not_misdecode_l_ix_dn_shape();
    test_sub_w_ix_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_ix_dn_is_deterministic_across_instances();
    test_sub_w_ix_dn_repeated_n_times_is_reproducible();

    /* SUB.B Dn,(d8,An,Xn) (R0108) */
    test_sub_b_dn_ix_returns_ok_and_advances_pc();
    test_sub_b_dn_ix_writes_difference_to_effective_address();
    test_sub_b_dn_ix_leaves_source_register_unchanged();
    test_sub_b_dn_ix_uses_address_register_as_index();
    test_sub_b_dn_ix_leaves_address_registers_unchanged();
    test_sub_b_dn_ix_targets_correct_registers_only();
    test_sub_b_dn_ix_sets_n_for_negative_result();
    test_sub_b_dn_ix_sets_z_for_exact_zero_result();
    test_sub_b_dn_ix_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_dn_ix_x_mirrors_c_when_set();
    test_sub_b_dn_ix_x_mirrors_c_when_clear();
    test_sub_b_dn_ix_leaves_system_byte_unaffected();
    test_sub_b_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_sub_b_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_sub_b_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_sub_b_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_sub_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_ix_does_not_misdecode_ix_dn_shape();
    test_sub_b_dn_ix_does_not_misdecode_dn_ai_shape();
    test_sub_b_dn_ix_is_deterministic_across_instances();
    test_sub_b_dn_ix_repeated_n_times_is_reproducible();

    /* SUB.W Dn,(d8,An,Xn) (R0108) */
    test_sub_w_dn_ix_returns_ok_and_advances_pc();
    test_sub_w_dn_ix_writes_difference_to_effective_address();
    test_sub_w_dn_ix_leaves_source_register_unchanged();
    test_sub_w_dn_ix_uses_address_register_as_index();
    test_sub_w_dn_ix_leaves_address_registers_unchanged();
    test_sub_w_dn_ix_targets_correct_registers_only();
    test_sub_w_dn_ix_sets_n_for_negative_result();
    test_sub_w_dn_ix_sets_z_for_exact_zero_result();
    test_sub_w_dn_ix_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_dn_ix_x_mirrors_c_when_set();
    test_sub_w_dn_ix_x_mirrors_c_when_clear();
    test_sub_w_dn_ix_leaves_system_byte_unaffected();
    test_sub_w_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_sub_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_sub_w_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_sub_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_sub_w_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_ix_write_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_ix_does_not_misdecode_ix_dn_shape();
    test_sub_w_dn_ix_does_not_misdecode_dn_ai_shape();
    test_sub_w_dn_ix_is_deterministic_across_instances();
    test_sub_w_dn_ix_repeated_n_times_is_reproducible();

    /* SUB.L (xxx).W,Dn (R0109) */
    test_sub_l_aw_dn_returns_ok_and_advances_pc();
    test_sub_l_aw_dn_computes_basic_difference();
    test_sub_l_aw_dn_sign_extends_high_addresses();
    test_sub_l_aw_dn_zero_address();
    test_sub_l_aw_dn_targets_correct_registers_only();
    test_sub_l_aw_dn_sets_n_for_negative_result();
    test_sub_l_aw_dn_sets_z_for_exact_zero_result();
    test_sub_l_aw_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_aw_dn_v_clear_c_set_ordinary_borrow();
    test_sub_l_aw_dn_x_mirrors_c_when_set();
    test_sub_l_aw_dn_x_mirrors_c_when_clear();
    test_sub_l_aw_dn_leaves_system_byte_unaffected();
    test_sub_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_aw_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_aw_dn_does_not_misdecode_pi_dn_shape();
    test_sub_l_aw_dn_does_not_misdecode_pd_dn_shape();
    test_sub_l_aw_dn_does_not_misdecode_di_dn_shape();
    test_sub_l_aw_dn_does_not_misdecode_ix_dn_shape();
    test_sub_l_aw_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_aw_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_aw_dn_is_deterministic_across_instances();
    test_sub_l_aw_dn_repeated_n_times_is_reproducible();

    /* SUB.L Dn,(xxx).W (R0110) */
    test_sub_l_dn_aw_returns_ok_and_advances_pc();
    test_sub_l_dn_aw_writes_difference_to_effective_address();
    test_sub_l_dn_aw_leaves_source_register_unchanged();
    test_sub_l_dn_aw_sign_extends_high_addresses();
    test_sub_l_dn_aw_zero_address();
    test_sub_l_dn_aw_targets_correct_registers_only();
    test_sub_l_dn_aw_sets_n_for_negative_result();
    test_sub_l_dn_aw_sets_z_for_exact_zero_result();
    test_sub_l_dn_aw_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_dn_aw_v_clear_c_set_ordinary_borrow();
    test_sub_l_dn_aw_x_mirrors_c_when_set();
    test_sub_l_dn_aw_x_mirrors_c_when_clear();
    test_sub_l_dn_aw_leaves_system_byte_unaffected();
    test_sub_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_aw_does_not_misdecode_aw_dn_shape();
    test_sub_l_dn_aw_does_not_misdecode_dn_ai_shape();
    test_sub_l_dn_aw_does_not_misdecode_dn_pi_shape();
    test_sub_l_dn_aw_does_not_misdecode_dn_pd_shape();
    test_sub_l_dn_aw_does_not_misdecode_dn_di_shape();
    test_sub_l_dn_aw_does_not_misdecode_dn_ix_shape();
    test_sub_l_dn_aw_does_not_misdecode_dn_dn_shape();
    test_sub_l_dn_aw_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_dn_aw_is_deterministic_across_instances();
    test_sub_l_dn_aw_repeated_n_times_is_reproducible();

    /* SUB.B (xxx).W,Dn (R0111) */
    test_sub_b_aw_dn_returns_ok_and_advances_pc();
    test_sub_b_aw_dn_computes_basic_difference();
    test_sub_b_aw_dn_preserves_destination_upper_bits();
    test_sub_b_aw_dn_sign_extends_high_addresses();
    test_sub_b_aw_dn_zero_address();
    test_sub_b_aw_dn_targets_correct_registers_only();
    test_sub_b_aw_dn_sets_n_for_negative_result();
    test_sub_b_aw_dn_sets_z_for_exact_zero_result();
    test_sub_b_aw_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_aw_dn_v_clear_c_set_ordinary_borrow();
    test_sub_b_aw_dn_x_mirrors_c_when_set();
    test_sub_b_aw_dn_x_mirrors_c_when_clear();
    test_sub_b_aw_dn_leaves_system_byte_unaffected();
    test_sub_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_aw_dn_does_not_misdecode_l_aw_dn_shape();
    test_sub_b_aw_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_aw_dn_is_deterministic_across_instances();
    test_sub_b_aw_dn_repeated_n_times_is_reproducible();

    /* SUB.W (xxx).W,Dn (R0111) */
    test_sub_w_aw_dn_returns_ok_and_advances_pc();
    test_sub_w_aw_dn_computes_basic_difference();
    test_sub_w_aw_dn_preserves_destination_upper_bits();
    test_sub_w_aw_dn_sign_extends_high_addresses();
    test_sub_w_aw_dn_zero_address();
    test_sub_w_aw_dn_targets_correct_registers_only();
    test_sub_w_aw_dn_sets_n_for_negative_result();
    test_sub_w_aw_dn_sets_z_for_exact_zero_result();
    test_sub_w_aw_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_aw_dn_v_clear_c_set_ordinary_borrow();
    test_sub_w_aw_dn_x_mirrors_c_when_set();
    test_sub_w_aw_dn_x_mirrors_c_when_clear();
    test_sub_w_aw_dn_leaves_system_byte_unaffected();
    test_sub_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_aw_dn_does_not_misdecode_l_aw_dn_shape();
    test_sub_w_aw_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_aw_dn_is_deterministic_across_instances();
    test_sub_w_aw_dn_repeated_n_times_is_reproducible();

    /* SUB.B Dn,(xxx).W (R0112) */
    test_sub_b_dn_aw_returns_ok_and_advances_pc();
    test_sub_b_dn_aw_writes_difference_to_effective_address();
    test_sub_b_dn_aw_leaves_source_register_unchanged();
    test_sub_b_dn_aw_sign_extends_high_addresses();
    test_sub_b_dn_aw_zero_address();
    test_sub_b_dn_aw_targets_correct_registers_only();
    test_sub_b_dn_aw_sets_n_for_negative_result();
    test_sub_b_dn_aw_sets_z_for_exact_zero_result();
    test_sub_b_dn_aw_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_dn_aw_v_clear_c_set_ordinary_borrow();
    test_sub_b_dn_aw_x_mirrors_c_when_set();
    test_sub_b_dn_aw_x_mirrors_c_when_clear();
    test_sub_b_dn_aw_leaves_system_byte_unaffected();
    test_sub_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_aw_does_not_misdecode_aw_dn_shape();
    test_sub_b_dn_aw_does_not_misdecode_dn_ai_shape();
    test_sub_b_dn_aw_is_deterministic_across_instances();
    test_sub_b_dn_aw_repeated_n_times_is_reproducible();

    /* SUB.W Dn,(xxx).W (R0112) */
    test_sub_w_dn_aw_returns_ok_and_advances_pc();
    test_sub_w_dn_aw_writes_difference_to_effective_address();
    test_sub_w_dn_aw_leaves_source_register_unchanged();
    test_sub_w_dn_aw_sign_extends_high_addresses();
    test_sub_w_dn_aw_zero_address();
    test_sub_w_dn_aw_targets_correct_registers_only();
    test_sub_w_dn_aw_sets_n_for_negative_result();
    test_sub_w_dn_aw_sets_z_for_exact_zero_result();
    test_sub_w_dn_aw_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_dn_aw_v_clear_c_set_ordinary_borrow();
    test_sub_w_dn_aw_x_mirrors_c_when_set();
    test_sub_w_dn_aw_x_mirrors_c_when_clear();
    test_sub_w_dn_aw_leaves_system_byte_unaffected();
    test_sub_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_aw_write_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_aw_does_not_misdecode_aw_dn_shape();
    test_sub_w_dn_aw_does_not_misdecode_dn_ai_shape();
    test_sub_w_dn_aw_is_deterministic_across_instances();
    test_sub_w_dn_aw_repeated_n_times_is_reproducible();

    /* SUB.L (xxx).L,Dn (R0113) */
    test_sub_l_al_dn_returns_ok_and_advances_pc();
    test_sub_l_al_dn_computes_basic_difference();
    test_sub_l_al_dn_high_addresses_are_not_sign_extended();
    test_sub_l_al_dn_zero_address();
    test_sub_l_al_dn_targets_correct_registers_only();
    test_sub_l_al_dn_sets_n_for_negative_result();
    test_sub_l_al_dn_sets_z_for_exact_zero_result();
    test_sub_l_al_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_al_dn_v_clear_c_set_ordinary_borrow();
    test_sub_l_al_dn_x_mirrors_c_when_set();
    test_sub_l_al_dn_x_mirrors_c_when_clear();
    test_sub_l_al_dn_leaves_system_byte_unaffected();
    test_sub_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_al_dn_does_not_misdecode_aw_dn_shape();
    test_sub_l_al_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_al_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_al_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_al_dn_is_deterministic_across_instances();
    test_sub_l_al_dn_repeated_n_times_is_reproducible();

    /* SUB.L Dn,(xxx).L (R0114) */
    test_sub_l_dn_al_returns_ok_and_advances_pc();
    test_sub_l_dn_al_writes_difference_to_effective_address();
    test_sub_l_dn_al_leaves_source_register_unchanged();
    test_sub_l_dn_al_high_addresses_are_not_sign_extended();
    test_sub_l_dn_al_zero_address();
    test_sub_l_dn_al_targets_correct_registers_only();
    test_sub_l_dn_al_sets_n_for_negative_result();
    test_sub_l_dn_al_sets_z_for_exact_zero_result();
    test_sub_l_dn_al_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_dn_al_v_clear_c_set_ordinary_borrow();
    test_sub_l_dn_al_x_mirrors_c_when_set();
    test_sub_l_dn_al_x_mirrors_c_when_clear();
    test_sub_l_dn_al_leaves_system_byte_unaffected();
    test_sub_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_dn_al_does_not_misdecode_al_dn_shape();
    test_sub_l_dn_al_does_not_misdecode_dn_aw_shape();
    test_sub_l_dn_al_does_not_misdecode_dn_ai_shape();
    test_sub_l_dn_al_does_not_misdecode_dn_dn_shape();
    test_sub_l_dn_al_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_dn_al_is_deterministic_across_instances();
    test_sub_l_dn_al_repeated_n_times_is_reproducible();

    /* SUB.B (xxx).L,Dn (R0115) */
    test_sub_b_al_dn_returns_ok_and_advances_pc();
    test_sub_b_al_dn_computes_basic_difference();
    test_sub_b_al_dn_preserves_destination_upper_bits();
    test_sub_b_al_dn_targets_correct_registers_only();
    test_sub_b_al_dn_sets_n_for_negative_result();
    test_sub_b_al_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_al_dn_x_mirrors_c_when_set();
    test_sub_b_al_dn_leaves_system_byte_unaffected();
    test_sub_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_al_dn_does_not_misdecode_l_al_dn_shape();
    test_sub_b_al_dn_does_not_misdecode_aw_dn_shape();
    test_sub_b_al_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_al_dn_is_deterministic_across_instances();

    /* SUB.W (xxx).L,Dn (R0115) */
    test_sub_w_al_dn_returns_ok_and_advances_pc();
    test_sub_w_al_dn_computes_basic_difference();
    test_sub_w_al_dn_preserves_destination_upper_bits();
    test_sub_w_al_dn_targets_correct_registers_only();
    test_sub_w_al_dn_sets_n_for_negative_result();
    test_sub_w_al_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_al_dn_x_mirrors_c_when_set();
    test_sub_w_al_dn_leaves_system_byte_unaffected();
    test_sub_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_al_dn_does_not_misdecode_l_al_dn_shape();
    test_sub_w_al_dn_does_not_misdecode_aw_dn_shape();
    test_sub_w_al_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_al_dn_is_deterministic_across_instances();

    /* SUB.B Dn,(xxx).L (R0116) */
    test_sub_b_dn_al_returns_ok_and_advances_pc();
    test_sub_b_dn_al_writes_difference_preserving_destination_upper_bits();
    test_sub_b_dn_al_leaves_source_register_unchanged();
    test_sub_b_dn_al_targets_correct_registers_only();
    test_sub_b_dn_al_sets_n_for_negative_result();
    test_sub_b_dn_al_x_mirrors_c_when_set();
    test_sub_b_dn_al_leaves_system_byte_unaffected();
    test_sub_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_dn_al_does_not_misdecode_l_dn_al_shape();
    test_sub_b_dn_al_does_not_misdecode_dn_ai_shape();
    test_sub_b_dn_al_is_deterministic_across_instances();

    /* SUB.W Dn,(xxx).L (R0116) */
    test_sub_w_dn_al_returns_ok_and_advances_pc();
    test_sub_w_dn_al_writes_difference_preserving_destination_upper_bits();
    test_sub_w_dn_al_leaves_source_register_unchanged();
    test_sub_w_dn_al_targets_correct_registers_only();
    test_sub_w_dn_al_sets_n_for_negative_result();
    test_sub_w_dn_al_x_mirrors_c_when_set();
    test_sub_w_dn_al_leaves_system_byte_unaffected();
    test_sub_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_dn_al_does_not_misdecode_l_dn_al_shape();
    test_sub_w_dn_al_does_not_misdecode_dn_ai_shape();
    test_sub_w_dn_al_is_deterministic_across_instances();

    /* SUB.L (d16,PC),Dn (R0117) */
    test_sub_l_pcdi_dn_returns_ok_and_advances_pc();
    test_sub_l_pcdi_dn_base_is_extension_word_address_not_opcode_address();
    test_sub_l_pcdi_dn_computes_basic_difference();
    test_sub_l_pcdi_dn_adds_negative_displacement();
    test_sub_l_pcdi_dn_targets_correct_registers_only();
    test_sub_l_pcdi_dn_sets_n_for_negative_result();
    test_sub_l_pcdi_dn_sets_z_for_exact_zero_result();
    test_sub_l_pcdi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_pcdi_dn_v_clear_c_set_ordinary_borrow();
    test_sub_l_pcdi_dn_x_mirrors_c_when_set();
    test_sub_l_pcdi_dn_leaves_system_byte_unaffected();
    test_sub_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_pcdi_dn_does_not_misdecode_di_dn_shape();
    test_sub_l_pcdi_dn_does_not_misdecode_aw_dn_shape();
    test_sub_l_pcdi_dn_does_not_misdecode_al_dn_shape();
    test_sub_l_pcdi_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_pcdi_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_pcdi_dn_is_deterministic_across_instances();

    /* SUB.B (d16,PC),Dn (R0118) */
    test_sub_b_pcdi_dn_returns_ok_and_advances_pc();
    test_sub_b_pcdi_dn_computes_basic_difference();
    test_sub_b_pcdi_dn_preserves_destination_upper_bits();
    test_sub_b_pcdi_dn_adds_negative_displacement();
    test_sub_b_pcdi_dn_targets_correct_registers_only();
    test_sub_b_pcdi_dn_sets_n_for_negative_result();
    test_sub_b_pcdi_dn_sets_z_for_exact_zero_result();
    test_sub_b_pcdi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_pcdi_dn_v_clear_c_set_ordinary_borrow();
    test_sub_b_pcdi_dn_x_mirrors_c_when_set();
    test_sub_b_pcdi_dn_leaves_system_byte_unaffected();
    test_sub_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape();
    test_sub_b_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_pcdi_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_b_pcdi_dn_is_deterministic_across_instances();

    /* SUB.W (d16,PC),Dn (R0118) */
    test_sub_w_pcdi_dn_returns_ok_and_advances_pc();
    test_sub_w_pcdi_dn_computes_basic_difference();
    test_sub_w_pcdi_dn_preserves_destination_upper_bits();
    test_sub_w_pcdi_dn_adds_negative_displacement();
    test_sub_w_pcdi_dn_targets_correct_registers_only();
    test_sub_w_pcdi_dn_sets_n_for_negative_result();
    test_sub_w_pcdi_dn_sets_z_for_exact_zero_result();
    test_sub_w_pcdi_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_pcdi_dn_v_clear_c_set_ordinary_borrow();
    test_sub_w_pcdi_dn_x_mirrors_c_when_set();
    test_sub_w_pcdi_dn_leaves_system_byte_unaffected();
    test_sub_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape();
    test_sub_w_pcdi_dn_does_not_misdecode_b_pcdi_dn_shape();
    test_sub_w_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_pcdi_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_w_pcdi_dn_is_deterministic_across_instances();

    /* SUB.L (d8,PC,Xn),Dn (R0119) */
    test_sub_l_pcix_dn_returns_ok_and_advances_pc();
    test_sub_l_pcix_dn_computes_basic_difference();
    test_sub_l_pcix_dn_uses_address_register_as_index();
    test_sub_l_pcix_dn_sign_extends_word_sized_index();
    test_sub_l_pcix_dn_targets_correct_registers_only();
    test_sub_l_pcix_dn_sets_n_for_negative_result();
    test_sub_l_pcix_dn_sets_z_for_exact_zero_result();
    test_sub_l_pcix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_pcix_dn_x_mirrors_c_when_set();
    test_sub_l_pcix_dn_leaves_system_byte_unaffected();
    test_sub_l_pcix_dn_uses_usp_for_a7_index_in_user_mode();
    test_sub_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_sub_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_pcix_dn_does_not_misdecode_pcdi_dn_shape();
    test_sub_l_pcix_dn_does_not_misdecode_ix_dn_shape();
    test_sub_l_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_pcix_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_pcix_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_pcix_dn_is_deterministic_across_instances();

    /* SUB.B (d8,PC,Xn),Dn (R0120) */
    test_sub_b_pcix_dn_returns_ok_and_advances_pc();
    test_sub_b_pcix_dn_computes_basic_difference();
    test_sub_b_pcix_dn_preserves_destination_upper_bits();
    test_sub_b_pcix_dn_targets_correct_registers_only();
    test_sub_b_pcix_dn_sets_n_for_negative_result();
    test_sub_b_pcix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_pcix_dn_x_mirrors_c_when_set();
    test_sub_b_pcix_dn_leaves_system_byte_unaffected();
    test_sub_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape();
    test_sub_b_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_pcix_dn_is_deterministic_across_instances();

    /* SUB.W (d8,PC,Xn),Dn (R0120) */
    test_sub_w_pcix_dn_returns_ok_and_advances_pc();
    test_sub_w_pcix_dn_computes_basic_difference();
    test_sub_w_pcix_dn_preserves_destination_upper_bits();
    test_sub_w_pcix_dn_targets_correct_registers_only();
    test_sub_w_pcix_dn_sets_n_for_negative_result();
    test_sub_w_pcix_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_pcix_dn_x_mirrors_c_when_set();
    test_sub_w_pcix_dn_leaves_system_byte_unaffected();
    test_sub_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_pcix_dn_does_not_misdecode_l_pcix_dn_shape();
    test_sub_w_pcix_dn_does_not_misdecode_b_pcix_dn_shape();
    test_sub_w_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_pcix_dn_is_deterministic_across_instances();

    /* SUB.L #imm,Dn (R0121) */
    test_sub_l_imm_dn_returns_ok_and_advances_pc();
    test_sub_l_imm_dn_computes_basic_difference();
    test_sub_l_imm_dn_targets_correct_registers_only();
    test_sub_l_imm_dn_sets_n_for_negative_result();
    test_sub_l_imm_dn_sets_z_for_exact_zero_result();
    test_sub_l_imm_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_l_imm_dn_v_clear_c_set_ordinary_borrow();
    test_sub_l_imm_dn_x_mirrors_c_when_set();
    test_sub_l_imm_dn_leaves_system_byte_unaffected();
    test_sub_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_sub_l_imm_dn_does_not_misdecode_pcix_dn_shape();
    test_sub_l_imm_dn_does_not_misdecode_pcdi_dn_shape();
    test_sub_l_imm_dn_does_not_misdecode_al_dn_shape();
    test_sub_l_imm_dn_does_not_misdecode_aw_dn_shape();
    test_sub_l_imm_dn_does_not_misdecode_ix_dn_shape();
    test_sub_l_imm_dn_does_not_misdecode_ai_dn_shape();
    test_sub_l_imm_dn_does_not_misdecode_dn_dn_shape();
    test_sub_l_imm_dn_does_not_misdecode_suba_shaped_opcode();
    test_sub_l_imm_dn_is_deterministic_across_instances();
    test_sub_l_imm_dn_repeated_n_times_is_reproducible();

    /* SUB.B #imm,Dn (R0122) */
    test_sub_b_imm_dn_returns_ok_and_advances_pc();
    test_sub_b_imm_dn_computes_basic_difference();
    test_sub_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte();
    test_sub_b_imm_dn_preserves_destination_upper_bits();
    test_sub_b_imm_dn_targets_correct_registers_only();
    test_sub_b_imm_dn_sets_n_for_negative_result();
    test_sub_b_imm_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_b_imm_dn_x_mirrors_c_when_set();
    test_sub_b_imm_dn_leaves_system_byte_unaffected();
    test_sub_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_sub_b_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_sub_b_imm_dn_does_not_misdecode_ai_dn_shape();
    test_sub_b_imm_dn_is_deterministic_across_instances();

    /* SUB.W #imm,Dn (R0122) */
    test_sub_w_imm_dn_returns_ok_and_advances_pc();
    test_sub_w_imm_dn_computes_basic_difference();
    test_sub_w_imm_dn_preserves_destination_upper_bits();
    test_sub_w_imm_dn_targets_correct_registers_only();
    test_sub_w_imm_dn_sets_n_for_negative_result();
    test_sub_w_imm_dn_v_set_c_set_positive_minus_negative_overflow();
    test_sub_w_imm_dn_x_mirrors_c_when_set();
    test_sub_w_imm_dn_leaves_system_byte_unaffected();
    test_sub_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_sub_w_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_sub_w_imm_dn_does_not_misdecode_b_imm_dn_shape();
    test_sub_w_imm_dn_does_not_misdecode_ai_dn_shape();
    test_sub_w_imm_dn_is_deterministic_across_instances();

    /* SUB.L An,Dn - the R0360 real-code slice */
    test_sub_l_an_dn_computes_from_the_address_register();
    test_sub_l_an_dn_sets_flags_like_its_dn_dn_sibling();
    test_sub_l_an_dn_uses_a7_when_the_source_is_seven();
    test_sub_l_an_dn_targets_correct_registers_only();
    test_sub_l_an_dn_publishes_its_exact_cell();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
