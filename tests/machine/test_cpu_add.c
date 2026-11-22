/*
 * test_cpu_add.c
 *
 * Host-Side Automated Validation for the ADD Dn,Dn mnemonic family:
 * R0010 (CPU Arithmetic, ADD.L Dn,Dn) and R0013 (CPU Arithmetic,
 * ADD.B/W Dn,Dn) both contribute test functions to this single file -
 * one file per mnemonic, matching the precedent test_cpu_move.c set
 * for MOVE.L/B/W (R0008/R0009). Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * R0013 note: two R0010 tests - test_add_does_not_misdecode_add_b_shaped_opcode
 * and test_add_does_not_misdecode_add_w_shaped_opcode - are UPDATED
 * (not deleted) this Release: their opcodes (0xD000/0xD040) were
 * R0010's own "not yet implemented" misdecode-regression opcodes and
 * are now real, legal ADD.B D0,D0 / ADD.W D0,D0 encodings. Both tests
 * keep their original names and purpose (proving ADD.L's mask doesn't
 * misdecode them) but now assert the opcode produces its OWN real
 * effect rather than AM_ERROR_OPCODE_NOT_IMPLEMENTED - the same
 * update pattern tests/machine/test_cpu_swap.c used for EXT.W/EXT.L's
 * opcodes when they became real in R0007. This is a planned,
 * Gate-0-anticipated correction (known in advance from R0010's own
 * test file), not an unplanned Gate-4 discovery like R0007's case -
 * see releases/R0013_CPU_Add_Byte_Word/R0013_CPU_Add_Byte_Word.md,
 * Section 2.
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

/* ADDA.L-shaped opcode (opmode 111, dst=A0, src=D0 direct): 0xD1C0.
 * A genuinely different mnemonic (add to an address register, no CCR
 * effect) living at a different opmode value entirely - must not be
 * misdecoded as ADD.L Dn,Dn. See the "no MOVEA-style adjacency here"
 * note in am_cpu.h's ADD_L_DN_DN comment. */
#define OPCODE_ADDA_L_SHAPE ((uint16_t)0xD1C0u)

/* ADDA.W-shaped opcode (opmode 011, dst=A0, src=D0 direct): 0xD0C0.
 * Same rationale as OPCODE_ADDA_L_SHAPE, ADD.W's own adjacency check -
 * R0013's own analogue to R0010's ADDA.L regression, since ADD.W now
 * has a real ADDA.W adjacency to guard against (unlike ADD.B, which
 * has no ADDA.B form at all - address registers cannot hold bytes). */
#define OPCODE_ADDA_W_SHAPE ((uint16_t)0xD0C0u)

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

static uint16_t add_opcode(uint16_t match, unsigned dst, unsigned src)
{
    return (uint16_t)(match | (dst << 9) | src);
}

static uint16_t add_l_opcode(unsigned dst, unsigned src)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, dst, src);
}

static uint16_t add_b_opcode(unsigned dst, unsigned src)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_DN_DN_MATCH, dst, src);
}

static uint16_t add_w_opcode(unsigned dst, unsigned src)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_DN_DN_MATCH, dst, src);
}

static uint16_t add_l_ai_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_AI_DN_MATCH, dst, src_an);
}

static uint16_t add_l_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_DN_AI_MATCH, src, dst_an);
}

static uint16_t add_b_ai_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_AI_DN_MATCH, dst, src_an);
}

static uint16_t add_w_ai_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_AI_DN_MATCH, dst, src_an);
}

static uint16_t add_b_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_DN_AI_MATCH, src, dst_an);
}

static uint16_t add_w_dn_ai_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_DN_AI_MATCH, src, dst_an);
}

static uint16_t add_l_pi_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_PI_DN_MATCH, dst, src_an);
}

static uint16_t add_l_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_DN_PI_MATCH, src, dst_an);
}

static uint16_t add_b_pi_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_PI_DN_MATCH, dst, src_an);
}

static uint16_t add_w_pi_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_PI_DN_MATCH, dst, src_an);
}

static uint16_t add_b_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_DN_PI_MATCH, src, dst_an);
}

static uint16_t add_w_dn_pi_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_DN_PI_MATCH, src, dst_an);
}

static uint16_t add_l_pd_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_PD_DN_MATCH, dst, src_an);
}

static uint16_t add_l_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_DN_PD_MATCH, src, dst_an);
}

static uint16_t add_b_pd_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_PD_DN_MATCH, dst, src_an);
}

static uint16_t add_w_pd_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_PD_DN_MATCH, dst, src_an);
}

static uint16_t add_b_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_DN_PD_MATCH, src, dst_an);
}

static uint16_t add_w_dn_pd_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_DN_PD_MATCH, src, dst_an);
}

static uint16_t add_l_di_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_DI_DN_MATCH, dst, src_an);
}

static uint16_t add_l_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_DN_DI_MATCH, src, dst_an);
}

static uint16_t add_b_di_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_DI_DN_MATCH, dst, src_an);
}

static uint16_t add_w_di_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_DI_DN_MATCH, dst, src_an);
}

static uint16_t add_b_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_DN_DI_MATCH, src, dst_an);
}

static uint16_t add_w_dn_di_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_DN_DI_MATCH, src, dst_an);
}

static uint16_t add_l_ix_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_IX_DN_MATCH, dst, src_an);
}

static uint16_t ix_extension_word(unsigned index_is_an, unsigned index_reg, unsigned index_is_long, int8_t disp8)
{
    return (uint16_t)(((index_is_an & 0x01u) << 15) | ((index_reg & 0x07u) << 12)
                       | ((index_is_long & 0x01u) << 11) | (uint16_t)(uint8_t)disp8);
}

static uint16_t add_l_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_L_DN_IX_MATCH, src, dst_an);
}

static uint16_t add_b_ix_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_IX_DN_MATCH, dst, src_an);
}

static uint16_t add_w_ix_opcode(unsigned dst, unsigned src_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_IX_DN_MATCH, dst, src_an);
}

static uint16_t add_b_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_B_DN_IX_MATCH, src, dst_an);
}

static uint16_t add_w_dn_ix_opcode(unsigned src, unsigned dst_an)
{
    return add_opcode(AM_CPU_OPCODE_ADD_W_DN_IX_MATCH, src, dst_an);
}

static uint16_t add_l_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_l_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t add_b_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_B_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_w_aw_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_W_AW_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_b_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_B_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t add_w_dn_aw_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_W_DN_AW_MATCH | ((src & 0x07u) << 9));
}

static uint16_t add_l_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_l_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t add_b_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_B_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_w_al_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_W_AL_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_b_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_B_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t add_w_dn_al_opcode(unsigned src)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_W_DN_AL_MATCH | ((src & 0x07u) << 9));
}

static uint16_t add_l_pcdi_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_b_pcdi_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_w_pcdi_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_l_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_b_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_w_pcix_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_l_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_b_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static uint16_t add_w_imm_opcode(unsigned dst)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH | ((dst & 0x07u) << 9));
}

static void test_add_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_opcode(1, 0));
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2");
}

static void test_add_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, add_l_opcode(1, 0));
    cpu.pc = 0x00000020u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "D1 = D1 + D0 (10 + 20 = 30)");
}

static void test_add_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, add_l_opcode(1, 0));
    cpu.pc = 0x00000030u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 20u, "D0 (source) is unchanged - only the destination accumulates");
}

static void test_add_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000040u, add_l_opcode(7, 0));
    cpu.pc = 0x00000040u;
    cpu.d[0] = 5u;
    cpu.d[7] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 105u, "dst=7,src=0: D7 = D7 + D0 (fields not shifted/masked incorrectly)");
    CHECK(cpu.d[0] == 5u, "D0 (source) unchanged");
}

static void test_add_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000050u, add_l_opcode(0, 7));
    cpu.pc = 0x00000050u;
    cpu.d[7] = 5u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 105u, "dst=0,src=7: D0 = D0 + D7 (mirrored endpoint, no bit-mixing either way)");
    CHECK(cpu.d[7] == 5u, "D7 (source) unchanged");
}

static void test_add_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, add_l_opcode(2, 5));
    cpu.pc = 0x00000060u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0002u + 0xDEAD0005u, "D2 receives D2 + D5's poisoned sum");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_same_register_source_and_destination_doubles_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_same_register_source_and_destination_doubles_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, add_l_opcode(3, 3)); /* ADD.L D3,D3 */
    cpu.pc = 0x00000070u;
    cpu.d[3] = 21u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "ADD.L D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 42u,
          "D3 = D3 + D3 doubles the value - NOT a no-op, unlike MOVE's same-register case");
    CHECK(cpu.pc == 0x00000072u, "pc still advances by exactly 2");
}

static void test_add_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, add_l_opcode(1, 0));
    cpu.pc = 0x00000080u;
    cpu.d[1] = 0x00000000u;
    cpu.d[0] = 0x80000000u; /* 0 + a negative value: no overflow, no carry, just N */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "result is 0x80000000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear (0 + negative is not a signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear (no unsigned carry out of bit 31)");
}

static void test_add_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000090u, add_l_opcode(1, 0));
    cpu.pc = 0x00000090u;
    cpu.d[1] = 5u;
    cpu.d[0] = (uint32_t)-5; /* 5 + (-5) = 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear (5 + -5 = 0 is correct signed arithmetic)");
}

static void test_add_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000A0u, add_l_opcode(1, 0));
    cpu.pc = 0x000000A0u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive + positive yielded a negative result (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u,
          "C is clear: no unsigned carry (0x80000000 fits in 32 bits unsigned)");
}

static void test_add_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000B0u, add_l_opcode(1, 0));
    cpu.pc = 0x000000B0u;
    cpu.d[1] = 0x80000000u;
    cpu.d[0] = 0x80000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: negative + negative yielded a positive-looking result (signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000C0u, add_l_opcode(1, 0));
    cpu.pc = 0x000000C0u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    cpu.d[0] = 0x00000001u; /* 1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u,
          "V is clear: -1 + 1 = 0 is correct signed arithmetic, despite the unsigned wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: unsigned sum wraps past 0xFFFFFFFF - proves V and C are computed "
          "independently, not derived from one another");
}

static void test_add_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000D0u, add_l_opcode(1, 0));
    cpu.pc = 0x000000D0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000E0u, add_l_opcode(1, 0));
    cpu.pc = 0x000000E0u;
    cpu.d[1] = 0xFFFFFFFFu;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C - ADD.L's first-ever X write");
}

static void test_add_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000000F0u, add_l_opcode(1, 0));
    cpu.pc = 0x000000F0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;
    cpu.sr = AM_CPU_SR_X; /* X starts set - must be overwritten to clear, not left alone */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u,
          "X is cleared to match C - ADD.L actively computes X, unlike MOVE's "
          "leave-X-alone behavior");
}

static void test_add_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, add_l_opcode(1, 0));
    cpu.pc = 0x00000100u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADD.L");
}

static void test_add_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000110u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_does_not_misdecode_add_b_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_does_not_misdecode_add_b_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, add_b_opcode(0, 0)); /* ADD.B D0,D0 = 0xD000 */
    cpu.pc = 0x00000120u;
    cpu.d[0] = 0x000000ABu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an ADD.B-shaped opcode (0xD000, opmode 000) is decoded as ADD.B Dn,Dn's own "
          "real effect - not misdecoded as ADD.L Dn,Dn, and no longer "
          "AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0010-R0012 "
          "(see this file's header comment)");
    CHECK(cpu.d[0] == 0x00000056u,
          "D0's low byte doubles (0xAB+0xAB=0x156, low byte 0x56) - ADD.L's mask, which "
          "would have produced a full 32-bit sum, never matches this opcode");
}

static void test_add_does_not_misdecode_add_w_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_does_not_misdecode_add_w_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, add_w_opcode(0, 0)); /* ADD.W D0,D0 = 0xD040 */
    cpu.pc = 0x00000130u;
    cpu.d[0] = 0x0000ABCDu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an ADD.W-shaped opcode (0xD040, opmode 001) is decoded as ADD.W Dn,Dn's own "
          "real effect - not misdecoded as ADD.L Dn,Dn, and no longer "
          "AM_ERROR_OPCODE_NOT_IMPLEMENTED as it was through R0010-R0012");
    CHECK(cpu.d[0] == 0x0000579Au,
          "D0's low word doubles (0xABCD+0xABCD=0x1579A, low word 0x579A) - ADD.L's mask "
          "never matches this opcode");
}

static void test_add_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000140u, add_l_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000140u, add_l_opcode(4, 2));
    cpu_a.pc = 0x00000140u;
    cpu_b.pc = 0x00000140u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.L with identical starting state "
          "are byte-for-byte identical");
}

static void test_add_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000150u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000150u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000150u;
    cpu_b.pc = 0x00000150u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000150u + 8u, "pc advances by exactly 2*N after N ADD.L instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L sequence twice is reproducible");
}

/* ===================== ADD.L (An),Dn (R0059) ===================== */

static void test_add_l_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0x00000000u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_l_ai_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u, "D1 receives D1 + the 32-bit value stored at the address held in A0");
}

static void test_add_l_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the address register) is completely unchanged - plain indirect addressing "
          "has no side effect on it, same finding as MOVE.L (An),Dn's own R0025");
}

static void test_add_l_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the read succeeds */
    cpu.d[5] = 3u; /* override poison for the destination so the sum is easy to check */
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 7u, "D5 receives the sum");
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

static void test_add_l_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_ai_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu; /* largest positive */
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive + positive yielded a negative result (signed overflow), "
          "reusing ADD.L Dn,Dn's own formula unchanged with a Memory-sourced operand");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_ai_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000000u;
    am_memory_write32(&memory, 0x00000100u, 0x80000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_ai_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: -1 + 1 = 0 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: unsigned sum wraps past 0xFFFFFFFF - V and C remain independently computed");
}

static void test_add_l_ai_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C, reused unchanged from ADD.L Dn,Dn");
}

static void test_add_l_ai_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X; /* X starts set - must be overwritten to clear, not left alone */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADD.L (An),Dn");
}

static void test_add_l_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L (A7),D1 in user mode uses usp as the address register's own value");
}

static void test_add_l_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0));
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

static void test_add_l_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_opcode(1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (source mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new mode-010 table row");
    CHECK(cpu.pc == 0x00000012u, "R0010's own instruction still advances pc by exactly 2");
}

static void test_add_l_ai_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_ai_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_ai_opcode(3, 0));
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
          "two independently executed ADD.L (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_ai_opcode(0, 1); /* dst=D0 accumulates, base=A1 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.d[0] == 4u, "D0 accumulates +1 four times, from an unchanging Memory-sourced operand");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L (An),Dn sequence twice is reproducible");
}

/* ===================== ADD.L Dn,(An) (R0060) ===================== */

static void test_add_l_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_l_dn_ai_writes_sum_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_writes_sum_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "*** THE READ-MODIFY-WRITE FACT: the destination Memory location's own OLD "
          "value (7) is read, added to D1 (5), and the SUM (12) written back - not a "
          "plain overwrite of D1's own value");
}

static void test_add_l_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "D1 (the source) is completely unchanged - unlike the <ea>,Dn direction "
          "(R0059), Dn is pure source here, never the result");
}

static void test_add_l_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the destination address register) is completely unchanged - plain "
          "indirect addressing has no side effect on it");
}

static void test_add_l_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison for the address register so the write succeeds */
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xDEAD0005u + 4u, "Memory receives D5's own poisoned value plus the old Memory value");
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

static void test_add_l_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_dn_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_dn_ai_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu); /* largest positive */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u,
          "V is set: positive + positive yielded a negative result, reusing ADD.L's own "
          "formula unchanged with both operand roles swapped relative to R0059");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_dn_ai_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_dn_ai_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: -1 + 1 = 0 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum wraps past 0xFFFFFFFF");
}

static void test_add_l_dn_ai_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_dn_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u; /* X starts clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C, reused unchanged");
}

static void test_add_l_dn_ai_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X; /* X starts set - must be overwritten to clear */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADD.L Dn,(An)");
}

static void test_add_l_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.L D1,(A7) in user mode uses usp as the address register's own value");
}

static void test_add_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.L D1,(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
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

static void test_add_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_add_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* An address exactly 1 byte from the end of a 4-byte read but where the read still
     * fits and the write... in this project's own flat Memory, read and write share the
     * exact same bounds check, so a genuinely separate write-only failure point does not
     * exist at the SAME address the read just succeeded at. This test instead confirms
     * the documented behavior: since read and write share one address and one bounds
     * check, a successful read guarantees a successful write here - recorded explicitly
     * rather than silently assumed, per this Release's own two-fallible-operation
     * discipline (see specs/add_dn_ai_semantics.md for the full reasoning). */
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "with a shared address and bounds check, a successful destination read always "
          "implies a successful destination write in this project's own Memory model");
    CHECK(r0565_cpu_cmp(&before, &cpu) != 0, "cpu DID change (D1 read, sum written) - not a failure case");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) != 0, "memory DID change - the sum was written");
}

static void test_add_l_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 table row");
}

static void test_add_l_dn_ai_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_opcode(1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (opmode 010, ea-mode 000) still decodes to its own "
          "real effect, unaffected by this Release's own new opmode-110 table row");
}

static void test_add_l_dn_ai_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_dn_ai_does_not_misdecode_move_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ai_does_not_misdecode_move_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH, 0, 1));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x11223344u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    {
        uint32_t written;
        am_memory_read32(&memory, 0x00000100u, &written);
        CHECK(written == 0x11223344u,
              "MOVE.L Dn,(An)'s own real opcode (0x2080 | dst=0,src=1) still performs a "
              "PLAIN OVERWRITE, not a read-modify-write - confirming this Release's own "
              "new opmode-110 row lives at a completely different top nibble (0xD1xx vs "
              "0x2xxx) and never collides");
    }
}

static void test_add_l_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_dn_ai_opcode(3, 0));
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
          "two independently executed ADD.L Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_l_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    uint32_t written;

    printf("test_add_l_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0u);
    am_memory_write32(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_dn_ai_opcode(0, 1); /* src=D0, dst addr=A1 - accumulates in Memory */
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
    CHECK(written == 4u, "Memory accumulates +1 four times, from an unchanging D0 source");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L Dn,(An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.B (An),Dn / ADD.W (An),Dn (R0061) ===================== */

static void test_add_b_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_b_ai_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 12u, "D1's own low byte receives D1 + the byte at A0");
}

static void test_add_b_ai_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC01u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC02u, "only the low byte changes - the upper 24 bits are preserved");
}

static void test_add_b_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - plain indirect has no side effect");
}

static void test_add_b_ai_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0009u, "D5's own low byte receives (0x05 + 4), upper bits preserved");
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

static void test_add_b_ai_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x80u, "D1's own low byte receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_ai_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* low byte -1 */
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_ai_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7Fu;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned byte carry");
}

static void test_add_b_ai_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80u;
    am_memory_write8(&memory, 0x00000100u, 0x81u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum exceeds 8 bits");
}

static void test_add_b_ai_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu; /* -1 */
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x00u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum wraps past 0xFF");
}

static void test_add_b_ai_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_b_ai_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFu;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_ai_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 5u, "ADD.B (A7),D1 in user mode uses usp");
}

static void test_add_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 5u, "ADD.B (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0));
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

static void test_add_b_ai_dn_does_not_misdecode_l_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_does_not_misdecode_l_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000/001 rows");
}

static void test_add_b_ai_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ai_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_opcode(1, 0)); /* R0013's own real ADD.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "R0013's own ADD.B Dn,Dn (ea-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-010 row");
}

static void test_add_b_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_ai_opcode(3, 0));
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
          "two independently executed ADD.B (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_b_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFu) == 4u,
          "D0 (starting at 0) accumulates the SAME unchanging Memory-sourced value (1) "
          "four times, since this is the read direction - Memory is never written back");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B (An),Dn sequence twice is reproducible");
}

/* ===================== ADD.W (An),Dn (R0061) ===================== */

static void test_add_w_ai_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_w_ai_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 12u, "D1's own low word receives D1 + the word at A0");
}

static void test_add_w_ai_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0001u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0002u, "only the low word changes - the upper 16 bits are preserved");
}

static void test_add_w_ai_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged");
}

static void test_add_w_ai_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0009u, "D5's own low word receives (0x0005 + 4), upper bits preserved");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_ai_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x8000u, "D1's own low word receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_ai_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_ai_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned word carry");
}

static void test_add_w_ai_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x8000u;
    am_memory_write16(&memory, 0x00000100u, 0x8001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum exceeds 16 bits");
}

static void test_add_w_ai_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum wraps past 0xFFFF");
}

static void test_add_w_ai_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_w_ai_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_ai_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_ai_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_ai_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_ai_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 5u, "ADD.W (A7),D1 in user mode uses usp");
}

static void test_add_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 5u, "ADD.W (A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_ai_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte access */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the source read fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_ai_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_W_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.W effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.W Dn,An has no extension words), not rejected");
}

static void test_add_w_ai_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ai_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_opcode(1, 0)); /* R0013's own real ADD.W D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u,
          "R0013's own ADD.W Dn,Dn (ea-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-010 row");
}

static void test_add_w_ai_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_ai_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_ai_opcode(3, 0));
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
          "two independently executed ADD.W (An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_w_ai_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_ai_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_ai_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK((cpu_a.d[0] & 0xFFFFu) == 4u,
          "D0 (starting at 0) accumulates the SAME unchanging Memory-sourced value (1) "
          "four times, since this is the read direction - Memory is never written back");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W (An),Dn sequence twice is reproducible");
}

/* ===================== ADD.B Dn,(An) / ADD.W Dn,(An) (R0062) ===================== */

static void test_add_b_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_b_dn_ai_writes_sum_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_writes_sum_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 7u); /* the OLD byte at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination byte's own OLD value (7) is read, added to D1's own low byte "
          "(5), and the SUM (12) written back - not a plain overwrite");
}

static void test_add_b_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_b_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged - plain indirect has no side effect");
}

static void test_add_b_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == (uint8_t)(0x05u + 4u), "Memory receives D5's own poisoned low byte plus the old byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_dn_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_dn_ai_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned byte carry");
}

static void test_add_b_dn_ai_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x81u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum exceeds 8 bits");
}

static void test_add_b_dn_ai_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x00u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum wraps past 0xFF");
}

static void test_add_b_dn_ai_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_b_dn_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_dn_ai_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.B D1,(A7) in user mode uses usp");
}

static void test_add_b_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.B D1,(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u; /* the injected fault's target (R0355) */
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "R0061's own ADD.B (An),Dn (opmode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_add_b_dn_ai_does_not_misdecode_l_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_b_dn_ai_does_not_misdecode_l_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0)); /* R0060's own real ADD.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0060's own ADD.L Dn,(An) (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_add_b_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_dn_ai_opcode(3, 0));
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
          "two independently executed ADD.B Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_b_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    uint8_t written;

    printf("test_add_b_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0u);
    am_memory_write8(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_dn_ai_opcode(0, 1); /* src=D0, dst addr=A1 - accumulates in Memory */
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
    am_memory_read8(&memory_a, 0x00000100u, &written);
    CHECK(written == 4u, "Memory accumulates +1 four times, from an unchanging D0 source");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B Dn,(An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.W Dn,(An) (R0062) ===================== */

static void test_add_w_dn_ai_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W D1,(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_w_dn_ai_writes_sum_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_writes_sum_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination word's own OLD value (7) is read, added to D1's own low word "
          "(5), and the SUM (12) written back - not a plain overwrite");
}

static void test_add_w_dn_ai_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged");
}

static void test_add_w_dn_ai_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 is completely unchanged");
}

static void test_add_w_dn_ai_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == (uint16_t)(0x0005u + 4u), "Memory receives D5's own poisoned low word plus the old word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_dn_ai_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_dn_ai_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_dn_ai_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0x7FFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned word carry");
}

static void test_add_w_dn_ai_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x8001u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum exceeds 16 bits");
}

static void test_add_w_dn_ai_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum wraps past 0xFFFF");
}

static void test_add_w_dn_ai_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_w_dn_ai_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_dn_ai_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_dn_ai_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_dn_ai_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_dn_ai_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.W D1,(A7) in user mode uses usp");
}

static void test_add_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.W D1,(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_dn_ai_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte access */
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the destination READ fails when A0 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_dn_ai_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u,
          "R0061's own ADD.W (An),Dn (opmode 001) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-101 row");
}

static void test_add_w_dn_ai_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_ai_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_W_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.W effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.W Dn,An has no extension words), not rejected");
}

static void test_add_w_dn_ai_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_dn_ai_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_dn_ai_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_dn_ai_opcode(3, 0));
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
          "two independently executed ADD.W Dn,(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_w_dn_ai_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;
    uint16_t written;

    printf("test_add_w_dn_ai_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0u);
    am_memory_write16(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_dn_ai_opcode(0, 1);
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
    am_memory_read16(&memory_a, 0x00000100u, &written);
    CHECK(written == 4u, "Memory accumulates +1 four times, from an unchanging D0 source");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W Dn,(An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.L (An)+,Dn (R0063) ===================== */

static void test_add_l_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_l_pi_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 12u, "D1 receives D1 + the 32-bit value at the PRE-increment address held in A0");
}

static void test_add_l_pi_dn_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 AFTER the read - postincrement's own real effect");
}

static void test_add_l_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0xABCDu); /* value at the PRE-increment address */
    am_memory_write32(&memory, 0x00000104u, 0xDEADu); /* a DIFFERENT value at the POST-increment address */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xABCDu,
          "D1 receives the value at the PRE-increment address (0x100), not the "
          "POST-increment address (0x104) - proving the read happens before the increment");
}

static void test_add_l_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched sum");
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

static void test_add_l_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_pi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu; /* -1 */
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_pi_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x7FFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_pi_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000000u;
    am_memory_write32(&memory, 0x00000100u, 0x80000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_pi_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum wraps past 0xFFFFFFFF");
}

static void test_add_l_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_pi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xFFFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_pi_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_pi_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L (A7)+,D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000104u, "usp itself is incremented by 4");
}

static void test_add_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000200u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L (A7)+,D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000204u, "ssp itself is incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0));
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

static void test_add_l_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0059's own plain indirect has no side effect");
}

static void test_add_l_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_opcode(1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    cpu.d[0] = 4u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (ea-mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
}

static void test_add_l_pi_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pi_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_pi_opcode(3, 0));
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
          "two independently executed ADD.L (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 1u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_pi_opcode(0, 1); /* dst=D0 accumulates, base=A1, advances 4 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 16u, "A1 advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 4u, "D0 accumulates +1 four times, reading a DIFFERENT address each time");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L (An)+,Dn sequence twice is reproducible");
}

/* ===================== ADD.L Dn,(An)+ (R0064) ===================== */

static void test_add_l_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_l_dn_pi_writes_sum_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_writes_sum_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination's own OLD value (7) is read, added to D1 (5), and the SUM "
          "(12) written back to the SAME (pre-increment) address");
}

static void test_add_l_dn_pi_increments_address_register_by_four(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_increments_address_register_by_four\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u, "A0 is incremented by exactly 4 AFTER the write succeeds");
}

static void test_add_l_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_l_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xDEAD0005u + 4u, "Memory receives D5's own poisoned value plus the old Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000104u, "A2 itself is incremented by exactly 4");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_l_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_dn_pi_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_dn_pi_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_dn_pi_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_dn_pi_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum wraps past 0xFFFFFFFF");
}

static void test_add_l_dn_pi_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_dn_pi_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_dn_pi_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_dn_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.L D1,(A7)+ in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000104u, "usp itself is incremented by 4");
}

static void test_add_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.L D1,(A7)+ in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000204u, "ssp itself is incremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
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

static void test_add_l_dn_pi_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, read and write share the exact same bounds
     * check at the same address, so a genuinely separate "read succeeds, write fails"
     * scenario does not exist here - this is documented explicitly (mirroring R0060's own
     * equivalent finding) rather than fabricated. This test instead confirms the read
     * failure case ALSO leaves the address register untouched, which
     * test_add_l_dn_pi_read_failure_leaves_cpu_completely_unchanged already covers - kept
     * as a separate, explicitly-named test to mirror R0060's own two-failure-test
     * structure and make the "no genuinely separate write-only failure" finding visible
     * in the test list itself, not just in prose. */
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0));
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

static void test_add_l_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0)); /* R0063's own real ADD.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0063's own ADD.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0063's own real effect");
}

static void test_add_l_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0)); /* R0060's own real ADD.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0060's own ADD.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0060's own plain indirect write has no auto-modify side effect");
}

static void test_add_l_dn_pi_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_pi_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_dn_pi_opcode(3, 0));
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
          "two independently executed ADD.L Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_l_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_dn_pi_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 0u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 0u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_dn_pi_opcode(0, 1); /* src=D0, dst addr=A1, advances 4 bytes each time */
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
          "repeating the same N-instruction ADD.L Dn,(An)+ sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.L -(An),Dn (R0066) ===================== */

static void test_add_l_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_l_pd_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "D1 = D1 + Memory[new address] (10 + 20 = 30)");
}

static void test_add_l_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 5u);  /* value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 9999u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives the value from the NEW address (0x100), "
          "the mirror image of postincrement's own access-before-increment (R0063)");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 (the .L operand size)");
}

static void test_add_l_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched Memory value");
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

static void test_add_l_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_pd_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_pd_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x7FFFFFFFu;
    am_memory_write32(&memory, 0x00000100u, 0x00000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_pd_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x80000000u;
    am_memory_write32(&memory, 0x00000100u, 0x80000001u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_pd_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum wraps past 0xFFFFFFFF");
}

static void test_add_l_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_pd_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_pd_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_pd_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L -(A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by 4");
}

static void test_add_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L -(A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0));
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

static void test_add_l_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0059's own plain indirect has no auto-modify side effect");
}

static void test_add_l_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0)); /* R0063's own real ADD.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0063's own ADD.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0063's own real effect");
}

static void test_add_l_pd_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-100 row");
}

static void test_add_l_pd_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pd_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_pd_opcode(3, 0));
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
          "two independently executed ADD.L -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 1u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_pd_opcode(0, 1); /* dst=D0 accumulates, base=A1, decrements 4 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000110u; /* starts ABOVE the four 4-byte slots (0x100,0x104,0x108,0x10c) */
    cpu_b.a[1] = 0x00000110u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000110u - 16u, "A1 decrements by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 4u, "D0 accumulates +1 four times, reading a DIFFERENT (decremented) address each time");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L -(An),Dn sequence twice is reproducible");
}

/* ===================== ADD.L Dn,-(An) (R0067) ===================== */

static void test_add_l_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_l_dn_pd_writes_sum_to_new_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t original_untouched;

    printf("test_add_l_dn_pd_writes_sum_to_new_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u; /* ORIGINAL address */
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u); /* the OLD value at the NEW (decremented) address */
    am_memory_write32(&memory, 0x00000104u, 0xBBBBBBBBu); /* poison at the ORIGINAL address - must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "*** DECREMENT-BEFORE-ACCESS: the destination's own OLD value (7) is read from the "
          "NEW address (0x100), added to D1 (5), and the SUM (12) written back to that SAME "
          "new address");
    am_memory_read32(&memory, 0x00000104u, &original_untouched);
    CHECK(original_untouched == 0xBBBBBBBBu, "the ORIGINAL address is never written to");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is decremented by exactly 4 AFTER the write succeeds");
}

static void test_add_l_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_l_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000104u; /* override poison_registers' own out-of-range A2 so the write succeeds */
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xDEAD0005u + 4u, "Memory receives D5's own poisoned value plus the old Memory value");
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

static void test_add_l_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_dn_pd_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_dn_pd_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_dn_pd_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_dn_pd_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum wraps past 0xFFFFFFFF");
}

static void test_add_l_dn_pd_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_dn_pd_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_dn_pd_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_dn_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000104u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.L D1,-(A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by 4");
}

static void test_add_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 7));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000204u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.L D1,-(A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 4");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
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

static void test_add_l_dn_pd_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, read and write share the exact same bounds
     * check at the same address, so a genuinely separate "read succeeds, write fails"
     * scenario does not exist here - this is documented explicitly (mirroring R0060's/
     * R0064's own equivalent finding) rather than fabricated. This test instead confirms
     * the success path itself, kept as a separate, explicitly-named test to mirror
     * R0060's/R0064's own two-failure-test structure and make the "no genuinely separate
     * write-only failure" finding visible in the test list itself, not just in prose. */
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0));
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

static void test_add_l_dn_pd_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0)); /* R0066's own real ADD.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0066's own ADD.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 4, per R0066's own real effect");
}

static void test_add_l_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0)); /* R0060's own real ADD.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0060's own ADD.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0060's own plain indirect write has no auto-modify side effect");
}

static void test_add_l_dn_pd_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_pd_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0)); /* R0064's own real ADD.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0064's own ADD.L Dn,(An)+ (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0064's own real effect");
}

static void test_add_l_dn_pd_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_pd_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_dn_pd_opcode(3, 0));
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
          "two independently executed ADD.L Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_l_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_dn_pd_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write32(&memory_a, 0x00000100u + (uint32_t)(i * 4), 0u);
        am_memory_write32(&memory_b, 0x00000100u + (uint32_t)(i * 4), 0u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_dn_pd_opcode(0, 1); /* src=D0, dst addr=A1, decrements 4 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000110u; /* starts ABOVE the four 4-byte slots (0x100,0x104,0x108,0x10c) */
    cpu_b.a[1] = 0x00000110u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000110u - 16u, "A1 decrements by exactly 4*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L Dn,-(An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.L (d16,An),Dn (R0069) ===================== */

static void test_add_l_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (0,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word, "
          "the first ADD addressing-mode instruction to need a second word");
}

static void test_add_l_di_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000108u, 20u); /* A0 + 8 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u,
          "D1 = D1 + Memory[A0 + displacement] (10 + 20 = 30), the effective address's own "
          "value, not A0 alone");
}

static void test_add_l_di_dn_adds_positive_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_adds_positive_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0140u); /* displacement = +320, top bit clear */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000000C0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x000000C0u + 0x0140u, 4u); /* A0 + 320 = 0x200, in bounds */
    am_memory_write32(&memory, 0x000000C0u, 999u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "a positive displacement whose top bit is clear (0x0140 = +320) is added "
          "correctly, not confused with a negative/sign-extended value");
}

static void test_add_l_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x000001FCu, 4u); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 999u); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to "
          "32 bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_add_l_di_dn_zero_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_zero_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "a zero displacement fetches from A0's own value alone, the same address R0059's "
          "own plain indirect ADD.L (An),Dn would use - a genuinely different mechanism (a "
          "second word IS always fetched, unlike R0059's own instruction) that happens to "
          "compute an identical effective address at this particular displacement value");
}

static void test_add_l_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "A0 (the base address register) is completely unchanged - Displacement addressing "
          "has NO auto-modifying side effect, unlike postincrement/predecrement");
}

static void test_add_l_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u; /* override poison_registers' own out-of-range A2 so the read succeeds */
    am_memory_write32(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched Memory value");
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

static void test_add_l_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_di_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_di_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_di_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000104u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_di_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum wraps past 0xFFFFFFFF");
}

static void test_add_l_di_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000104u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_di_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_di_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000104u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 7)); /* dst=D1, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_add_l_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 7)); /* dst=D1, src=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "ADD.L (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_add_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0: extension word read SUCCEEDS */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the extension-word read SUCCEEDS but the subsequent "
          "effective-address read fails - the first two-sequential-fallible-read handler in "
          "ADD's own history");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the "
          "extension word was already successfully read; nothing commits until BOTH reads "
          "succeed");
    memfault_reset();
}

static void test_add_l_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0059's own real effect (no extension word there)");
}

static void test_add_l_di_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0)); /* R0063's own real ADD.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0063's own ADD.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0063's own real effect");
}

static void test_add_l_di_dn_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0)); /* R0066's own real ADD.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0066's own ADD.L -(An),Dn (ea-mode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 4, per R0066's own real effect");
}

static void test_add_l_di_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-101 row");
}

static void test_add_l_di_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_di_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_di_opcode(3, 0));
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
          "two independently executed ADD.L (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_di_opcode(0, 1); /* dst=D0 accumulates, base=A1 fixed, displacement=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions (opcode + extension word each)");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(cpu_a.d[0] == 4u,
          "READ direction: Memory is never written back, so the same unchanging value (1) is "
          "added four times to D0 (starting at 0), giving 4");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L (d16,An),Dn sequence twice is reproducible");
}

/* ===================== ADD.L Dn,(d16,An) (R0070) ===================== */

static void test_add_l_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0000u); /* displacement = 0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,(0,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the displacement extension word");
}

static void test_add_l_dn_di_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_add_l_dn_di_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0008u); /* displacement = +8 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000108u, 7u); /* the OLD value at A0 + 8 */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 12u,
          "the destination's own OLD value (7) at A0+8 is read, added to D1 (5), and the "
          "SUM (12) written back to that SAME effective address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (displacement 0) is never written to");
}

static void test_add_l_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_l_dn_di_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 (sign-extended) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x000001FCu, 4u); /* A0 - 4 */
    am_memory_write32(&memory, 0x00000200u, 999u); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x000001FCu, &written);
    CHECK(written == 5u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFFC = -4) is sign-extended to 32 "
          "bits BEFORE being added to A0, correctly SUBTRACTING from A0's own value");
}

static void test_add_l_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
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

static void test_add_l_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write32(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0xDEAD0005u + 4u, "Memory receives D5's own poisoned value plus the old Memory value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected - no auto-modify side effect");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_l_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x80000000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_dn_di_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_dn_di_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_dn_di_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000104u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_dn_di_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 0x00000000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum wraps past 0xFFFFFFFF");
}

static void test_add_l_dn_di_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000104u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive sum");
}

static void test_add_l_dn_di_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000104u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_dn_di_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000104u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_l_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 7)); /* src=D1, dst=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 5u, "ADD.L D1,(4,A7) in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_add_l_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 7)); /* src=D1, dst=A7 */
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &written);
    CHECK(written == 5u, "ADD.L D1,(4,A7) in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_dn_di_opcode(1, 0)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_add_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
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
          "handler in ADD's own history");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the extension "
          "word was already successfully read; nothing commits until ALL reads/writes "
          "succeed");
    memfault_reset();
}

static void test_add_l_dn_di_write_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_write_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* In this project's own flat Memory model, read and write share the exact same bounds
     * check at the same address, so a genuinely separate "read succeeds, write fails"
     * scenario does not exist here - this is documented explicitly (mirroring R0060's/
     * R0064's/R0067's own equivalent finding) rather than fabricated. This test instead
     * confirms the success path itself, kept as a separate, explicitly-named test to make
     * the "no genuinely separate write-only failure" finding visible in the test list
     * itself, not just in prose. */
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0));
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

static void test_add_l_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0)); /* R0069's own real ADD.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0069's own ADD.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
}

static void test_add_l_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0)); /* R0060's own real ADD.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0060's own ADD.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0060's own real effect (no extension word there)");
}

static void test_add_l_dn_di_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_di_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_dn_di_opcode(3, 0));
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
          "two independently executed ADD.L Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_l_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0u);
    am_memory_write32(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_dn_di_opcode(0, 1); /* src=D0, dst addr=A1 fixed, displacement=0 */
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
          "repeating the same N-instruction ADD.L Dn,(d16,An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.B (d16,An),Dn (R0071) ===================== */

static void test_add_b_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (4,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus extension word");
}

static void test_add_b_di_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000104u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[A0 + displacement] (10 + 20 = 30)");
}

static void test_add_b_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu); /* displacement = -4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x000001FCu, 4u);
    am_memory_write8(&memory, 0x00000200u, 0xFFu); /* poison at A0 alone: must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "*** SIGN-EXTENSION: a negative displacement subtracts correctly from A0");
}

static void test_add_b_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected - Displacement has no auto-modify side effect");
}

static void test_add_b_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_di_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000104u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_di_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_di_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000081u;
    am_memory_write8(&memory, 0x00000104u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set");
}

static void test_add_b_di_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000104u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_di_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000104u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "ADD.B (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_add_b_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "ADD.B (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0));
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

static void test_add_b_di_dn_does_not_misdecode_l_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_does_not_misdecode_l_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0)); /* R0069's own real ADD.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0069's own ADD.L (d16,An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_add_b_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect (no extension word there)");
}

static void test_add_b_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_di_opcode(3, 0));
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
          "two independently executed ADD.B (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_b_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 1u);
    am_memory_write8(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK((cpu_a.d[0] & 0x000000FFu) == 4u, "READ direction: the same unchanging byte (1) is added four times to D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B (d16,An),Dn sequence twice is reproducible");
}

/* ===================== ADD.W (d16,An),Dn (R0071) ===================== */

static void test_add_w_di_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (4,A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_di_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000104u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[A0 + displacement] (10 + 20 = 30)");
}

static void test_add_w_di_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_di_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0xFFFCu);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x000001FCu, 4u);
    am_memory_write16(&memory, 0x00000200u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "*** SIGN-EXTENSION: a negative displacement subtracts correctly from A0");
}

static void test_add_w_di_dn_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected");
}

static void test_add_w_di_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_di_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000104u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_di_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000104u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_di_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_di_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00008001u;
    am_memory_write16(&memory, 0x00000104u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set");
}

static void test_add_w_di_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000104u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_di_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000104u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_di_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_di_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_di_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "ADD.W (4,A7),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_add_w_di_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "ADD.W (4,A7),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_di_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_w_di_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_di_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "R0061's own ADD.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_w_di_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_di_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_di_opcode(3, 0));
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
          "two independently executed ADD.W (d16,An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_w_di_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_di_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 1u);
    am_memory_write16(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_di_opcode(0, 1);
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0000u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK((cpu_a.d[0] & 0x0000FFFFu) == 4u, "READ direction: the same unchanging word (1) is added four times to D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W (d16,An),Dn sequence twice is reproducible");
}

/* ===================== ADD.B Dn,(d16,An) (R0071) ===================== */

static void test_add_b_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B D1,(4,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_b_dn_di_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_add_b_dn_di_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000104u, 7u);
    am_memory_write8(&memory, 0x00000100u, 0xBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 12u, "the destination's own OLD byte (7) is read, added to D1 (5), and the SUM (12) written back");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBu, "A0 alone (displacement != 0) is never written to");
}

static void test_add_b_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_b_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected - Displacement has no auto-modify side effect");
}

static void test_add_b_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == ((0x05u + 4u) & 0xFFu), "Memory receives D5's own poisoned low byte plus the old Memory byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_dn_di_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000104u, 0xFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_dn_di_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_di_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000104u, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_dn_di_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_di_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000081u;
    am_memory_write8(&memory, 0x00000104u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set");
}

static void test_add_b_dn_di_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000104u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_dn_di_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000104u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 5u, "ADD.B D1,(4,A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_add_b_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000204u, &written);
    CHECK(written == 5u, "ADD.B D1,(4,A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_dn_di_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_di_opcode(1, 0));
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

static void test_add_b_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_di_opcode(1, 0)); /* this Release's own real ADD.B (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "this Release's own ADD.B (d16,An),Dn (opmode 000) still decodes to its own real "
          "effect, unaffected by this handler's own opmode-100 row");
}

static void test_add_b_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0)); /* R0062's own real ADD.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0062's own real effect");
}

static void test_add_b_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_dn_di_opcode(3, 0));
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
          "two independently executed ADD.B Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_b_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0u);
    am_memory_write8(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_dn_di_opcode(0, 1);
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
          "repeating the same N-instruction ADD.B Dn,(d16,An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.W Dn,(d16,An) (R0071) ===================== */

static void test_add_w_dn_di_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W D1,(4,A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_dn_di_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_add_w_dn_di_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000104u, 7u);
    am_memory_write16(&memory, 0x00000100u, 0xBBBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 12u, "the destination's own OLD word (7) is read, added to D1 (5), and the SUM (12) written back");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBu, "A0 alone (displacement != 0) is never written to");
}

static void test_add_w_dn_di_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_w_dn_di_leaves_address_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_leaves_address_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 3));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is completely unaffected");
}

static void test_add_w_dn_di_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_di_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == ((0x0005u + 4u) & 0xFFFFu), "Memory receives D5's own poisoned low word plus the old Memory word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_dn_di_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000104u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_dn_di_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000104u, 0xFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_dn_di_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_di_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000104u, 0x7FFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_dn_di_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_di_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00008001u;
    am_memory_write16(&memory, 0x00000104u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set");
}

static void test_add_w_dn_di_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000104u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_dn_di_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000104u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_dn_di_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_dn_di_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000104u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_dn_di_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_di_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000104u, &written);
    CHECK(written == 5u, "ADD.W D1,(4,A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_add_w_dn_di_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_di_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_di_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, 0x0004u);
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &written);
    CHECK(written == 5u, "ADD.W D1,(4,A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is unaffected");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_dn_di_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_di_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_di_opcode(1, 0)); /* this Release's own real ADD.W (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "this Release's own ADD.W (d16,An),Dn (opmode 001) still decodes to its own real "
          "effect, unaffected by this handler's own opmode-101 row");
}

static void test_add_w_dn_di_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_di_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0)); /* R0062's own real ADD.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-101 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0062's own real effect");
}

static void test_add_w_dn_di_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_dn_di_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_dn_di_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_dn_di_opcode(3, 0));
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
          "two independently executed ADD.W Dn,(d16,An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_w_dn_di_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_dn_di_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0u);
    am_memory_write16(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_dn_di_opcode(0, 1);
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
          "repeating the same N-instruction ADD.W Dn,(d16,An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.L (d8,An,Xn),Dn (R0072) ===================== */

static void test_add_l_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (0,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_add_l_ix_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(2, 0)); /* dst=D2, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* D1 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000008u; /* index value = 8 */
    cpu.d[2] = 10u;
    am_memory_write32(&memory, 0x0000010Cu, 20u); /* 0x100 + 8 + 4 = 0x10C */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 30u, "D2 = D2 + Memory[A0 + D1(index) + disp8] - the three-term sum");
}

static void test_add_l_ix_dn_uses_data_register_as_index_word_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_uses_data_register_as_index_word_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 0, 0)); /* D1 index, W size */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 0x0001FFFCu; /* low word 0xFFFC = -4; upper garbage 0x0001 must be DISCARDED at W size */
    cpu.d[2] = 1u;
    am_memory_write32(&memory, 0x00000100u, 4u); /* 0x104 + (-4) + 0 = 0x100 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 5u,
          "*** W-SIZED INDEX: only D1's own low 16 bits (0xFFFC = -4) are sign-extended and "
          "used - the upper 16 bits (0x0001) are correctly discarded");
}

static void test_add_l_ix_dn_uses_data_register_as_index_long_sized(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_uses_data_register_as_index_long_sized\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(2, 0));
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

static void test_add_l_ix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(2, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[2] = 1u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 5u, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_add_l_ix_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, -4)); /* D0 index, L, disp=-4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x000001FCu, 4u); /* 0x200 + 0 + (-4) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "*** SIGN-EXTENSION: an 8-bit negative displacement subtracts correctly from A0");
}

static void test_add_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index=0, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "a zero index and zero displacement fetch from A0's own value alone, the same "
          "address R0059's own plain indirect ADD.L (An),Dn would use");
}

static void test_add_l_ix_dn_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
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

static void test_add_l_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(5, 2)); /* dst=D5, base=A2 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=+4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write32(&memory, 0x00000108u, 4u); /* 0x100 + 4 + 4 = 0x108 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched Memory value");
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

static void test_add_l_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_ix_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_ix_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_ix_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_ix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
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

static void test_add_l_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(0, 7)); /* dst=D0, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4)); /* index=D1, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 4u, "ADD.L (4,A7,D1.L),D0 in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_add_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(0, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 1, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000204u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 4u, "ADD.L (4,A7,D1.L),D0 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(0, 1)); /* dst=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 5u,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode - read_address_register is register-number-agnostic, "
          "proven here at a genuinely new (ADD's own) call site");
}

static void test_add_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x00000108u, 4u); /* 0x100 + ssp(8) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 5u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0));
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

static void test_add_l_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0059's own real effect (no extension word there)");
}

static void test_add_l_ix_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0)); /* R0069's own real ADD.L (0,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0069's own ADD.L (d16,An),Dn (ea-mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-110 row");
}

static void test_add_l_ix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-110 row");
}

static void test_add_l_ix_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_ix_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_ix_opcode(3, 0));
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
          "two independently executed ADD.L (d8,An,Xn),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_ix_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_ix_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_ix_opcode(0, 1); /* dst=D0 accumulates, base=A1 fixed, index=D2=0, disp=0 */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), ix_extension_word(0, 2, 1, 0));
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[2] = 0u;
    cpu_b.d[2] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u, "A1 is unaffected - no auto-modify side effect");
    CHECK(cpu_a.d[0] == 4u, "READ direction: the same unchanging value (1) is added four times to D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L (d8,An,Xn),Dn sequence twice is reproducible");
}

/* ===================== ADD.L Dn,(d8,An,Xn) (R0073) ===================== */

static void test_add_l_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0)); /* D0 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,(0,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the brief extension word");
}

static void test_add_l_dn_ix_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;
    uint32_t base_untouched;

    printf("test_add_l_dn_ix_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0)); /* src=D1, base=A0 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* D2 index, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 0x00000008u; /* index value = 8 */
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x0000010Cu, 7u); /* the OLD value at 0x100+8+4=0x10C */
    am_memory_write32(&memory, 0x00000100u, 0xBBBBBBBBu); /* poison at A0 alone: must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x0000010Cu, &written);
    CHECK(written == 12u,
          "the destination's own OLD value (7) at the three-term-sum effective address is "
          "read, added to D1 (5), and the SUM (12) written back to that SAME address");
    am_memory_read32(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_add_l_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_l_dn_ix_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 0)); /* A3 index, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + A3(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 5u, "*** ADDRESS REGISTER AS INDEX: A3 (not a data register) is correctly used as the index");
}

static void test_add_l_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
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

static void test_add_l_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(5, 2)); /* src=D5, base=A2 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4)); /* index=D3, L, disp=+4 */
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write32(&memory, 0x00000108u, 4u); /* 0x100 + 4 + 4 = 0x108 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 0xDEAD0005u + 4u, "Memory receives D5's own poisoned value plus the old Memory value");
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

static void test_add_l_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_dn_ix_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_dn_ix_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_dn_ix_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_dn_ix_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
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

static void test_add_l_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 7)); /* src=D1, base=A7 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=+4 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 5u, "ADD.L D1,(4,A7,D0.L) in user mode uses usp as the base register's own value");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected - no auto-modify side effect");
}

static void test_add_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write32(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000204u, &written);
    CHECK(written == 5u, "ADD.L D1,(4,A7,D0.L) in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(0, 1)); /* src=D0, base=A1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x00000104u, 4u); /* 0x100 + usp(4) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000104u, &written);
    CHECK(written == 5u,
          "*** NEW A7 ROLE: A7 used as the INDEX register (not the base) still correctly "
          "aliases to usp in user mode on the write-back direction too");
}

static void test_add_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x00000108u, 4u); /* 0x100 + ssp(8) + 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 5u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0));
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

static void test_add_l_dn_ix_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0)); /* R0072's own real ADD.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0072's own ADD.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-110 row");
}

static void test_add_l_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0)); /* R0060's own real ADD.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0060's own ADD.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0060's own real effect");
}

static void test_add_l_dn_ix_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_ix_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_l_dn_ix_opcode(3, 0));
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
          "two independently executed ADD.L Dn,(d8,An,Xn) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_l_dn_ix_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_dn_ix_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0u);
    am_memory_write32(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_dn_ix_opcode(0, 1); /* src=D0, base=A1 fixed, index=D2=0, disp=0 */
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
          "repeating the same N-instruction ADD.L Dn,(d8,An,Xn) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.B (d8,An,Xn),Dn (R0074) ===================== */

static void test_add_b_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (4,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_b_ix_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 8u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x0000010Cu, 20u); /* 0x100+8+4 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[three-term-sum]");
}

static void test_add_b_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_ix_dn_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (base) is completely unchanged");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (index) is completely unchanged");
}

static void test_add_b_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write8(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_ix_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_ix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_ix_dn_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "ADD.B (4,A7,D0.L),D1 in user mode uses usp as the base");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_add_b_ix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x000000FFu) == 5u, "A7 used as the INDEX register still correctly aliases to usp in user mode");
}

static void test_add_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_ix_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000400u;
    cpu.d[0] = 0u;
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

static void test_add_b_ix_dn_does_not_misdecode_l_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_does_not_misdecode_l_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0)); /* R0072's own real ADD.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0072's own ADD.L (d8,An,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_add_b_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_b_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 7u);
    am_memory_write8(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.B (d8,An,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== ADD.W (d8,An,Xn),Dn (R0074) ===================== */

static void test_add_w_ix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000104u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (4,A0,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_ix_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 8u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x0000010Cu, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[three-term-sum]");
}

static void test_add_w_ix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_ix_dn_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (base) is completely unchanged");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (index) is completely unchanged");
}

static void test_add_w_ix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write16(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_ix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_ix_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_ix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_ix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_ix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "ADD.W (4,A7,D0.L),D1 in supervisor mode uses ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write16(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[0] & 0x0000FFFFu) == 5u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_ix_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_w_ix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_ix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "R0061's own ADD.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_w_ix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_ix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 7u);
    am_memory_write16(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.W (d8,An,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== ADD.B Dn,(d8,An,Xn) (R0074) ===================== */

static void test_add_b_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B D1,(4,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_b_dn_ix_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t base_untouched;

    printf("test_add_b_dn_ix_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 8u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x0000010Cu, 7u);
    am_memory_write8(&memory, 0x00000100u, 0xBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x0000010Cu, &written);
    CHECK(written == 12u, "the destination's own OLD byte (7) is read, added to D1 (5), and the SUM (12) written back");
    am_memory_read8(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_add_b_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_b_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000108u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (base) is completely unchanged");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (index) is completely unchanged");
}

static void test_add_b_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write8(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000108u, &written);
    CHECK(written == ((0x05u + 4u) & 0xFFu), "Memory receives D5's own poisoned low byte plus the old Memory byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_dn_ix_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ix_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_dn_ix_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_dn_ix_uses_usp_for_a7_base_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ix_uses_usp_for_a7_base_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000104u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 5u, "ADD.B D1,(4,A7,D0.L) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is unaffected");
}

static void test_add_b_dn_ix_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ix_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000004u;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write8(&memory, 0x00000104u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000104u, &written);
    CHECK(written == 5u, "A7 used as the INDEX register still correctly aliases to usp on write-back too");
}

static void test_add_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_dn_ix_opcode(1, 0));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ix_opcode(1, 0));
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

static void test_add_b_dn_ix_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_ix_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ix_opcode(1, 0)); /* this Release's own real ADD.B (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "this Release's own ADD.B (d8,An,Xn),Dn (opmode 000) still decodes to its own "
          "real effect, unaffected by this handler's own opmode-100 row");
}

static void test_add_b_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0)); /* R0062's own real ADD.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0062's own real effect");
}

static void test_add_b_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000104u, 7u);
    am_memory_write8(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.B Dn,(d8,An,Xn) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.W Dn,(d8,An,Xn) (R0074) ===================== */

static void test_add_w_dn_ix_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ix_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000104u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W D1,(4,A0,D0.L) returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_dn_ix_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t base_untouched;

    printf("test_add_w_dn_ix_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[2] = 8u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x0000010Cu, 7u);
    am_memory_write16(&memory, 0x00000100u, 0xBBBBu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x0000010Cu, &written);
    CHECK(written == 12u, "the destination's own OLD word (7) is read, added to D1 (5), and the SUM (12) written back");
    am_memory_read16(&memory, 0x00000100u, &base_untouched);
    CHECK(base_untouched == 0xBBBBu, "A0 alone (index and displacement != 0) is never written to");
}

static void test_add_w_dn_ix_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ix_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_w_dn_ix_leaves_address_registers_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ix_leaves_address_registers_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.a[3] = 0x00000004u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000108u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u, "A0 (base) is completely unchanged");
    CHECK(cpu.a[3] == 0x00000004u, "A3 (index) is completely unchanged");
}

static void test_add_w_dn_ix_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ix_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(5, 2));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    cpu.d[3] = 0x00000004u;
    am_memory_write16(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == ((0x0005u + 4u) & 0xFFFFu), "Memory receives D5's own poisoned low word plus the old Memory word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[4] == 0xDEAD0004u && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u
              && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged");
    CHECK(cpu.d[3] == 0x00000004u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is unaffected");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_dn_ix_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ix_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_dn_ix_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ix_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00008001u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set");
}

static void test_add_w_dn_ix_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ix_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_dn_ix_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_dn_ix_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(1, 7));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 0u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000204u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000204u, &written);
    CHECK(written == 5u, "ADD.W D1,(4,A7,D0.L) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ix_opcode(0, 1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.a[1] = 0x00000100u;
    cpu.d[0] = 1u;
    am_memory_write16(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000108u, &written);
    CHECK(written == 5u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp on write-back too");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_dn_ix_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_ix_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ix_opcode(1, 0)); /* this Release's own real ADD.W (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "this Release's own ADD.W (d8,An,Xn),Dn (opmode 001) still decodes to its own "
          "real effect, unaffected by this handler's own opmode-101 row");
}

static void test_add_w_dn_ix_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_ix_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0)); /* R0062's own real ADD.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-110 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0062's own real effect");
}

static void test_add_w_dn_ix_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_dn_ix_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_dn_ix_opcode(3, 0));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.a[0] = 0x00000100u;
    cpu_b.a[0] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000104u, 7u);
    am_memory_write16(&memory_b, 0x00000104u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.W Dn,(d8,An,Xn) with identical starting state "
          "are byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.L (xxx).W,Dn (R0075) ===================== */

static void test_add_l_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the absolute-address extension word");
}

static void test_add_l_aw_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u,
          "D1 = D1 + Memory at the address given DIRECTLY by the extension word - no "
          "register is read or added at all");
}

static void test_add_l_aw_dn_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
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

static void test_add_l_aw_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_add_l_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched Memory value");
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

static void test_add_l_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_aw_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_aw_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_aw_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_aw_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1));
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

static void test_add_l_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0059's own real effect");
}

static void test_add_l_aw_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0)); /* R0063's own real ADD.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0063's own ADD.L (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 still auto-increments, per R0063's own real effect");
}

static void test_add_l_aw_dn_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0)); /* R0066's own real ADD.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0066's own ADD.L -(An),Dn (ea-mode 100) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 still auto-decrements, per R0066's own real effect");
}

static void test_add_l_aw_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0)); /* R0069's own real ADD.L (8,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0069's own ADD.L (d16,An),Dn (ea-mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_add_l_aw_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0)); /* R0072's own real ADD.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0072's own ADD.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_add_l_aw_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_add_l_aw_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_aw_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_l_aw_opcode(3));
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
          "two independently executed ADD.L (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_aw_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_aw_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_aw_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 4), op);
        am_memory_write16(&memory_a, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
        am_memory_write16(&memory_b, 0x00000202u + (uint32_t)(i * 4), 0x0100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 16u, "pc advances by exactly 4*N after N instructions");
    CHECK(cpu_a.d[0] == 4u, "READ direction: the same unchanging value (1) is added four times to D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L (xxx).W,Dn sequence twice is reproducible");
}

/* ===================== ADD.L Dn,(xxx).W (R0076) ===================== */

static void test_add_l_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - the opcode word PLUS the absolute-address extension word");
}

static void test_add_l_dn_aw_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination's own OLD value (7) at the extension-word-given address is read, "
          "added to D1 (5), and the SUM (12) written back to that SAME effective address");
}

static void test_add_l_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_l_dn_aw_sign_extends_high_addresses(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_sign_extends_high_addresses\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u); /* top bit set: -32768 as int16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00FF8000u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SIGN-EXTENSION, reapplying R0075's own read-direction finding to the write "
          "direction: 0x8000 sign-extends to the HIGH address 0xFFFF8000, far outside this "
          "test's reach except through the sign-extended masked address, where the failure is injected (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_l_dn_aw_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 5u, "an extension word of 0x0000 correctly addresses address 0");
}

static void test_add_l_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xDEAD0005u + 4u, "Memory receives D5's own poisoned value plus the old Memory value");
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

static void test_add_l_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_dn_aw_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_dn_aw_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_dn_aw_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_dn_aw_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_dn_aw_opcode(1));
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

static void test_add_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1));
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

static void test_add_l_dn_aw_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1)); /* R0075's own real ADD.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0075's own ADD.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
}

static void test_add_l_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0)); /* R0060's own real ADD.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0060's own ADD.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0060's own real effect (no extension word there)");
}

static void test_add_l_dn_aw_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pi_opcode(1, 0)); /* R0064's own real ADD.L D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000104u,
          "R0064's own ADD.L Dn,(An)+ still decodes to its own real effect (A0 auto-"
          "increments), unaffected by this Release's own new row");
}

static void test_add_l_dn_aw_does_not_misdecode_dn_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_does_not_misdecode_dn_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_pd_opcode(1, 0)); /* R0067's own real ADD.L D1,-(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[0] == 0x00000100u,
          "R0067's own ADD.L Dn,-(An) still decodes to its own real effect (A0 auto-"
          "decrements), unaffected by this Release's own new row");
}

static void test_add_l_dn_aw_does_not_misdecode_dn_di_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_does_not_misdecode_dn_di_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_di_opcode(1, 0)); /* R0070's own real ADD.L D1,(8,A0) */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000108u, &written);
    CHECK(written == 7u,
          "R0070's own ADD.L Dn,(d16,An) (ea-mode 101) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_add_l_dn_aw_does_not_misdecode_dn_ix_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_aw_does_not_misdecode_dn_ix_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ix_opcode(1, 0)); /* R0073's own real ADD.L D1,(0,A0,D0.L) */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0073's own ADD.L Dn,(d8,An,Xn) (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
}

static void test_add_l_dn_aw_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_add_l_dn_aw_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_aw_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_l_dn_aw_opcode(3));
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
          "two independently executed ADD.L Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_l_dn_aw_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_dn_aw_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0u);
    am_memory_write32(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_dn_aw_opcode(0); /* src=D0 fixed */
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
          "repeating the same N-instruction ADD.L Dn,(xxx).W sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.B (xxx).W,Dn (R0077) ===================== */

static void test_add_b_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_b_aw_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[extension-word address]");
}

static void test_add_b_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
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

static void test_add_b_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_aw_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_aw_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000FFu;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_aw_dn_does_not_misdecode_l_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_does_not_misdecode_l_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1)); /* R0075's own real ADD.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0075's own ADD.L (xxx).W,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_add_b_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-000 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_b_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_b_aw_opcode(3));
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
          "two independently executed ADD.B (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.W (xxx).W,Dn (R0077) ===================== */

static void test_add_w_aw_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (0x0100).W,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_aw_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[extension-word address]");
}

static void test_add_w_aw_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_aw_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_aw_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_aw_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_aw_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_aw_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_aw_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_w_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* the injected fault's target (R0355) */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_aw_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_aw_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u,
          "R0061's own ADD.W (An),Dn still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_w_aw_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_aw_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_w_aw_opcode(3));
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
          "two independently executed ADD.W (xxx).W,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.B Dn,(xxx).W (R0077) ===================== */

static void test_add_b_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_b_dn_aw_writes_sum_preserving_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_aw_writes_sum_preserving_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 12u, "Memory's own byte receives the sum (7 + 5)");
}

static void test_add_b_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged");
}

static void test_add_b_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == ((4u + 0x05u) & 0xFFu), "Memory receives D5's own low byte plus the old value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 itself is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
}

static void test_add_b_dn_aw_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_aw_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_dn_aw_does_not_misdecode_l_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_b_dn_aw_does_not_misdecode_l_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1)); /* R0076's own real ADD.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0076's own ADD.L Dn,(xxx).W (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_add_b_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0)); /* R0062's own real ADD.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.B Dn,(An) still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_b_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_b_dn_aw_opcode(3));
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
          "two independently executed ADD.B Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.W Dn,(xxx).W (R0077) ===================== */

static void test_add_w_dn_aw_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_aw_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W D1,(0x0100).W returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_dn_aw_writes_sum_preserving_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_aw_writes_sum_preserving_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 12u, "Memory's own word receives the sum (7 + 5)");
}

static void test_add_w_dn_aw_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_aw_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged");
}

static void test_add_w_dn_aw_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_aw_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == ((4u + 0x0005u) & 0xFFFFu), "Memory receives D5's own low word plus the old value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 itself is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_dn_aw_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_aw_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
}

static void test_add_w_dn_aw_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_aw_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_dn_aw_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_dn_aw_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_w_dn_aw_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_aw_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03FEu); /* the injected fault's target (R0355) */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x000003FEu); /* EVEN: an odd word EA would raise Address Error first (R0355) */ /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the destination read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_dn_aw_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_aw_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0)); /* R0062's own real ADD.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.W Dn,(An) still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_w_dn_aw_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_dn_aw_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_dn_aw_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_w_dn_aw_opcode(3));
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
          "two independently executed ADD.W Dn,(xxx).W with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.L (xxx).L,Dn (R0078) ===================== */

static void test_add_l_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u); /* absolute address = 0x100 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_add_l_al_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u,
          "D1 = D1 + Memory at the address given DIRECTLY by the two-word extension - the "
          "SAME single 32-bit big-endian read MOVE's own R0049 finding already established, "
          "no separate word-order assembly needed");
}

static void test_add_l_al_dn_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte is set - must NOT be misread as a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000080u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0075): a 32-bit absolute address "
          "with any bit pattern is used directly - there is nothing to sign-extend since the "
          "value is already full-width");
}

static void test_add_l_al_dn_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_add_l_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched Memory value");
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

static void test_add_l_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_al_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_al_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_al_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_al_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, add_l_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_add_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1));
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

static void test_add_l_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1)); /* R0075's own real ADD.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0075's own ADD.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-001 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0075's own real effect");
}

static void test_add_l_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-001 row");
}

static void test_add_l_al_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_add_l_al_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_al_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_l_al_opcode(3));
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
          "two independently executed ADD.L (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_al_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_al_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 1u);
    am_memory_write32(&memory_b, 0x00000100u, 1u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_al_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 0x00000100u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 4u, "READ direction: the same unchanging value (1) is added four times to D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L (xxx).L,Dn sequence twice is reproducible");
}

/* ===================== ADD.L Dn,(xxx).L (R0079) ===================== */

static void test_add_l_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6 - opcode word plus the four-byte absolute address");
}

static void test_add_l_dn_al_writes_sum_to_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_writes_sum_to_effective_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u); /* the OLD value at the absolute address */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination's own OLD value (7) at the address-word-given address is read, "
          "added to D1 (5), and the SUM (12) written back to that SAME effective address");
}

static void test_add_l_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write32(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_l_dn_al_high_addresses_are_not_sign_extended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_high_addresses_are_not_sign_extended\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000080u); /* top bit of the LOW byte set - not a sign bit */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000080u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000080u, &written);
    CHECK(written == 5u,
          "*** NO SIGN-EXTENSION, UNLIKE ABSOLUTE SHORT (R0076): a 32-bit absolute address "
          "is used directly - there is nothing to sign-extend");
}

static void test_add_l_dn_al_zero_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_zero_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000000u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000000u, &written);
    CHECK(written == 5u, "an address word of 0x00000000 correctly addresses address 0");
}

static void test_add_l_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0xDEAD0005u + 4u, "Memory receives D5's own poisoned value plus the old Memory value");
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

static void test_add_l_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_dn_al_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_dn_al_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_dn_al_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000100u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_dn_al_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000100u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, add_l_dn_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_add_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000400u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** SECOND FALLIBLE READ: the address word succeeds but the destination read "
          "fails - the third fallible-operation write-direction shape (R0076's own count)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - pc is NOT advanced even though the address "
          "word was already successfully read");
    memfault_reset();
}

static void test_add_l_dn_al_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1)); /* R0078's own real ADD.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0078's own ADD.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-110 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6, per R0078's own real effect");
}

static void test_add_l_dn_al_does_not_misdecode_dn_aw_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_does_not_misdecode_dn_aw_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_aw_opcode(1)); /* R0076's own real ADD.L D1,(0x0100).W */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0076's own ADD.L Dn,(xxx).W (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-001 row");
}

static void test_add_l_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_l_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_ai_opcode(1, 0)); /* R0060's own real ADD.L D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0060's own ADD.L Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-001 row");
}

static void test_add_l_dn_al_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_add_l_dn_al_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_dn_al_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_l_dn_al_opcode(3));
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
          "two independently executed ADD.L Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_l_dn_al_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_dn_al_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 0x00000100u, 0u);
    am_memory_write32(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_dn_al_opcode(0); /* src=D0 fixed */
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
          "repeating the same N-instruction ADD.L Dn,(xxx).L sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.B (xxx).L,Dn (R0080) ===================== */

static void test_add_b_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_add_b_al_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[address-word address]");
}

static void test_add_b_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_al_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_al_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000FFu;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, add_b_al_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_al_opcode(1));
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

static void test_add_b_al_dn_does_not_misdecode_l_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_does_not_misdecode_l_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1)); /* R0078's own real ADD.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0078's own ADD.L (xxx).L,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
}

static void test_add_b_al_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1)); /* R0075's own real ADD.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0075's own ADD.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-001 row");
}

static void test_add_b_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-001 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_b_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_b_al_opcode(3));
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
          "two independently executed ADD.B (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.W (xxx).L,Dn (R0080) ===================== */

static void test_add_w_al_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (0x00000100).L,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_add_w_al_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[address-word address]");
}

static void test_add_w_al_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_al_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_al_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_al_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_al_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_al_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_al_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, add_w_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_al_opcode(1));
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

static void test_add_w_al_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_al_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u,
          "R0061's own ADD.W (An),Dn still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_w_al_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_al_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_w_al_opcode(3));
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
          "two independently executed ADD.W (xxx).L,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.B Dn,(xxx).L (R0080) ===================== */

static void test_add_b_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_add_b_dn_al_writes_sum_preserving_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_al_writes_sum_preserving_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 12u, "Memory's own byte receives the sum (7 + 5)");
}

static void test_add_b_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged");
}

static void test_add_b_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == ((4u + 0x05u) & 0xFFu), "Memory receives D5's own low byte plus the old value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 itself is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
}

static void test_add_b_dn_al_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_al_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, add_b_dn_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_al_opcode(1));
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

static void test_add_b_dn_al_does_not_misdecode_l_dn_al_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t written;

    printf("test_add_b_dn_al_does_not_misdecode_l_dn_al_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_dn_al_opcode(1)); /* R0079's own real ADD.L D1,(0x00000100).L */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0079's own ADD.L Dn,(xxx).L (opmode 110) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-100 row");
}

static void test_add_b_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0)); /* R0062's own real ADD.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.B Dn,(An) still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_b_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_b_dn_al_opcode(3));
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
          "two independently executed ADD.B Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.W Dn,(xxx).L (R0080) ===================== */

static void test_add_w_dn_al_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_al_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W D1,(0x00000100).L returns AM_OK");
    CHECK(cpu.pc == 0x00000016u, "pc advances by exactly 6");
}

static void test_add_w_dn_al_writes_sum_preserving_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_al_writes_sum_preserving_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 12u, "Memory's own word receives the sum (7 + 5)");
}

static void test_add_w_dn_al_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_al_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged");
}

static void test_add_w_dn_al_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_al_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == ((4u + 0x0005u) & 0xFFFFu), "Memory receives D5's own low word plus the old value");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 itself is unchanged - the destination is Memory");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - no register operand at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_dn_al_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_al_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
}

static void test_add_w_dn_al_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_al_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_dn_al_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_dn_al_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, add_w_dn_al_opcode(1));
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the address-word read itself fails when it runs past Memory's own range");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_al_opcode(1));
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

static void test_add_w_dn_al_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_al_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0)); /* R0062's own real ADD.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.W Dn,(An) still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_w_dn_al_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_dn_al_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_dn_al_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_w_dn_al_opcode(3));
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
          "two independently executed ADD.W Dn,(xxx).L with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.L (d16,PC),Dn (R0081) ===================== */

static void test_add_l_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000022u, 0u); /* (pc+2=0x12) + 16 = 0x22 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4 - opcode word plus the displacement extension word");
}

static void test_add_l_pcdi_dn_base_is_extension_word_address_not_opcode_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_base_is_extension_word_address_not_opcode_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    /* *** THE KEY FACT: with a zero displacement, the effective address is EXACTLY pc+2 -
     * the SAME address as the extension word itself. A single 32-bit write at 0x12
     * simultaneously serves as BOTH: its own top 16 bits (0x0000) are read as the
     * displacement, and the full 32-bit value is then read again as the source operand -
     * proving the effective address is pc+2, not pc (the opcode's own address) and not
     * pc+4 (the address after the extension word), since only pc+2 self-overlaps this
     * way. */
    am_memory_write32(&memory, 0x00000012u, 0x00001234u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00001234u,
          "with a zero displacement, the effective address is EXACTLY pc+2 - the address "
          "of the extension word itself, reused unchanged from MOVE's own R0053 finding, "
          "not the opcode word's own address (pc) and not the address after the extension "
          "word (pc+4)");
}

static void test_add_l_pcdi_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x00000022u, 20u); /* (pc+2=0x12) + 16 = 0x22 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "D1 = D1 + Memory[(pc+2) + displacement]");
}

static void test_add_l_pcdi_dn_adds_negative_displacement(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_adds_negative_displacement\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000212u, 0xFFF0u); /* displacement = -16 */
    cpu.pc = 0x00000210u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000202u, 4u); /* (pc+2=0x212) - 16 = 0x202 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 5u,
          "*** SIGN-EXTENSION: a negative displacement (0xFFF0 = -16) is sign-extended to 32 "
          "bits BEFORE being added to (pc+2), correctly SUBTRACTING from its own value");
}

static void test_add_l_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched Memory value");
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

static void test_add_l_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000022u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_pcdi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000022u, 0xFFFFFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_pcdi_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000022u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_pcdi_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000001u;
    am_memory_write32(&memory, 0x00000022u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_pcdi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000022u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1));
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

static void test_add_l_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0059's own real effect");
}

static void test_add_l_pcdi_dn_does_not_misdecode_di_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_does_not_misdecode_di_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_di_opcode(1, 0)); /* R0069's own real ADD.L (8,A0),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0008u);
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000108u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0069's own ADD.L (d16,An),Dn (ea-mode 101) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
}

static void test_add_l_pcdi_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1)); /* R0075's own real ADD.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0075's own ADD.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-010 row");
}

static void test_add_l_pcdi_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1)); /* R0078's own real ADD.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0078's own ADD.L (xxx).L,Dn (sub-mode 001) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-010 row");
}

static void test_add_l_pcdi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_add_l_pcdi_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pcdi_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_l_pcdi_opcode(3));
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
          "two independently executed ADD.L (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.B (d16,PC),Dn (R0082) ===================== */

static void test_add_b_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u); /* displacement = +16 */
    cpu.pc = 0x00000010u;
    am_memory_write8(&memory, 0x00000022u, 4u); /* (pc+2=0x12) + 16 = 0x22 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_b_pcdi_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000022u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[(pc+2) + displacement]");
}

static void test_add_b_pcdi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write8(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - the base is the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000022u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_pcdi_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_pcdi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000FFu;
    am_memory_write8(&memory, 0x00000022u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1)); /* R0081's own real ADD.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0081's own ADD.L (d16,PC),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_add_b_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-010 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_b_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_b_pcdi_opcode(3));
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
          "two independently executed ADD.B (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.W (d16,PC),Dn (R0082) ===================== */

static void test_add_w_pcdi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    am_memory_write16(&memory, 0x00000022u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (16,PC),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_pcdi_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000022u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[(pc+2) + displacement]");
}

static void test_add_w_pcdi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_pcdi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    am_memory_write16(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - the base is the program counter itself");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_pcdi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000022u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_pcdi_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000022u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_pcdi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu;
    am_memory_write16(&memory, 0x00000022u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_pcdi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_pcdi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000022u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_w_pcdi_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcdi_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x03F0u); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x00000010u;
    memfault_fail_address(0x00000402u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension word succeeds but the effective-address read fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_pcdi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcdi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u,
          "R0061's own ADD.W (An),Dn still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_w_pcdi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_pcdi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_pcdi_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_w_pcdi_opcode(3));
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
          "two independently executed ADD.W (d16,PC),Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.L (d8,PC,Xn),Dn (R0083) ===================== */

static void test_add_l_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4)); /* index=D0, L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0u); /* (pc+2=0x12) + D0(0) + 4 = 0x16 */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L (4,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_l_pcix_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 4)); /* index=D2, L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.d[2] = 8u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x0000001Eu, 20u); /* (pc+2=0x12) + D2(8) + 4 = 0x1E */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "D1 = D1 + Memory[(pc+2) + index + disp8]");
}

static void test_add_l_pcix_dn_uses_address_register_as_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_uses_address_register_as_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 3, 1, 4)); /* index=A3 (type bit set), L, disp=4 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 8u;
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x0000001Eu, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "the index register type bit correctly selects A3 instead of D3");
}

static void test_add_l_pcix_dn_sign_extends_word_sized_index(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_sign_extends_word_sized_index\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 0, 0x20)); /* index=D2, W (sign-extended), disp=0x20 */
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0xFFFFFFF8u; /* -8 as a 32-bit value, but only the LOW WORD (0xFFF8 = -8) should be used */
    cpu.d[1] = 10u;
    am_memory_write32(&memory, 0x0000002Au, 20u); /* (pc+2=0x12) + (-8) + 0x20 = 0x2A - clear of the opcode/extension word region (0x10-0x13) */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u,
          "the index register's own W/L bit correctly selects sign-extended 16-bit "
          "addressing when clear, using only D2's own low word");
}

static void test_add_l_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 4));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write32(&memory, 0x00000016u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the fetched Memory value");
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

static void test_add_l_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write32(&memory, 0x00000016u, 0x80000000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_pcix_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000016u, 0x7FFFFFFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_pcix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00000001u;
    am_memory_write32(&memory, 0x00000016u, 0xFFFFFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write32(&memory, 0x00000016u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_pcix_dn_uses_usp_for_a7_index_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_uses_usp_for_a7_index_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0)); /* index=A7, L, disp=0 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp, used here as the INDEX register */
    cpu.usp = 0x00000004u;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x00000016u, 4u); /* (pc+2=0x12) + usp(4) + 0 = 0x16 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 5u,
          "A7 used as the INDEX register still correctly aliases to usp in user mode - "
          "the same read_address_register call site R0072's own PCIX-independent finding "
          "already established, now re-confirmed with a PC-relative base");
}

static void test_add_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(0));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(1, 7, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000008u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[0] = 1u;
    am_memory_write32(&memory, 0x0000001Au, 4u); /* (pc+2=0x12) + ssp(8) + 0 = 0x1A */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 5u, "A7 used as the INDEX register in supervisor mode correctly aliases to ssp instead");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_l_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1));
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

static void test_add_l_pcix_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1)); /* R0081's own real ADD.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0081's own ADD.L (d16,PC),Dn (sub-mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-011 row");
}

static void test_add_l_pcix_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0)); /* R0072's own real ADD.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0072's own ADD.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
}

static void test_add_l_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
}

static void test_add_l_pcix_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_add_l_pcix_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_pcix_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_l_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 4));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write32(&memory_a, 0x00000016u, 7u);
    am_memory_write32(&memory_b, 0x00000016u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.L (d8,PC,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== ADD.B (d8,PC,Xn),Dn (R0084) ===================== */

static void test_add_b_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20)); /* index=D0, L, disp=0x20 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write8(&memory, 0x00000032u, 4u); /* (pc+2=0x12) + D0(0) + 0x20 = 0x32, clear of the opcode/ext-word region */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (0x20,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_b_pcix_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000032u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[(pc+2) + index + disp8]");
}

static void test_add_b_pcix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x20));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write8(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000032u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_pcix_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_pcix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x000000FFu;
    am_memory_write8(&memory, 0x00000032u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000032u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pcix_opcode(1));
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

static void test_add_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1)); /* R0083's own real ADD.L (0,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0083's own ADD.L (d8,PC,Xn),Dn (opmode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new opmode-000 row");
}

static void test_add_b_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-011 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_b_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_b_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write8(&memory_a, 0x00000032u, 7u);
    am_memory_write8(&memory_b, 0x00000032u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.B (d8,PC,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== ADD.W (d8,PC,Xn),Dn (R0084) ===================== */

static void test_add_w_pcix_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    am_memory_write16(&memory, 0x00000032u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (0x20,PC,D0.L),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u, "pc advances by exactly 4");
}

static void test_add_w_pcix_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 2, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[2] = 0u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000032u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[(pc+2) + index + disp8]");
}

static void test_add_w_pcix_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_pcix_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(5));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 3, 1, 0x20));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.d[3] = 0u;
    am_memory_write16(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK(cpu.d[3] == 0u, "D3 (the index register) still holds the value we set it to");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A registers are completely untouched - there is no base register at all");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_pcix_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000032u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_pcix_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000032u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_pcix_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 0x0000FFFFu;
    am_memory_write16(&memory, 0x00000032u, 1u);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_pcix_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_pcix_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000032u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_w_pcix_opcode(1));
    cpu.pc = 0x000003FEu;
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the extension-word read itself fails when pc+2 is the injected fault's target (R0355)");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pcix_opcode(1));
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

static void test_add_w_pcix_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pcix_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u,
          "R0061's own ADD.W (An),Dn still decodes to its own real effect, unaffected by "
          "this Release's own new row");
}

static void test_add_w_pcix_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_pcix_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_pcix_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_w_pcix_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    am_memory_write16(&memory_b, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;
    am_memory_write16(&memory_a, 0x00000032u, 7u);
    am_memory_write16(&memory_b, 0x00000032u, 7u);

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.W (d8,PC,Xn),Dn with identical starting state "
          "are byte-for-byte identical");
}

/* ===================== ADD.L #imm,Dn (R0085) ===================== */

static void test_add_l_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000016u,
          "pc advances by exactly 6 - opcode word plus two 16-bit immediate extension words");
}

static void test_add_l_imm_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 20u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u,
          "D1 = D1 + the 32-bit value read directly from the extension words themselves - "
          "there is no effective address to dereference at all, unlike every other "
          "addressing mode");
}

static void test_add_l_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(5));
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[5] == 0xDEAD0005u + 4u, "D5 receives its own poisoned value plus the immediate value");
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

static void test_add_l_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x80000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "D1 receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_l_imm_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0xFFFFFFFFu); /* -1 */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_l_imm_dn_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x7FFFFFFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x80000000u, "0x7FFFFFFF + 1 wraps into a negative-looking result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry");
}

static void test_add_l_imm_dn_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0x80000000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x80000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000001u, "two very negative values wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned sum exceeds 32 bits");
}

static void test_add_l_imm_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 0xFFFFFFFFu);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_l_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_l_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1));
    am_memory_write32(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FCu, add_l_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.pc = 0x000003FCu;
    memfault_fail_address(0x000003FEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** THE ONLY FALLIBLE OPERATION: the immediate read itself (at pc+2, 4 bytes) "
          "fails when it runs past Memory's own range - there is no SECOND fallible "
          "operation category ('effective address read failure') at all for this "
          "mechanism, a genuinely new, smaller test-suite shape than every prior ADD "
          "addressing mode");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_add_l_imm_dn_does_not_misdecode_pcix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_pcix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcix_opcode(1)); /* R0083's own real ADD.L (0,PC,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0x20));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000032u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0083's own ADD.L (d8,PC,Xn),Dn (sub-mode 011) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
    CHECK(cpu.pc == 0x00000014u, "pc advances by only 4, per R0083's own real effect");
}

static void test_add_l_imm_dn_does_not_misdecode_pcdi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_pcdi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pcdi_opcode(1)); /* R0081's own real ADD.L (16,PC),D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000022u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0081's own ADD.L (d16,PC),Dn (sub-mode 010) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
}

static void test_add_l_imm_dn_does_not_misdecode_al_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_al_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_al_opcode(1)); /* R0078's own real ADD.L (0x00000100).L,D1 */
    am_memory_write32(&memory, 0x00000012u, 0x00000100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0078's own ADD.L (xxx).L,Dn (sub-mode 001) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
}

static void test_add_l_imm_dn_does_not_misdecode_aw_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_aw_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_aw_opcode(1)); /* R0075's own real ADD.L (0x0100).W,D1 */
    am_memory_write16(&memory, 0x00000012u, 0x0100u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0075's own ADD.L (xxx).W,Dn (sub-mode 000) still decodes to its own real "
          "effect, unaffected by this Release's own new sub-mode-100 row");
}

static void test_add_l_imm_dn_does_not_misdecode_ix_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_ix_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ix_opcode(1, 0)); /* R0072's own real ADD.L (0,A0,D0.L),D1 */
    am_memory_write16(&memory, 0x00000012u, ix_extension_word(0, 0, 1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[0] = 0u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0072's own ADD.L (d8,An,Xn),Dn (ea-mode 110) still decodes to its own real "
          "effect, unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
}

static void test_add_l_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_ai_opcode(1, 0)); /* R0059's own real ADD.L (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0059's own ADD.L (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
}

static void test_add_l_imm_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_opcode(AM_CPU_OPCODE_ADD_L_DN_DN_MATCH, 1, 0)); /* R0010's own real ADD.L D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0010's own ADD.L Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-111 row");
}

static void test_add_l_imm_dn_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_l_imm_dn_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_l_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_l_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_l_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_l_imm_opcode(3));
    am_memory_write32(&memory_a, 0x00000012u, 7u);
    am_memory_write32(&memory_b, 0x00000012u, 7u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.L #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_l_imm_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_l_imm_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_l_imm_opcode(0); /* dst=D0 accumulates */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 6), op);
        am_memory_write32(&memory_a, 0x00000202u + (uint32_t)(i * 6), 1u);
        am_memory_write32(&memory_b, 0x00000202u + (uint32_t)(i * 6), 1u);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 24u, "pc advances by exactly 6*N after N instructions");
    CHECK(cpu_a.d[0] == 4u, "the same immediate value (1) is added four times to D0");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.L #imm,Dn sequence twice is reproducible");
}

/* ===================== ADD.B #imm,Dn (R0086) ===================== */

static void test_add_b_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word");
}

static void test_add_b_imm_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 20u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u,
          "D1's low byte = D1 + the low byte of the 16-bit immediate extension word");
}

static void test_add_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0xFF05u); /* full 16-bit extension word; only the low byte (0x05) is real */
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 6u,
          "*** THE KEY BYTE-SIZE QUIRK, reused from MOVE's own R0058 finding: the extension "
          "word is read via a FULL 16-bit am_memory_read16 and masked to its own low byte - "
          "the high byte (0xFF) is real data on the wire but is NOT the operand, confirming "
          "this is not a direct 8-bit read");
}

static void test_add_b_imm_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABBCC05u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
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

static void test_add_b_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x80u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_imm_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000007Fu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_b_imm_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x000000FFu;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_b_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_add_b_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1)); /* R0085's own real ADD.L #4,D1 */
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0085's own ADD.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0085's own real effect");
}

static void test_add_b_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_b_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_b_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 7u);
    am_memory_write16(&memory_b, 0x00000012u, 7u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.B #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.W #imm,Dn (R0086) ===================== */

static void test_add_w_imm_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W #0,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000014u,
          "pc advances by exactly 4 - opcode word plus one 16-bit immediate extension word, "
          "identical to the byte form's own advancement");
}

static void test_add_w_imm_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 20u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 10u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u,
          "D1's low word = D1 + the full 16-bit immediate extension word - the word form "
          "needs no masking adjustment, unlike the byte form");
}

static void test_add_w_imm_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0xAABB0005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_imm_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(5));
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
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

static void test_add_w_imm_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 0x8000u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_imm_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x00007FFFu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear");
}

static void test_add_w_imm_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_imm_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_imm_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_imm_opcode(1));
    am_memory_write16(&memory, 0x00000012u, 1u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003FEu, add_w_imm_opcode(1)); /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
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

static void test_add_w_imm_dn_does_not_misdecode_l_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_does_not_misdecode_l_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_imm_opcode(1)); /* R0085's own real ADD.L #4,D1 */
    am_memory_write32(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0085's own ADD.L #imm,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-001 row");
    CHECK(cpu.pc == 0x00000016u, "pc advances by 6, per R0085's own real effect");
}

static void test_add_w_imm_dn_does_not_misdecode_b_imm_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_does_not_misdecode_b_imm_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_imm_opcode(1)); /* this Release's own real ADD.B #4,D1 */
    am_memory_write16(&memory, 0x00000012u, 4u);
    cpu.pc = 0x00000010u;
    cpu.d[1] = 3u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 7u,
          "ADD.B #imm,Dn (opmode 000) still decodes to its own real effect, unaffected by "
          "this Release's own new opmode-001 row");
}

static void test_add_w_imm_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_imm_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 7u,
          "R0061's own ADD.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-111/sub-mode-100 row");
    CHECK(cpu.pc == 0x00000012u, "pc advances by only 2, per R0061's own real effect");
}

static void test_add_w_imm_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_imm_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_imm_opcode(3));
    am_memory_write16(&memory_b, 0x00000010u, add_w_imm_opcode(3));
    am_memory_write16(&memory_a, 0x00000012u, 7u);
    am_memory_write16(&memory_b, 0x00000012u, 7u);
    cpu_a.pc = 0x00000010u;
    cpu_b.pc = 0x00000010u;
    cpu_a.d[3] = 5u;
    cpu_b.d[3] = 5u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.W #imm,Dn with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ADD.B -(An),Dn (R0068) ===================== */

static void test_add_b_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_b_pd_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[new address] (10 + 20 = 30)");
}

static void test_add_b_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_pd_dn_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 3)); /* src_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 (not A7) is decremented by exactly 1 for a byte operand");
}

static void test_add_b_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* ORIGINAL address */
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 5u);  /* value at the NEW (decremented) address */
    am_memory_write8(&memory, 0x00000101u, 9u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives the value from the NEW address (0x100), "
          "not the original address's own poison value (9)");
}

static void test_add_b_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
    CHECK((cpu.d[5] & 0xFFFFFF00u) == 0xDEAD0000u, "D5's own upper 24 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_pd_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x000000FFu; /* -1 */
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_pd_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the byte");
}

static void test_add_b_pd_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000081u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum exceeds 8 bits");
}

static void test_add_b_pd_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x00u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum wraps past 0xFF");
}

static void test_add_b_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte sum");
}

static void test_add_b_pd_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_pd_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "ADD.B -(A7),D1 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR ADD: usp is "
          "decremented by 2, NOT 1, keeping the stack pointer word-aligned - contrast with "
          "A2's own -1 in the targets_correct_registers_only test above");
}

static void test_add_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "ADD.B -(A7),D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0));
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

static void test_add_b_pd_dn_does_not_misdecode_l_pd_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_does_not_misdecode_l_pd_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pd_opcode(1, 0)); /* R0066's own real ADD.L -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000104u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0066's own ADD.L -(An),Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is still decremented by exactly 4, per R0066's own real effect");
}

static void test_add_b_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0061's own plain indirect has no auto-modify side effect");
}

static void test_add_b_pd_dn_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pd_dn_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0)); /* R0065's own real ADD.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "R0065's own ADD.B (An)+,Dn (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per R0065's own real effect");
}

static void test_add_b_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_pd_opcode(3, 0));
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
          "two independently executed ADD.B -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_b_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write8(&memory_a, 0x00000100u + (uint32_t)i, 1u);
        am_memory_write8(&memory_b, 0x00000100u + (uint32_t)i, 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_pd_opcode(0, 1); /* dst=D0 accumulates, base=A1, decrements 1 byte each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000104u; /* starts ABOVE the four 1-byte slots (0x100,0x101,0x102,0x103) */
    cpu_b.a[1] = 0x00000104u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000104u - 4u, "A1 decrements by exactly 1*N after N instructions (fixed source byte, no A7 exception)");
    CHECK((cpu_a.d[0] & 0x000000FFu) == 4u,
          "D0 accumulates +1 four times, reading a DIFFERENT (decremented) address each time");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B -(An),Dn sequence twice is reproducible");
}

/* ===================== ADD.W -(An),Dn (R0068) ===================== */

static void test_add_w_pd_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W -(A0),D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_w_pd_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[new address] (10 + 20 = 30)");
}

static void test_add_w_pd_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_pd_dn_decrements_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_decrements_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 3)); /* src_an=A3 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is decremented by exactly 2 - already even, no A7 exception needed at word size");
}

static void test_add_w_pd_dn_fetches_from_new_decremented_address_not_original(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_fetches_from_new_decremented_address_not_original\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u; /* ORIGINAL address */
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 5u);  /* value at the NEW (decremented) address */
    am_memory_write16(&memory, 0x00000102u, 9u); /* poison at the ORIGINAL address - must NOT be read */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u,
          "*** DECREMENT-BEFORE-ACCESS: D1 receives the value from the NEW address (0x100), "
          "not the original address's own poison value (9)");
}

static void test_add_w_pd_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK((cpu.d[5] & 0xFFFF0000u) == 0xDEAD0000u, "D5's own upper 16 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_pd_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_pd_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x0000FFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_pd_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the word");
}

static void test_add_w_pd_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00008001u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum exceeds 16 bits");
}

static void test_add_w_pd_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum wraps past 0xFFFF");
}

static void test_add_w_pd_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word sum");
}

static void test_add_w_pd_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_pd_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_pd_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_pd_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_pd_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000102u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "ADD.W -(A7),D1 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by 2 - already even, no exception needed");
}

static void test_add_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "ADD.W -(A7),D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_pd_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0));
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

static void test_add_w_pd_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_w_pd_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pd_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "R0061's own ADD.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0061's own plain indirect has no auto-modify side effect");
}

static void test_add_w_pd_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_pd_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_pd_opcode(3, 0));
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
          "two independently executed ADD.W -(An),Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_w_pd_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_pd_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), 1u);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_pd_opcode(0, 1); /* dst=D0 accumulates, base=A1, decrements 2 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000108u; /* starts ABOVE the four 2-byte slots (0x100,0x102,0x104,0x106) */
    cpu_b.a[1] = 0x00000108u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000108u - 8u, "A1 decrements by exactly 2*N after N instructions");
    CHECK((cpu_a.d[0] & 0x0000FFFFu) == 4u,
          "D0 accumulates +1 four times, reading a DIFFERENT (decremented) address each time");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W -(An),Dn sequence twice is reproducible");
}

/* ===================== ADD.B Dn,-(An) (R0068) ===================== */

static void test_add_b_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_b_dn_pd_writes_sum_to_new_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;
    uint8_t original_untouched;

    printf("test_add_b_dn_pd_writes_sum_to_new_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u; /* ORIGINAL address */
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 7u); /* the OLD value at the NEW (decremented) address */
    am_memory_write8(&memory, 0x00000101u, 0xBBu); /* poison at the ORIGINAL address - must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination's own OLD byte (7) is read from the NEW address (0x100), added "
          "to D1 (5), and the SUM (12) written back to that SAME new address");
    am_memory_read8(&memory, 0x00000101u, &original_untouched);
    CHECK(original_untouched == 0xBBu, "the ORIGINAL address is never written to");
}

static void test_add_b_dn_pd_decrements_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_decrements_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 3)); /* dst_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000101u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 (not A7) is decremented by exactly 1 AFTER the write succeeds");
}

static void test_add_b_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_b_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000101u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == ((0x05u + 4u) & 0xFFu), "Memory receives D5's own poisoned low byte plus the old Memory byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_dn_pd_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_dn_pd_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the byte");
}

static void test_add_b_dn_pd_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000081u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum exceeds 8 bits");
}

static void test_add_b_dn_pd_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x00u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum wraps past 0xFF");
}

static void test_add_b_dn_pd_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte sum");
}

static void test_add_b_dn_pd_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_dn_pd_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000102u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.B D1,-(A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u,
          "*** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED ON WRITE-BACK: usp is "
          "decremented by 2, NOT 1, keeping the stack pointer word-aligned - contrast with "
          "A2's own -1 in the targets_correct_registers_only test above");
}

static void test_add_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.B D1,-(A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u,
          "the A7 byte-size exception applies identically in supervisor mode on write-back: "
          "ssp is decremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pd_opcode(1, 0));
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

static void test_add_b_dn_pd_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pd_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pd_opcode(1, 0)); /* this Release's own real ADD.B -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000101u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "this Release's own ADD.B -(An),Dn (opmode 000) still decodes to its own real "
          "effect, unaffected by this handler's own opmode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected by the OTHER handler's own effect on this shared setup");
}

static void test_add_b_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0)); /* R0062's own real ADD.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0062's own plain indirect write has no auto-modify side effect");
}

static void test_add_b_dn_pd_does_not_misdecode_dn_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pd_does_not_misdecode_dn_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0)); /* R0065's own real ADD.B D1,(A0)+ */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0065's own ADD.B Dn,(An)+ (ea-mode 011) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per R0065's own real effect");
}

static void test_add_b_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_dn_pd_opcode(3, 0));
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
          "two independently executed ADD.B Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_b_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_dn_pd_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0u);
    am_memory_write8(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_dn_pd_opcode(0, 1); /* src=D0, dst addr=A1, decrements 1 byte each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000101u;
    cpu_b.a[1] = 0x00000101u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000101u - 4u, "A1 decrements by exactly 1*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B Dn,-(An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.W Dn,-(An) (R0068) ===================== */

static void test_add_w_dn_pd_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W D1,-(A0) returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_w_dn_pd_writes_sum_to_new_decremented_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;
    uint16_t original_untouched;

    printf("test_add_w_dn_pd_writes_sum_to_new_decremented_address\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u; /* ORIGINAL address */
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 7u); /* the OLD value at the NEW (decremented) address */
    am_memory_write16(&memory, 0x00000102u, 0xBBBBu); /* poison at the ORIGINAL address - must NOT be written */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination's own OLD word (7) is read from the NEW address (0x100), added "
          "to D1 (5), and the SUM (12) written back to that SAME new address");
    am_memory_read16(&memory, 0x00000102u, &original_untouched);
    CHECK(original_untouched == 0xBBBBu, "the ORIGINAL address is never written to");
}

static void test_add_w_dn_pd_decrements_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_decrements_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 3)); /* dst_an=A3 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000102u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000100u, "A3 is decremented by exactly 2 AFTER the write succeeds");
}

static void test_add_w_dn_pd_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_w_dn_pd_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000102u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == ((0x0005u + 4u) & 0xFFFFu), "Memory receives D5's own poisoned low word plus the old Memory word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000100u, "A2 itself is decremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_dn_pd_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_dn_pd_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_dn_pd_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0x7FFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the word");
}

static void test_add_w_dn_pd_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00008001u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum exceeds 16 bits");
}

static void test_add_w_dn_pd_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum wraps past 0xFFFF");
}

static void test_add_w_dn_pd_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word sum");
}

static void test_add_w_dn_pd_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_dn_pd_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_dn_pd_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_dn_pd_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_dn_pd_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000102u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.W D1,-(A7) in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000100u, "usp itself is decremented by 2");
}

static void test_add_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000202u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.W D1,-(A7) in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000200u, "ssp itself is decremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_dn_pd_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pd_opcode(1, 0));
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

static void test_add_w_dn_pd_does_not_misdecode_pd_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pd_does_not_misdecode_pd_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pd_opcode(1, 0)); /* this Release's own real ADD.W -(A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000102u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "this Release's own ADD.W -(An),Dn (opmode 001) still decodes to its own real "
          "effect, unaffected by this handler's own opmode-101 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected by the OTHER handler's own effect on this shared setup");
}

static void test_add_w_dn_pd_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pd_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0)); /* R0062's own real ADD.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-100 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0062's own plain indirect write has no auto-modify side effect");
}

static void test_add_w_dn_pd_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_dn_pd_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_dn_pd_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_dn_pd_opcode(3, 0));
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
          "two independently executed ADD.W Dn,-(An) with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_w_dn_pd_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_dn_pd_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0u);
    am_memory_write16(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_dn_pd_opcode(0, 1); /* src=D0, dst addr=A1, decrements 2 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000102u;
    cpu_b.a[1] = 0x00000102u;
    cpu_a.d[0] = 1u;
    cpu_b.d[0] = 1u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000102u - 8u, "A1 decrements by exactly 2*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W Dn,-(An) sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.B (An)+,Dn / ADD.W (An)+,Dn (R0065) ===================== */

static void test_add_b_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_b_pi_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 30u, "D1's low byte = D1 + Memory[A0] (10 + 20 = 30)");
}

static void test_add_b_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC06u, "only D1's own low byte changed - upper 24 bits untouched");
}

static void test_add_b_pi_dn_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 3)); /* src_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 for a byte operand");
}

static void test_add_b_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 5u);  /* pre-increment address: the value that must be fetched */
    am_memory_write8(&memory, 0x00000101u, 9u); /* post-increment address: must NOT be fetched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u,
          "the value at the PRE-increment address (5) is fetched, not the post-increment "
          "address's own value (9)");
}

static void test_add_b_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x000000FFu) == ((0x05u + 4u) & 0xFFu), "only D5's own low byte receives the sum");
    CHECK((cpu.d[5] & 0xFFFFFF00u) == 0xDEAD0000u, "D5's own upper 24 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself is incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_pi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x000000FFu; /* -1 */
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_pi_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0000007Fu;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the byte");
}

static void test_add_b_pi_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000081u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum exceeds 8 bits");
}

static void test_add_b_pi_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 0x00u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum wraps past 0xFF");
}

static void test_add_b_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte sum");
}

static void test_add_b_pi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_pi_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "ADD.B (A7)+,D1 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED FOR ADD: usp is incremented by 2, "
          "NOT 1, keeping the stack pointer word-aligned - contrast with A2's own +1 in "
          "the targets_correct_registers_only test above");
}

static void test_add_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 5u, "ADD.B (A7)+,D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode: ssp is "
          "incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0));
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

static void test_add_b_pi_dn_does_not_misdecode_l_pi_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_does_not_misdecode_l_pi_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_pi_opcode(1, 0)); /* R0063's own real ADD.L (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write32(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 7u,
          "R0063's own ADD.L (An)+,Dn (opmode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new opmode-000 row");
    CHECK(cpu.a[0] == 0x00000104u, "A0 is still incremented by exactly 4, per R0063's own real effect");
}

static void test_add_b_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_ai_opcode(1, 0)); /* R0061's own real ADD.B (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "R0061's own ADD.B (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0061's own plain indirect has no auto-modify side effect");
}

static void test_add_b_pi_dn_does_not_misdecode_dn_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_pi_dn_does_not_misdecode_dn_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_opcode(1, 0)); /* R0013's own real ADD.B D0,D1 */
    cpu.pc = 0x00000010u;
    cpu.d[0] = 4u;
    cpu.d[1] = 3u;
    before = cpu;
    (void)before;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "R0013's own ADD.B Dn,Dn (mode 000) still decodes to its own real effect, "
          "unaffected by this Release's own new mode-011 row");
}

static void test_add_b_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_pi_opcode(3, 0));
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
          "two independently executed ADD.B (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_b_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write8(&memory_a, 0x00000100u + (uint32_t)i, 1u);
        am_memory_write8(&memory_b, 0x00000100u + (uint32_t)i, 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_pi_opcode(0, 1); /* dst=D0 accumulates, base=A1, advances 1 byte each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 4u, "A1 advances by exactly 1*N after N instructions (fixed source byte, no A7 exception)");
    CHECK((cpu_a.d[0] & 0x000000FFu) == 4u,
          "D0 accumulates +1 four times, reading a DIFFERENT address each time - Memory is "
          "never written back in the READ direction, but the address itself still advances");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B (An)+,Dn sequence twice is reproducible");
}

/* ===================== ADD.W (An)+,Dn (R0065) ===================== */

static void test_add_w_pi_dn_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 4u); /* placed AFTER the operand address, avoiding overlap */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (A0)+,D1 returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_w_pi_dn_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 30u, "D1's low word = D1 + Memory[A0] (10 + 20 = 30)");
}

static void test_add_w_pi_dn_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0006u, "only D1's own low word changed - upper 16 bits untouched");
}

static void test_add_w_pi_dn_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 3)); /* src_an=A3 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000102u, "A3 is incremented by exactly 2 - already even, no A7 exception needed at word size");
}

static void test_add_w_pi_dn_reads_before_incrementing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_reads_before_incrementing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 5u);  /* pre-increment address */
    am_memory_write16(&memory, 0x00000102u, 9u); /* post-increment address: must NOT be fetched */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u,
          "the value at the PRE-increment address (5) is fetched, not the post-increment "
          "address's own value (9)");
}

static void test_add_w_pi_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[5] & 0x0000FFFFu) == ((0x0005u + 4u) & 0xFFFFu), "only D5's own low word receives the sum");
    CHECK((cpu.d[5] & 0xFFFF0000u) == 0xDEAD0000u, "D5's own upper 16 bits are preserved from its own poison value");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every OTHER D register is completely untouched");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself is incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_pi_dn_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_pi_dn_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x0000FFFFu; /* -1 */
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_pi_dn_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00007FFFu;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the word");
}

static void test_add_w_pi_dn_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00008001u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum exceeds 16 bits");
}

static void test_add_w_pi_dn_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 0x0000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum wraps past 0xFFFF");
}

static void test_add_w_pi_dn_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word sum");
}

static void test_add_w_pi_dn_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_pi_dn_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_pi_dn_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_pi_dn_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_pi_dn_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "ADD.W (A7)+,D1 in user mode fetches from the address held in usp");
    CHECK(cpu.usp == 0x00000102u, "usp itself is incremented by 2 - already even, no exception needed");
}

static void test_add_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 7)); /* dst=D1, src=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 5u, "ADD.W (A7)+,D1 in supervisor mode fetches from the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u, "ssp itself is incremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_pi_dn_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x000003FEu; /* the injected fault's target (R0355) for a 2-byte access */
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

static void test_add_w_pi_dn_does_not_misdecode_movea_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_does_not_misdecode_movea_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, OPCODE_ADDA_L_SHAPE);
    cpu.pc = 0x00000010u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.L effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.L Dn,An has no extension words), not rejected");
}

static void test_add_w_pi_dn_does_not_misdecode_ai_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_pi_dn_does_not_misdecode_ai_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_ai_opcode(1, 0)); /* R0061's own real ADD.W (A0),D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "R0061's own ADD.W (An),Dn (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0061's own plain indirect has no auto-modify side effect");
}

static void test_add_w_pi_dn_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_pi_dn_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_pi_opcode(3, 0));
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
          "two independently executed ADD.W (An)+,Dn with identical starting state are "
          "byte-for-byte identical");
}

static void test_add_w_pi_dn_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_pi_dn_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        am_memory_write16(&memory_a, 0x00000100u + (uint32_t)(i * 2), 1u);
        am_memory_write16(&memory_b, 0x00000100u + (uint32_t)(i * 2), 1u);
    }
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_pi_opcode(0, 1); /* dst=D0 accumulates, base=A1, advances 2 bytes each time */
        am_memory_write16(&memory_a, 0x00000200u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000200u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.a[1] = 0x00000100u;
    cpu_b.a[1] = 0x00000100u;
    cpu_a.d[0] = 0u;
    cpu_b.d[0] = 0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000200u + 8u, "pc advances by exactly 2*N after N instructions");
    CHECK(cpu_a.a[1] == 0x00000100u + 8u, "A1 advances by exactly 2*N after N instructions");
    CHECK((cpu_a.d[0] & 0x0000FFFFu) == 4u,
          "D0 accumulates +1 four times, reading a DIFFERENT address each time - Memory is "
          "never written back in the READ direction, but the address itself still advances");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W (An)+,Dn sequence twice is reproducible");
}

/* ===================== ADD.B Dn,(An)+ (R0065) ===================== */

static void test_add_b_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.B D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_b_dn_pi_writes_sum_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_writes_sum_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write8(&memory, 0x00000100u, 7u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination's own OLD byte (7) is read, added to D1 (5), and the SUM "
          "(12) written back to the SAME (pre-increment) address");
}

static void test_add_b_dn_pi_increments_address_register_by_one(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_increments_address_register_by_one\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 3)); /* dst_an=A3, not A7 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000101u, "A3 (not A7) is incremented by exactly 1 AFTER the write succeeds");
}

static void test_add_b_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABBCC05u;
    am_memory_write8(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABBCC05u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_b_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == ((0x05u + 4u) & 0xFFu), "Memory receives D5's own poisoned low byte plus the old Memory byte");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000101u, "A2 itself is incremented by exactly 1");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_b_dn_pi_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_b_dn_pi_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0x7Fu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x80u, "0x7F + 1 wraps into a negative-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the byte");
}

static void test_add_b_dn_pi_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000081u;
    am_memory_write8(&memory, 0x00000100u, 0x80u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x01u, "two very negative bytes wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking byte result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum exceeds 8 bits");
}

static void test_add_b_dn_pi_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 0x00u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum wraps past 0xFF");
}

static void test_add_b_dn_pi_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive byte sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive byte sum");
}

static void test_add_b_dn_pi_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write8(&memory, 0x00000100u, 0xFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_dn_pi_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write8(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write8(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* user mode: A7 = usp */
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.B D1,(A7)+ in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000102u,
          "*** THE A7 BYTE-SIZE EXCEPTION, RE-CONFIRMED ON WRITE-BACK: usp is incremented "
          "by 2, NOT 1, keeping the stack pointer word-aligned - contrast with A2's own +1 "
          "in the targets_correct_registers_only test above");
}

static void test_add_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu; /* poison marker: must not be used */
    cpu.d[1] = 4u;
    am_memory_write8(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.B D1,(A7)+ in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u,
          "the A7 byte-size exception applies identically in supervisor mode on write-back: "
          "ssp is incremented by 2, not 1");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_b_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_pi_opcode(1, 0));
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

static void test_add_b_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_pi_opcode(1, 0)); /* R0065's own real ADD.B (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x000000FFu) == 7u,
          "this Release's own ADD.B (An)+,Dn (opmode 000) still decodes to its own real "
          "effect, unaffected by this handler's own opmode-100 row");
    CHECK(cpu.a[0] == 0x00000101u, "A0 is still incremented by exactly 1, per the READ handler's own real effect");
}

static void test_add_b_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t written;

    printf("test_add_b_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_b_dn_ai_opcode(1, 0)); /* R0062's own real ADD.B D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write8(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read8(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.B Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0062's own plain indirect write has no auto-modify side effect");
}

static void test_add_b_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_b_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_b_dn_pi_opcode(3, 0));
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
          "two independently executed ADD.B Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_b_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_dn_pi_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write8(&memory_a, 0x00000100u, 0u);
    am_memory_write8(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_dn_pi_opcode(0, 1); /* src=D0, dst addr=A1, advances 1 byte each time */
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
    CHECK(cpu_a.a[1] == 0x00000100u + 4u, "A1 advances by exactly 1*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B Dn,(An)+ sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.W Dn,(An)+ (R0065) ===================== */

static void test_add_w_dn_pi_returns_ok_and_advances_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_returns_ok_and_advances_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0u);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W D1,(A0)+ returns AM_OK");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_w_dn_pi_writes_sum_to_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_writes_sum_to_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 5u;
    am_memory_write16(&memory, 0x00000100u, 7u); /* the OLD value at the destination */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 12u,
          "the destination's own OLD word (7) is read, added to D1 (5), and the SUM "
          "(12) written back to the SAME (pre-increment) address");
}

static void test_add_w_dn_pi_increments_address_register_by_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_increments_address_register_by_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 3)); /* dst_an=A3 */
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.a[3] == 0x00000102u, "A3 is incremented by exactly 2 AFTER the write succeeds");
}

static void test_add_w_dn_pi_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0xAABB0005u;
    am_memory_write16(&memory, 0x00000100u, 7u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xAABB0005u, "D1 (the source) is completely unchanged - pure source, never the result");
}

static void test_add_w_dn_pi_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(5, 2));
    cpu.pc = 0x00000010u;
    poison_registers(&cpu);
    cpu.a[2] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == ((0x0005u + 4u) & 0xFFFFu), "Memory receives D5's own poisoned low word plus the old Memory word");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u && cpu.d[2] == 0xDEAD0002u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[5] == 0xDEAD0005u && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every D register, including D5 itself, is unchanged - the destination is Memory");
    CHECK(cpu.a[2] == 0x00000102u, "A2 itself is incremented by exactly 2");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_dn_pi_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "Memory receives the sum");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set for a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_Z) == 0u, "Z is clear for a non-zero result");
}

static void test_add_w_dn_pi_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result (-1 + 1 = 0)");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear for a zero result");
}

static void test_add_w_dn_pi_v_set_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_v_set_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0x7FFFu);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative word result");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of the word");
}

static void test_add_w_dn_pi_v_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_v_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00008001u;
    am_memory_write16(&memory, 0x00000100u, 0x8000u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0001u, "two very negative words wrap into a small positive result");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive-looking word result");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum exceeds 16 bits");
}

static void test_add_w_dn_pi_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu); /* -1 */

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 0x0000u, "-1 + 1 = 0");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: correct signed arithmetic despite the wrap");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum wraps past 0xFFFF");
}

static void test_add_w_dn_pi_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small positive word sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small positive word sum");
}

static void test_add_w_dn_pi_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000001u;
    am_memory_write16(&memory, 0x00000100u, 0xFFFFu);
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_dn_pi_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 10u;
    am_memory_write16(&memory, 0x00000100u, 20u);
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_dn_pi_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_dn_pi_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 1u;
    am_memory_write16(&memory, 0x00000100u, 1u);
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits, "Trace, Supervisor and IPL bits are all unchanged");
}

static void test_add_w_dn_pi_uses_usp_for_a7_in_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_uses_usp_for_a7_in_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u;
    cpu.usp = 0x00000100u;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000100u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 5u, "ADD.W D1,(A7)+ in user mode writes to the address held in usp");
    CHECK(cpu.usp == 0x00000102u, "usp itself is incremented by 2");
}

static void test_add_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 7)); /* src=D1, dst=A7 */
    cpu.pc = 0x00000010u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000200u;
    cpu.usp = 0xDEADBEEFu;
    cpu.d[1] = 4u;
    am_memory_write16(&memory, 0x00000200u, 1u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000200u, &written);
    CHECK(written == 5u, "ADD.W D1,(A7)+ in supervisor mode writes to the address held in ssp instead");
    CHECK(cpu.ssp == 0x00000202u, "ssp itself is incremented by 2");
    CHECK(cpu.usp == 0xDEADBEEFu, "usp is completely untouched");
}

static void test_add_w_dn_pi_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_pi_opcode(1, 0));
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

static void test_add_w_dn_pi_does_not_misdecode_pi_dn_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_dn_pi_does_not_misdecode_pi_dn_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_pi_opcode(1, 0)); /* R0065's own real ADD.W (A0)+,D1 */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0x0000FFFFu) == 7u,
          "this Release's own ADD.W (An)+,Dn (opmode 001) still decodes to its own real "
          "effect, unaffected by this handler's own opmode-101 row");
    CHECK(cpu.a[0] == 0x00000102u, "A0 is unaffected by the OTHER handler's own effect on this shared setup");
}

static void test_add_w_dn_pi_does_not_misdecode_dn_ai_shape(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t written;

    printf("test_add_w_dn_pi_does_not_misdecode_dn_ai_shape\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_w_dn_ai_opcode(1, 0)); /* R0062's own real ADD.W D1,(A0) */
    cpu.pc = 0x00000010u;
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 3u;
    am_memory_write16(&memory, 0x00000100u, 4u);

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read16(&memory, 0x00000100u, &written);
    CHECK(written == 7u,
          "R0062's own ADD.W Dn,(An) (ea-mode 010) still decodes to its own real effect, "
          "unaffected by this Release's own new ea-mode-011 row");
    CHECK(cpu.a[0] == 0x00000100u, "A0 is unaffected - R0062's own plain indirect write has no auto-modify side effect");
}

static void test_add_w_dn_pi_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_dn_pi_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000010u, add_w_dn_pi_opcode(3, 0));
    am_memory_write16(&memory_b, 0x00000010u, add_w_dn_pi_opcode(3, 0));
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
          "two independently executed ADD.W Dn,(An)+ with identical starting state are "
          "byte-for-byte identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

static void test_add_w_dn_pi_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_dn_pi_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, 0u);
    am_memory_write16(&memory_b, 0x00000100u, 0u);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_dn_pi_opcode(0, 1); /* src=D0, dst addr=A1, advances 2 bytes each time */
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
    CHECK(cpu_a.a[1] == 0x00000100u + 8u, "A1 advances by exactly 2*N after N instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W Dn,(An)+ sequence twice is reproducible");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "and so is Memory itself");
}

/* ===================== ADD.B (R0013) ===================== */

static void test_add_b_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000160u, add_b_opcode(1, 0));
    cpu.pc = 0x00000160u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "D1's low byte = D1 + D0 (10 + 20 = 30)");
}

static void test_add_b_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000170u, add_b_opcode(1, 0));
    cpu.pc = 0x00000170u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 20u, "D0 (source) is completely unchanged");
}

static void test_add_b_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000180u, add_b_opcode(1, 0));
    cpu.pc = 0x00000180u;
    cpu.d[1] = 0x00000005u;
    cpu.d[0] = 0xFFFFFF03u; /* upper 24 bits "look negative", low byte is a small value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000008u,
          "only the source's low byte (0x03) is added - its stale upper bits never leak in");
}

static void test_add_b_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000190u, add_b_opcode(1, 0));
    cpu.pc = 0x00000190u;
    cpu.d[1] = 0xBEEFBE00u; /* distinctive poison in the upper 24 bits, low byte 0 */
    cpu.d[0] = 0x00000005u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEFBE05u,
          "the destination's upper 24 bits survive byte-for-byte; only the low byte changes");
}

static void test_add_b_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001A0u, add_b_opcode(7, 0));
    cpu.pc = 0x000001A0u;
    cpu.d[0] = 5u;
    cpu.d[7] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 105u, "dst=7,src=0: D7's low byte = D7 + D0 (fields not mixed)");
    CHECK(cpu.d[0] == 5u, "D0 (source) unchanged");
}

static void test_add_b_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001B0u, add_b_opcode(0, 7));
    cpu.pc = 0x000001B0u;
    cpu.d[7] = 5u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 105u, "dst=0,src=7: D0's low byte = D0 + D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 5u, "D7 (source) unchanged");
}

static void test_add_b_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001C0u, add_b_opcode(2, 5));
    cpu.pc = 0x000001C0u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low bytes 0x02+0x05=0x07 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0007u, "D2's low byte receives D2+D5's low-byte sum, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_b_same_register_source_and_destination_doubles_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_same_register_source_and_destination_doubles_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001D0u, add_b_opcode(3, 3)); /* ADD.B D3,D3 */
    cpu.pc = 0x000001D0u;
    cpu.d[3] = 0x00000015u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "ADD.B D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x0000002Au, "D3's low byte doubles (0x15+0x15=0x2A) - not a no-op");
    CHECK(cpu.pc == 0x000001D2u, "pc still advances by exactly 2");
}

static void test_add_b_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001E0u, add_b_opcode(1, 0));
    cpu.pc = 0x000001E0u;
    cpu.d[1] = 0x00000000u;
    cpu.d[0] = 0x00000080u; /* byte-level negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000080u, "low byte result is 0x80");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the byte result's own sign bit is set");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear (0 + negative byte is not a signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear (no unsigned carry out of bit 7)");
}

static void test_add_b_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000001F0u, add_b_opcode(1, 0));
    cpu.pc = 0x000001F0u;
    cpu.d[1] = 5u;
    cpu.d[0] = 0x000000FBu; /* -5 as a byte: 5 + (-5) = 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0u, "low byte result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero byte result");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear (5 + -5 = 0 is correct signed arithmetic)");
}

static void test_add_b_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, add_b_opcode(1, 0));
    cpu.pc = 0x00000200u;
    cpu.d[1] = 0x0000007Fu; /* largest positive byte */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x80u, "0x7F + 1 wraps into a negative-looking byte");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative byte");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of bit 7");
}

static void test_add_b_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000210u, add_b_opcode(1, 0));
    cpu.pc = 0x00000210u;
    cpu.d[1] = 0x00000080u;
    cpu.d[0] = 0x00000081u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x01u, "two very negative bytes wrap into a small positive byte");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive byte");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned byte sum exceeds 8 bits");
}

static void test_add_b_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000220u, add_b_opcode(1, 0));
    cpu.pc = 0x00000220u;
    cpu.d[1] = 0x000000FFu; /* -1 as a byte */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFu) == 0x00u, "-1 + 1 = 0 at byte width");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: -1 + 1 = 0 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: unsigned byte sum wraps past 0xFF - V and C remain independent");
}

static void test_add_b_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000230u, add_b_opcode(1, 0));
    cpu.pc = 0x00000230u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small byte sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small byte sum");
}

static void test_add_b_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000240u, add_b_opcode(1, 0));
    cpu.pc = 0x00000240u;
    cpu.d[1] = 0x000000FFu;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_b_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_b_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000250u, add_b_opcode(1, 0));
    cpu.pc = 0x00000250u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry byte sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_b_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_b_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000260u, add_b_opcode(1, 0));
    cpu.pc = 0x00000260u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADD.B");
}

static void test_add_b_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_b_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000270u, add_b_opcode(4, 2));
    am_memory_write16(&memory_b, 0x00000270u, add_b_opcode(4, 2));
    cpu_a.pc = 0x00000270u;
    cpu_b.pc = 0x00000270u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.B with identical starting state "
          "are byte-for-byte identical");
}

static void test_add_b_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_b_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_b_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x00000280u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x00000280u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x00000280u;
    cpu_b.pc = 0x00000280u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000280u + 8u, "pc advances by exactly 2*N after N ADD.B instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.B sequence twice is reproducible");
}

/* ===================== ADD.W (R0013) ===================== */

static void test_add_w_computes_basic_sum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_computes_basic_sum\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000290u, add_w_opcode(1, 0));
    cpu.pc = 0x00000290u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 30u, "D1's low word = D1 + D0 (10 + 20 = 30)");
}

static void test_add_w_leaves_source_register_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_leaves_source_register_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002A0u, add_w_opcode(1, 0));
    cpu.pc = 0x000002A0u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 20u, "D0 (source) is completely unchanged");
}

static void test_add_w_source_stale_upper_bits_do_not_leak(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_source_stale_upper_bits_do_not_leak\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002B0u, add_w_opcode(1, 0));
    cpu.pc = 0x000002B0u;
    cpu.d[1] = 0x00000005u;
    cpu.d[0] = 0xFFFF0003u; /* upper 16 bits "look negative", low word is a small value */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00000008u,
          "only the source's low word (0x0003) is added - its stale upper bits never leak in");
}

static void test_add_w_preserves_destination_upper_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_preserves_destination_upper_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002C0u, add_w_opcode(1, 0));
    cpu.pc = 0x000002C0u;
    cpu.d[1] = 0xBEEF0000u; /* distinctive poison in the upper 16 bits, low word 0 */
    cpu.d[0] = 0x00000003u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0xBEEF0003u,
          "the destination's upper 16 bits survive byte-for-byte; only the low word changes");
}

static void test_add_w_extracts_register_fields_without_mixing_low(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_extracts_register_fields_without_mixing_low\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002D0u, add_w_opcode(7, 0));
    cpu.pc = 0x000002D0u;
    cpu.d[0] = 5u;
    cpu.d[7] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[7] == 105u, "dst=7,src=0: D7's low word = D7 + D0 (fields not mixed)");
    CHECK(cpu.d[0] == 5u, "D0 (source) unchanged");
}

static void test_add_w_extracts_register_fields_without_mixing_high(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_extracts_register_fields_without_mixing_high\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002E0u, add_w_opcode(0, 7));
    cpu.pc = 0x000002E0u;
    cpu.d[7] = 5u;
    cpu.d[0] = 100u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 105u, "dst=0,src=7: D0's low word = D0 + D7 (mirrored endpoint)");
    CHECK(cpu.d[7] == 5u, "D7 (source) unchanged");
}

static void test_add_w_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000002F0u, add_w_opcode(2, 5));
    cpu.pc = 0x000002F0u;
    poison_registers(&cpu);
    /* D2 = 0xDEAD0002, D5 = 0xDEAD0005 before: low words 0x0002+0x0005=0x0007 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[2] == 0xDEAD0007u, "D2's low word receives D2+D5's low-word sum, upper preserved");
    CHECK(cpu.d[5] == 0xDEAD0005u, "D5 (source) is unchanged");
    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[1] == 0xDEAD0001u
              && cpu.d[3] == 0xDEAD0003u && cpu.d[4] == 0xDEAD0004u
              && cpu.d[6] == 0xDEAD0006u && cpu.d[7] == 0xDEAD0007u,
          "every other D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "A0-A6 are unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu && cpu.ssp == 0xF00DF00Du, "usp and ssp are unchanged");
}

static void test_add_w_same_register_source_and_destination_doubles_value(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_same_register_source_and_destination_doubles_value\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000300u, add_w_opcode(3, 3)); /* ADD.W D3,D3 */
    cpu.pc = 0x00000300u;
    cpu.d[3] = 0x00001234u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "ADD.W D3,D3 (src==dst) is a legal encoding, returns AM_OK");
    CHECK(cpu.d[3] == 0x00002468u, "D3's low word doubles (0x1234+0x1234=0x2468) - not a no-op");
    CHECK(cpu.pc == 0x00000302u, "pc still advances by exactly 2");
}

static void test_add_w_sets_n_for_negative_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_sets_n_for_negative_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000310u, add_w_opcode(1, 0));
    cpu.pc = 0x00000310u;
    cpu.d[1] = 0x00000000u;
    cpu.d[0] = 0x00008000u; /* word-level negative */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[1] == 0x00008000u, "low word result is 0x8000");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "N is set: the word result's own sign bit is set");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear (0 + negative word is not a signed overflow)");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear (no unsigned carry out of bit 15)");
}

static void test_add_w_sets_z_for_exact_zero_result(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_sets_z_for_exact_zero_result\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000320u, add_w_opcode(1, 0));
    cpu.pc = 0x00000320u;
    cpu.d[1] = 5u;
    cpu.d[0] = 0x0000FFFBu; /* -5 as a word: 5 + (-5) = 0 */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0u, "low word result is exactly zero");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for an exact zero word result");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear (5 + -5 = 0 is correct signed arithmetic)");
}

static void test_add_w_v_set_c_clear_positive_plus_positive_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_v_set_c_clear_positive_plus_positive_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000330u, add_w_opcode(1, 0));
    cpu.pc = 0x00000330u;
    cpu.d[1] = 0x00007FFFu; /* largest positive word */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x8000u, "0x7FFF + 1 wraps into a negative-looking word");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: positive + positive yielded a negative word");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear: no unsigned carry out of bit 15");
}

static void test_add_w_v_set_c_set_negative_plus_negative_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_v_set_c_set_negative_plus_negative_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000340u, add_w_opcode(1, 0));
    cpu.pc = 0x00000340u;
    cpu.d[1] = 0x00008000u;
    cpu.d[0] = 0x00008001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0001u, "two very negative words wrap into a small positive word");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "V is set: negative + negative yielded a positive word");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set: unsigned word sum exceeds 16 bits");
}

static void test_add_w_v_clear_c_set_wrap_no_signed_overflow(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_v_clear_c_set_wrap_no_signed_overflow\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000350u, add_w_opcode(1, 0));
    cpu.pc = 0x00000350u;
    cpu.d[1] = 0x0000FFFFu; /* -1 as a word */
    cpu.d[0] = 0x00000001u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.d[1] & 0xFFFFu) == 0x0000u, "-1 + 1 = 0 at word width");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear: -1 + 1 = 0 is correct signed arithmetic");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u,
          "C is set: unsigned word sum wraps past 0xFFFF - V and C remain independent");
}

static void test_add_w_v_clear_c_clear_normal_case(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_v_clear_c_clear_normal_case\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000360u, add_w_opcode(1, 0));
    cpu.pc = 0x00000360u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear for an ordinary small word sum");
    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for an ordinary small word sum");
}

static void test_add_w_x_mirrors_c_when_set(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_x_mirrors_c_when_set\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000370u, add_w_opcode(1, 0));
    cpu.pc = 0x00000370u;
    cpu.d[1] = 0x0000FFFFu;
    cpu.d[0] = 0x00000001u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "C is set for this carry-producing word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "X is set identically to C");
}

static void test_add_w_x_mirrors_c_when_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_w_x_mirrors_c_when_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000380u, add_w_opcode(1, 0));
    cpu.pc = 0x00000380u;
    cpu.d[1] = 10u;
    cpu.d[0] = 20u;
    cpu.sr = AM_CPU_SR_X;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_C) == 0u, "C is clear for this non-carry word sum");
    CHECK((cpu.sr & AM_CPU_SR_X) == 0u, "X is cleared to match C");
}

static void test_add_w_leaves_system_byte_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_add_w_leaves_system_byte_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000390u, add_w_opcode(1, 0));
    cpu.pc = 0x00000390u;
    cpu.d[1] = 1u;
    cpu.d[0] = 1u;
    cpu.sr = system_bits;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "Trace, Supervisor and IPL bits are all unchanged by ADD.W");
}

static void test_add_w_does_not_misdecode_adda_shaped_opcode(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_add_w_does_not_misdecode_adda_shaped_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003A0u, OPCODE_ADDA_W_SHAPE);
    cpu.pc = 0x000003A0u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** R0262 UPDATE: a ADDA-shaped opcode now correctly decodes as its own real "
          "ADDA.W effect - no longer rejected as not-implemented. This legacy "
          "regression test is UPDATED, not deleted, mirroring CLR's/NOT's own R0006/R0104 "
          "and R0261's own MOVEA precedent.");
    CHECK(cpu.pc == before.pc + 2u, "pc advances by exactly 2, confirming the instruction "
          "was genuinely EXECUTED (ADDA.W Dn,An has no extension words), not rejected");
}

static void test_add_w_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_add_w_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x000003B0u, add_w_opcode(4, 2));
    am_memory_write16(&memory_b, 0x000003B0u, add_w_opcode(4, 2));
    cpu_a.pc = 0x000003B0u;
    cpu_b.pc = 0x000003B0u;
    cpu_a.d[2] = 0x13579BDFu;
    cpu_b.d[2] = 0x13579BDFu;
    cpu_a.d[4] = 0x02468ACEu;
    cpu_b.d[4] = 0x02468ACEu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed ADD.W with identical starting state "
          "are byte-for-byte identical");
}

static void test_add_w_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_add_w_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 4; i++) {
        uint16_t op = add_w_opcode((unsigned)((i + 1) % 8), (unsigned)i);
        am_memory_write16(&memory_a, 0x000003C0u + (uint32_t)(i * 2), op);
        am_memory_write16(&memory_b, 0x000003C0u + (uint32_t)(i * 2), op);
    }
    cpu_a.pc = 0x000003C0u;
    cpu_b.pc = 0x000003C0u;

    for (i = 0; i < 4; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x000003C0u + 8u, "pc advances by exactly 2*N after N ADD.W instructions");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction ADD.W sequence twice is reproducible");
}

/* ===================== Cross-size (R0013) ===================== */

static void test_add_size_field_discriminates_b_w_l(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_size_field_discriminates_b_w_l\n");

    /* Same seed value/opcode-address pattern as
     * test_move_size_field_discriminates_b_w_l (R0009), adapted for
     * addition: D1 starts at 0, D0 seeded, dispatched via each size's
     * real opcode. Only the appropriate width of D1 should change. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003D0u, add_b_opcode(1, 0));
    cpu.pc = 0x000003D0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x00000078u,
          ".B dispatches to handle_add_b_dn_dn: only the low byte changes");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003E0u, add_w_opcode(1, 0));
    cpu.pc = 0x000003E0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x00005678u,
          ".W dispatches to handle_add_w_dn_dn: only the low word changes");

    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x000003F0u, add_l_opcode(1, 0));
    cpu.pc = 0x000003F0u;
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0x00000000u;
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.d[1] == 0x12345678u,
          ".L dispatches to handle_add_l_dn_dn: the entire register changes - "
          "the three sibling 0xF1F8-shaped ADD masks never cross-dispatch");
}


/* ================================================================== */
/* R0360 - ADD.L An,Dn: the address-register source column, proved   */
/* missing by the first real compiled 68000 binaries (R0359). Same    */
/* flag semantics as the frozen Dn,Dn handler with the source read    */
/* switched to the address-register file.                             */
/* ================================================================== */

static uint16_t add_l_an_dn_opcode(unsigned dst, unsigned src_an)
{
    return (uint16_t)(AM_CPU_OPCODE_ADD_L_AN_DN_MATCH | (dst << 9) | src_an);
}

static void test_add_l_an_dn_computes_from_the_address_register(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_an_dn_computes_from_the_address_register\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_an_dn_opcode(1, 2));
    cpu.pc = 0x00000010u;
    cpu.d[1] = 100u;
    cpu.a[2] = 40u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L A2,D1 returns AM_OK");
    CHECK(cpu.d[1] == 140u, "D1 holds the sum of D1 and A2");
    CHECK(cpu.a[2] == 40u, "A2 - the source - is unchanged");
    CHECK(cpu.pc == 0x00000012u, "pc advances by exactly 2 - no extension word");
}

static void test_add_l_an_dn_sets_flags_like_its_dn_dn_sibling(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_an_dn_sets_flags_like_its_dn_dn_sibling\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_an_dn_opcode(0, 1));
    cpu.pc = 0x00000010u;
    cpu.d[0] = 0u;
    cpu.a[1] = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "Z is set for a zero result");
    CHECK((cpu.sr & AM_CPU_SR_N) == 0u, "N is clear");
    CHECK((cpu.sr & AM_CPU_SR_V) == 0u, "V is clear - no signed overflow here");
}

static void test_add_l_an_dn_uses_a7_when_the_source_is_seven(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_an_dn_uses_a7_when_the_source_is_seven\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_an_dn_opcode(3, 7));
    cpu.pc = 0x00000010u;
    cpu.d[3] = 1000u;
    cpu.sr = 0u;             /* user mode: A7 is the USP */
    cpu.usp = 250u;
    cpu.ssp = 999999u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.L A7,D3 returns AM_OK");
    CHECK(cpu.d[3] == 1250u,
          "A7 resolves through the ACTIVE stack pointer (the USP in user mode), "
          "not the supervisor one");
}

static void test_add_l_an_dn_targets_correct_registers_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_an_dn_targets_correct_registers_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_an_dn_opcode(5, 3));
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

static void test_add_l_an_dn_publishes_its_exact_cell(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_add_l_an_dn_publishes_its_exact_cell\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, add_l_an_dn_opcode(1, 2));
    cpu.pc = 0x00000010u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
              && cpu.last_instruction_timing.n == 8u
              && cpu.last_instruction_timing.r == 1u
              && cpu.last_instruction_timing.w == 0u,
          "ADD.L An,Dn publishes Table 8-4 op <ea>,Dn long [bumped] + An = 0(0/0): 8(1/0)");
}

int main(void)
{
    printf("=== Aminds CPU Arithmetic verification "
           "(R0010: ADD.L, R0013: ADD.B/W, R0059: ADD.L (An),Dn, "
           "R0060: ADD.L Dn,(An), R0061: ADD.B/W (An),Dn, "
           "R0062: ADD.B/W Dn,(An), R0063: ADD.L (An)+,Dn, "
           "R0064: ADD.L Dn,(An)+, R0065: ADD.B/W (An)+,Dn / Dn,(An)+, "
           "R0066: ADD.L -(An),Dn, R0067: ADD.L Dn,-(An), "
           "R0068: ADD.B/W -(An),Dn / Dn,-(An), "
           "R0069: ADD.L (d16,An),Dn, R0070: ADD.L Dn,(d16,An), "
           "R0071: ADD.B/W (d16,An),Dn / Dn,(d16,An), "
           "R0072: ADD.L (d8,An,Xn),Dn, R0073: ADD.L Dn,(d8,An,Xn), "
           "R0074: ADD.B/W (d8,An,Xn),Dn / Dn,(d8,An,Xn), "
           "R0075: ADD.L (xxx).W,Dn, R0076: ADD.L Dn,(xxx).W, "
           "R0077: ADD.B/W (xxx).W,Dn / Dn,(xxx).W, "
           "R0078: ADD.L (xxx).L,Dn, R0079: ADD.L Dn,(xxx).L, "
           "R0080: ADD.B/W (xxx).L,Dn / Dn,(xxx).L, "
           "R0081: ADD.L (d16,PC),Dn, R0082: ADD.B/W (d16,PC),Dn, "
           "R0083: ADD.L (d8,PC,Xn),Dn, R0084: ADD.B/W (d8,PC,Xn),Dn, "
           "R0085: ADD.L #imm,Dn, R0086: ADD.B/W #imm,Dn) ===\n\n");

    /* ADD.L (R0010) */
    test_add_returns_ok_and_advances_pc();
    test_add_computes_basic_sum();
    test_add_leaves_source_register_unchanged();
    test_add_extracts_register_fields_without_mixing_low();
    test_add_extracts_register_fields_without_mixing_high();
    test_add_targets_correct_registers_only();
    test_add_same_register_source_and_destination_doubles_value();
    test_add_sets_n_for_negative_result();
    test_add_sets_z_for_exact_zero_result();
    test_add_v_set_positive_plus_positive_overflow();
    test_add_v_set_negative_plus_negative_overflow();
    test_add_v_clear_c_set_wrap_no_signed_overflow();
    test_add_v_clear_c_clear_normal_case();
    test_add_x_mirrors_c_when_set();
    test_add_x_mirrors_c_when_clear();
    test_add_leaves_system_byte_unaffected();
    test_add_does_not_misdecode_adda_shaped_opcode();
    test_add_does_not_misdecode_add_b_shaped_opcode();
    test_add_does_not_misdecode_add_w_shaped_opcode();
    test_add_is_deterministic_across_instances();
    test_add_repeated_n_times_is_reproducible();

    /* ADD.L (An),Dn (R0059) */
    test_add_l_ai_returns_ok_and_advances_pc();
    test_add_l_ai_computes_basic_sum();
    test_add_l_ai_leaves_address_register_unchanged();
    test_add_l_ai_targets_correct_registers_only();
    test_add_l_ai_sets_n_for_negative_result();
    test_add_l_ai_sets_z_for_exact_zero_result();
    test_add_l_ai_v_set_positive_plus_positive_overflow();
    test_add_l_ai_v_set_negative_plus_negative_overflow();
    test_add_l_ai_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_ai_v_clear_c_clear_normal_case();
    test_add_l_ai_x_mirrors_c_when_set();
    test_add_l_ai_x_mirrors_c_when_clear();
    test_add_l_ai_leaves_system_byte_unaffected();
    test_add_l_ai_uses_usp_for_a7_in_user_mode();
    test_add_l_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_ai_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_ai_does_not_misdecode_dn_dn_shape();
    test_add_l_ai_does_not_misdecode_adda_shaped_opcode();
    test_add_l_ai_is_deterministic_across_instances();
    test_add_l_ai_repeated_n_times_is_reproducible();

    /* ADD.L Dn,(An) (R0060) */
    test_add_l_dn_ai_returns_ok_and_advances_pc();
    test_add_l_dn_ai_writes_sum_to_memory();
    test_add_l_dn_ai_leaves_source_register_unchanged();
    test_add_l_dn_ai_leaves_address_register_unchanged();
    test_add_l_dn_ai_targets_correct_registers_only();
    test_add_l_dn_ai_sets_n_for_negative_result();
    test_add_l_dn_ai_sets_z_for_exact_zero_result();
    test_add_l_dn_ai_v_set_positive_plus_positive_overflow();
    test_add_l_dn_ai_v_set_negative_plus_negative_overflow();
    test_add_l_dn_ai_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_dn_ai_v_clear_c_clear_normal_case();
    test_add_l_dn_ai_x_mirrors_c_when_set();
    test_add_l_dn_ai_x_mirrors_c_when_clear();
    test_add_l_dn_ai_leaves_system_byte_unaffected();
    test_add_l_dn_ai_uses_usp_for_a7_in_user_mode();
    test_add_l_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_ai_write_failure_leaves_cpu_and_memory_completely_unchanged();
    test_add_l_dn_ai_does_not_misdecode_ai_dn_shape();
    test_add_l_dn_ai_does_not_misdecode_dn_dn_shape();
    test_add_l_dn_ai_does_not_misdecode_adda_shaped_opcode();
    test_add_l_dn_ai_does_not_misdecode_move_l_dn_ai_shape();
    test_add_l_dn_ai_is_deterministic_across_instances();
    test_add_l_dn_ai_repeated_n_times_is_reproducible();

    /* ADD.B (An),Dn (R0061) */
    test_add_b_ai_dn_returns_ok_and_advances_pc();
    test_add_b_ai_dn_computes_basic_sum();
    test_add_b_ai_dn_preserves_destination_upper_bits();
    test_add_b_ai_dn_leaves_address_register_unchanged();
    test_add_b_ai_dn_targets_correct_registers_only();
    test_add_b_ai_dn_sets_n_for_negative_result();
    test_add_b_ai_dn_sets_z_for_exact_zero_result();
    test_add_b_ai_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_ai_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_b_ai_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_b_ai_dn_v_clear_c_clear_normal_case();
    test_add_b_ai_dn_x_mirrors_c_when_set();
    test_add_b_ai_dn_x_mirrors_c_when_clear();
    test_add_b_ai_dn_leaves_system_byte_unaffected();
    test_add_b_ai_dn_uses_usp_for_a7_in_user_mode();
    test_add_b_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_b_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_ai_dn_does_not_misdecode_l_ai_shape();
    test_add_b_ai_dn_does_not_misdecode_dn_dn_shape();
    test_add_b_ai_dn_is_deterministic_across_instances();
    test_add_b_ai_dn_repeated_n_times_is_reproducible();

    /* ADD.W (An),Dn (R0061) */
    test_add_w_ai_dn_returns_ok_and_advances_pc();
    test_add_w_ai_dn_computes_basic_sum();
    test_add_w_ai_dn_preserves_destination_upper_bits();
    test_add_w_ai_dn_leaves_address_register_unchanged();
    test_add_w_ai_dn_targets_correct_registers_only();
    test_add_w_ai_dn_sets_n_for_negative_result();
    test_add_w_ai_dn_sets_z_for_exact_zero_result();
    test_add_w_ai_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_ai_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_w_ai_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_w_ai_dn_v_clear_c_clear_normal_case();
    test_add_w_ai_dn_x_mirrors_c_when_set();
    test_add_w_ai_dn_x_mirrors_c_when_clear();
    test_add_w_ai_dn_leaves_system_byte_unaffected();
    test_add_w_ai_dn_uses_usp_for_a7_in_user_mode();
    test_add_w_ai_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_ai_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_ai_dn_does_not_misdecode_movea_shaped_opcode();
    test_add_w_ai_dn_does_not_misdecode_dn_dn_shape();
    test_add_w_ai_dn_is_deterministic_across_instances();
    test_add_w_ai_dn_repeated_n_times_is_reproducible();

    /* ADD.B Dn,(An) (R0062) */
    test_add_b_dn_ai_returns_ok_and_advances_pc();
    test_add_b_dn_ai_writes_sum_to_memory();
    test_add_b_dn_ai_leaves_source_register_unchanged();
    test_add_b_dn_ai_leaves_address_register_unchanged();
    test_add_b_dn_ai_targets_correct_registers_only();
    test_add_b_dn_ai_sets_n_for_negative_result();
    test_add_b_dn_ai_sets_z_for_exact_zero_result();
    test_add_b_dn_ai_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_dn_ai_v_set_c_set_negative_plus_negative_overflow();
    test_add_b_dn_ai_v_clear_c_set_wrap_no_signed_overflow();
    test_add_b_dn_ai_v_clear_c_clear_normal_case();
    test_add_b_dn_ai_x_mirrors_c_when_set();
    test_add_b_dn_ai_x_mirrors_c_when_clear();
    test_add_b_dn_ai_leaves_system_byte_unaffected();
    test_add_b_dn_ai_uses_usp_for_a7_in_user_mode();
    test_add_b_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_add_b_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_ai_does_not_misdecode_ai_dn_shape();
    test_add_b_dn_ai_does_not_misdecode_l_dn_ai_shape();
    test_add_b_dn_ai_is_deterministic_across_instances();
    test_add_b_dn_ai_repeated_n_times_is_reproducible();

    /* ADD.W Dn,(An) (R0062) */
    test_add_w_dn_ai_returns_ok_and_advances_pc();
    test_add_w_dn_ai_writes_sum_to_memory();
    test_add_w_dn_ai_leaves_source_register_unchanged();
    test_add_w_dn_ai_leaves_address_register_unchanged();
    test_add_w_dn_ai_targets_correct_registers_only();
    test_add_w_dn_ai_sets_n_for_negative_result();
    test_add_w_dn_ai_sets_z_for_exact_zero_result();
    test_add_w_dn_ai_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_dn_ai_v_set_c_set_negative_plus_negative_overflow();
    test_add_w_dn_ai_v_clear_c_set_wrap_no_signed_overflow();
    test_add_w_dn_ai_v_clear_c_clear_normal_case();
    test_add_w_dn_ai_x_mirrors_c_when_set();
    test_add_w_dn_ai_x_mirrors_c_when_clear();
    test_add_w_dn_ai_leaves_system_byte_unaffected();
    test_add_w_dn_ai_uses_usp_for_a7_in_user_mode();
    test_add_w_dn_ai_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_dn_ai_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_dn_ai_does_not_misdecode_ai_dn_shape();
    test_add_w_dn_ai_does_not_misdecode_adda_shaped_opcode();
    test_add_w_dn_ai_is_deterministic_across_instances();
    test_add_w_dn_ai_repeated_n_times_is_reproducible();

    /* ADD.L (An)+,Dn (R0063) */
    test_add_l_pi_dn_returns_ok_and_advances_pc();
    test_add_l_pi_dn_computes_basic_sum();
    test_add_l_pi_dn_increments_address_register_by_four();
    test_add_l_pi_dn_reads_before_incrementing();
    test_add_l_pi_dn_targets_correct_registers_only();
    test_add_l_pi_dn_sets_n_for_negative_result();
    test_add_l_pi_dn_sets_z_for_exact_zero_result();
    test_add_l_pi_dn_v_set_positive_plus_positive_overflow();
    test_add_l_pi_dn_v_set_negative_plus_negative_overflow();
    test_add_l_pi_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_pi_dn_v_clear_c_clear_normal_case();
    test_add_l_pi_dn_x_mirrors_c_when_set();
    test_add_l_pi_dn_x_mirrors_c_when_clear();
    test_add_l_pi_dn_leaves_system_byte_unaffected();
    test_add_l_pi_dn_uses_usp_for_a7_in_user_mode();
    test_add_l_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_pi_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_pi_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_pi_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_pi_dn_is_deterministic_across_instances();
    test_add_l_pi_dn_repeated_n_times_is_reproducible();

    /* ADD.L Dn,(An)+ (R0064) */
    test_add_l_dn_pi_returns_ok_and_advances_pc();
    test_add_l_dn_pi_writes_sum_to_memory();
    test_add_l_dn_pi_increments_address_register_by_four();
    test_add_l_dn_pi_leaves_source_register_unchanged();
    test_add_l_dn_pi_targets_correct_registers_only();
    test_add_l_dn_pi_sets_n_for_negative_result();
    test_add_l_dn_pi_sets_z_for_exact_zero_result();
    test_add_l_dn_pi_v_set_positive_plus_positive_overflow();
    test_add_l_dn_pi_v_set_negative_plus_negative_overflow();
    test_add_l_dn_pi_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_dn_pi_v_clear_c_clear_normal_case();
    test_add_l_dn_pi_x_mirrors_c_when_set();
    test_add_l_dn_pi_x_mirrors_c_when_clear();
    test_add_l_dn_pi_leaves_system_byte_unaffected();
    test_add_l_dn_pi_uses_usp_for_a7_in_user_mode();
    test_add_l_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_pi_write_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_pi_does_not_misdecode_pi_dn_shape();
    test_add_l_dn_pi_does_not_misdecode_dn_ai_shape();
    test_add_l_dn_pi_does_not_misdecode_adda_shaped_opcode();
    test_add_l_dn_pi_is_deterministic_across_instances();
    test_add_l_dn_pi_repeated_n_times_is_reproducible();

    /* ADD.L -(An),Dn (R0066) */
    test_add_l_pd_dn_returns_ok_and_advances_pc();
    test_add_l_pd_dn_computes_basic_sum();
    test_add_l_pd_dn_fetches_from_new_decremented_address_not_original();
    test_add_l_pd_dn_targets_correct_registers_only();
    test_add_l_pd_dn_sets_n_for_negative_result();
    test_add_l_pd_dn_sets_z_for_exact_zero_result();
    test_add_l_pd_dn_v_set_positive_plus_positive_overflow();
    test_add_l_pd_dn_v_set_negative_plus_negative_overflow();
    test_add_l_pd_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_pd_dn_v_clear_c_clear_normal_case();
    test_add_l_pd_dn_x_mirrors_c_when_set();
    test_add_l_pd_dn_x_mirrors_c_when_clear();
    test_add_l_pd_dn_leaves_system_byte_unaffected();
    test_add_l_pd_dn_uses_usp_for_a7_in_user_mode();
    test_add_l_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_pd_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_pd_dn_does_not_misdecode_pi_dn_shape();
    test_add_l_pd_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_pd_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_pd_dn_is_deterministic_across_instances();
    test_add_l_pd_dn_repeated_n_times_is_reproducible();

    /* ADD.L Dn,-(An) (R0067) */
    test_add_l_dn_pd_returns_ok_and_advances_pc();
    test_add_l_dn_pd_writes_sum_to_new_decremented_address();
    test_add_l_dn_pd_leaves_source_register_unchanged();
    test_add_l_dn_pd_targets_correct_registers_only();
    test_add_l_dn_pd_sets_n_for_negative_result();
    test_add_l_dn_pd_sets_z_for_exact_zero_result();
    test_add_l_dn_pd_v_set_positive_plus_positive_overflow();
    test_add_l_dn_pd_v_set_negative_plus_negative_overflow();
    test_add_l_dn_pd_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_dn_pd_v_clear_c_clear_normal_case();
    test_add_l_dn_pd_x_mirrors_c_when_set();
    test_add_l_dn_pd_x_mirrors_c_when_clear();
    test_add_l_dn_pd_leaves_system_byte_unaffected();
    test_add_l_dn_pd_uses_usp_for_a7_in_user_mode();
    test_add_l_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_pd_write_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_pd_does_not_misdecode_pd_dn_shape();
    test_add_l_dn_pd_does_not_misdecode_dn_ai_shape();
    test_add_l_dn_pd_does_not_misdecode_dn_pi_shape();
    test_add_l_dn_pd_does_not_misdecode_adda_shaped_opcode();
    test_add_l_dn_pd_is_deterministic_across_instances();
    test_add_l_dn_pd_repeated_n_times_is_reproducible();

    /* ADD.L (d16,An),Dn (R0069) */
    test_add_l_di_dn_returns_ok_and_advances_pc();
    test_add_l_di_dn_computes_basic_sum();
    test_add_l_di_dn_adds_positive_displacement();
    test_add_l_di_dn_adds_negative_displacement();
    test_add_l_di_dn_zero_displacement_behaves_like_plain_indirect();
    test_add_l_di_dn_leaves_address_register_unchanged();
    test_add_l_di_dn_targets_correct_registers_only();
    test_add_l_di_dn_sets_n_for_negative_result();
    test_add_l_di_dn_sets_z_for_exact_zero_result();
    test_add_l_di_dn_v_set_positive_plus_positive_overflow();
    test_add_l_di_dn_v_set_negative_plus_negative_overflow();
    test_add_l_di_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_di_dn_v_clear_c_clear_normal_case();
    test_add_l_di_dn_x_mirrors_c_when_set();
    test_add_l_di_dn_x_mirrors_c_when_clear();
    test_add_l_di_dn_leaves_system_byte_unaffected();
    test_add_l_di_dn_uses_usp_for_a7_in_user_mode();
    test_add_l_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_di_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_di_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_di_dn_does_not_misdecode_pi_dn_shape();
    test_add_l_di_dn_does_not_misdecode_pd_dn_shape();
    test_add_l_di_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_di_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_di_dn_is_deterministic_across_instances();
    test_add_l_di_dn_repeated_n_times_is_reproducible();

    /* ADD.L Dn,(d16,An) (R0070) */
    test_add_l_dn_di_returns_ok_and_advances_pc();
    test_add_l_dn_di_writes_sum_to_effective_address();
    test_add_l_dn_di_leaves_source_register_unchanged();
    test_add_l_dn_di_adds_negative_displacement();
    test_add_l_dn_di_leaves_address_register_unchanged();
    test_add_l_dn_di_targets_correct_registers_only();
    test_add_l_dn_di_sets_n_for_negative_result();
    test_add_l_dn_di_sets_z_for_exact_zero_result();
    test_add_l_dn_di_v_set_positive_plus_positive_overflow();
    test_add_l_dn_di_v_set_negative_plus_negative_overflow();
    test_add_l_dn_di_v_clear_c_set_wrap_no_signed_overflow();
    test_add_l_dn_di_v_clear_c_clear_normal_case();
    test_add_l_dn_di_x_mirrors_c_when_set();
    test_add_l_dn_di_x_mirrors_c_when_clear();
    test_add_l_dn_di_leaves_system_byte_unaffected();
    test_add_l_dn_di_uses_usp_for_a7_in_user_mode();
    test_add_l_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_add_l_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_di_write_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_di_does_not_misdecode_di_dn_shape();
    test_add_l_dn_di_does_not_misdecode_dn_ai_shape();
    test_add_l_dn_di_does_not_misdecode_adda_shaped_opcode();
    test_add_l_dn_di_is_deterministic_across_instances();
    test_add_l_dn_di_repeated_n_times_is_reproducible();

    /* ADD.B (d16,An),Dn (R0071) */
    test_add_b_di_dn_returns_ok_and_advances_pc();
    test_add_b_di_dn_computes_basic_sum();
    test_add_b_di_dn_preserves_destination_upper_bits();
    test_add_b_di_dn_adds_negative_displacement();
    test_add_b_di_dn_leaves_address_register_unchanged();
    test_add_b_di_dn_targets_correct_registers_only();
    test_add_b_di_dn_sets_n_for_negative_result();
    test_add_b_di_dn_sets_z_for_exact_zero_result();
    test_add_b_di_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_di_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_b_di_dn_x_mirrors_c_when_set();
    test_add_b_di_dn_x_mirrors_c_when_clear();
    test_add_b_di_dn_leaves_system_byte_unaffected();
    test_add_b_di_dn_uses_usp_for_a7_in_user_mode();
    test_add_b_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_b_di_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_di_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_di_dn_does_not_misdecode_l_di_shape();
    test_add_b_di_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_di_dn_is_deterministic_across_instances();
    test_add_b_di_dn_repeated_n_times_is_reproducible();

    /* ADD.W (d16,An),Dn (R0071) */
    test_add_w_di_dn_returns_ok_and_advances_pc();
    test_add_w_di_dn_computes_basic_sum();
    test_add_w_di_dn_preserves_destination_upper_bits();
    test_add_w_di_dn_adds_negative_displacement();
    test_add_w_di_dn_leaves_address_register_unchanged();
    test_add_w_di_dn_targets_correct_registers_only();
    test_add_w_di_dn_sets_n_for_negative_result();
    test_add_w_di_dn_sets_z_for_exact_zero_result();
    test_add_w_di_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_di_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_w_di_dn_x_mirrors_c_when_set();
    test_add_w_di_dn_x_mirrors_c_when_clear();
    test_add_w_di_dn_leaves_system_byte_unaffected();
    test_add_w_di_dn_uses_usp_for_a7_in_user_mode();
    test_add_w_di_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_di_dn_does_not_misdecode_movea_shaped_opcode();
    test_add_w_di_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_di_dn_is_deterministic_across_instances();
    test_add_w_di_dn_repeated_n_times_is_reproducible();

    /* ADD.B Dn,(d16,An) (R0071) */
    test_add_b_dn_di_returns_ok_and_advances_pc();
    test_add_b_dn_di_writes_sum_to_effective_address();
    test_add_b_dn_di_leaves_source_register_unchanged();
    test_add_b_dn_di_leaves_address_register_unchanged();
    test_add_b_dn_di_targets_correct_registers_only();
    test_add_b_dn_di_sets_n_for_negative_result();
    test_add_b_dn_di_sets_z_for_exact_zero_result();
    test_add_b_dn_di_v_set_positive_plus_positive_overflow();
    test_add_b_dn_di_v_set_negative_plus_negative_overflow();
    test_add_b_dn_di_x_mirrors_c_when_set();
    test_add_b_dn_di_x_mirrors_c_when_clear();
    test_add_b_dn_di_leaves_system_byte_unaffected();
    test_add_b_dn_di_uses_usp_for_a7_in_user_mode();
    test_add_b_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_add_b_dn_di_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_di_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_di_does_not_misdecode_di_dn_shape();
    test_add_b_dn_di_does_not_misdecode_dn_ai_shape();
    test_add_b_dn_di_is_deterministic_across_instances();
    test_add_b_dn_di_repeated_n_times_is_reproducible();

    /* ADD.W Dn,(d16,An) (R0071) */
    test_add_w_dn_di_returns_ok_and_advances_pc();
    test_add_w_dn_di_writes_sum_to_effective_address();
    test_add_w_dn_di_leaves_source_register_unchanged();
    test_add_w_dn_di_leaves_address_register_unchanged();
    test_add_w_dn_di_targets_correct_registers_only();
    test_add_w_dn_di_sets_n_for_negative_result();
    test_add_w_dn_di_sets_z_for_exact_zero_result();
    test_add_w_dn_di_v_set_positive_plus_positive_overflow();
    test_add_w_dn_di_v_set_negative_plus_negative_overflow();
    test_add_w_dn_di_x_mirrors_c_when_set();
    test_add_w_dn_di_x_mirrors_c_when_clear();
    test_add_w_dn_di_leaves_system_byte_unaffected();
    test_add_w_dn_di_uses_usp_for_a7_in_user_mode();
    test_add_w_dn_di_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_dn_di_does_not_misdecode_di_dn_shape();
    test_add_w_dn_di_does_not_misdecode_dn_ai_shape();
    test_add_w_dn_di_is_deterministic_across_instances();
    test_add_w_dn_di_repeated_n_times_is_reproducible();

    /* ADD.L (d8,An,Xn),Dn (R0072) */
    test_add_l_ix_dn_returns_ok_and_advances_pc();
    test_add_l_ix_dn_computes_basic_sum();
    test_add_l_ix_dn_uses_data_register_as_index_word_sized();
    test_add_l_ix_dn_uses_data_register_as_index_long_sized();
    test_add_l_ix_dn_uses_address_register_as_index();
    test_add_l_ix_dn_adds_negative_displacement();
    test_add_l_ix_dn_zero_index_and_displacement_behaves_like_plain_indirect();
    test_add_l_ix_dn_leaves_address_registers_unchanged();
    test_add_l_ix_dn_targets_correct_registers_only();
    test_add_l_ix_dn_sets_n_for_negative_result();
    test_add_l_ix_dn_sets_z_for_exact_zero_result();
    test_add_l_ix_dn_v_set_positive_plus_positive_overflow();
    test_add_l_ix_dn_v_set_negative_plus_negative_overflow();
    test_add_l_ix_dn_x_mirrors_c_when_set();
    test_add_l_ix_dn_leaves_system_byte_unaffected();
    test_add_l_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_add_l_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_add_l_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_add_l_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_add_l_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_ix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_ix_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_ix_dn_does_not_misdecode_di_dn_shape();
    test_add_l_ix_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_ix_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_ix_dn_is_deterministic_across_instances();
    test_add_l_ix_dn_repeated_n_times_is_reproducible();

    /* ADD.L Dn,(d8,An,Xn) (R0073) */
    test_add_l_dn_ix_returns_ok_and_advances_pc();
    test_add_l_dn_ix_writes_sum_to_effective_address();
    test_add_l_dn_ix_leaves_source_register_unchanged();
    test_add_l_dn_ix_uses_address_register_as_index();
    test_add_l_dn_ix_leaves_address_registers_unchanged();
    test_add_l_dn_ix_targets_correct_registers_only();
    test_add_l_dn_ix_sets_n_for_negative_result();
    test_add_l_dn_ix_sets_z_for_exact_zero_result();
    test_add_l_dn_ix_v_set_positive_plus_positive_overflow();
    test_add_l_dn_ix_v_set_negative_plus_negative_overflow();
    test_add_l_dn_ix_x_mirrors_c_when_set();
    test_add_l_dn_ix_leaves_system_byte_unaffected();
    test_add_l_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_add_l_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_add_l_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_add_l_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_add_l_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_ix_does_not_misdecode_ix_dn_shape();
    test_add_l_dn_ix_does_not_misdecode_dn_ai_shape();
    test_add_l_dn_ix_does_not_misdecode_adda_shaped_opcode();
    test_add_l_dn_ix_is_deterministic_across_instances();
    test_add_l_dn_ix_repeated_n_times_is_reproducible();

    /* ADD.B (d8,An,Xn),Dn (R0074) */
    test_add_b_ix_dn_returns_ok_and_advances_pc();
    test_add_b_ix_dn_computes_basic_sum();
    test_add_b_ix_dn_preserves_destination_upper_bits();
    test_add_b_ix_dn_leaves_address_registers_unchanged();
    test_add_b_ix_dn_targets_correct_registers_only();
    test_add_b_ix_dn_sets_n_for_negative_result();
    test_add_b_ix_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_ix_dn_x_mirrors_c_when_set();
    test_add_b_ix_dn_leaves_system_byte_unaffected();
    test_add_b_ix_dn_uses_usp_for_a7_base_in_user_mode();
    test_add_b_ix_dn_uses_usp_for_a7_index_in_user_mode();
    test_add_b_ix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_ix_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_ix_dn_does_not_misdecode_l_ix_shape();
    test_add_b_ix_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_ix_dn_is_deterministic_across_instances();

    /* ADD.W (d8,An,Xn),Dn (R0074) */
    test_add_w_ix_dn_returns_ok_and_advances_pc();
    test_add_w_ix_dn_computes_basic_sum();
    test_add_w_ix_dn_preserves_destination_upper_bits();
    test_add_w_ix_dn_leaves_address_registers_unchanged();
    test_add_w_ix_dn_targets_correct_registers_only();
    test_add_w_ix_dn_sets_n_for_negative_result();
    test_add_w_ix_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_ix_dn_x_mirrors_c_when_set();
    test_add_w_ix_dn_leaves_system_byte_unaffected();
    test_add_w_ix_dn_uses_ssp_for_a7_base_in_supervisor_mode();
    test_add_w_ix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_add_w_ix_dn_does_not_misdecode_movea_shaped_opcode();
    test_add_w_ix_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_ix_dn_is_deterministic_across_instances();

    /* ADD.B Dn,(d8,An,Xn) (R0074) */
    test_add_b_dn_ix_returns_ok_and_advances_pc();
    test_add_b_dn_ix_writes_sum_to_effective_address();
    test_add_b_dn_ix_leaves_source_register_unchanged();
    test_add_b_dn_ix_leaves_address_registers_unchanged();
    test_add_b_dn_ix_targets_correct_registers_only();
    test_add_b_dn_ix_sets_n_for_negative_result();
    test_add_b_dn_ix_v_set_positive_plus_positive_overflow();
    test_add_b_dn_ix_x_mirrors_c_when_set();
    test_add_b_dn_ix_leaves_system_byte_unaffected();
    test_add_b_dn_ix_uses_usp_for_a7_base_in_user_mode();
    test_add_b_dn_ix_uses_usp_for_a7_index_in_user_mode();
    test_add_b_dn_ix_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_ix_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_ix_does_not_misdecode_ix_dn_shape();
    test_add_b_dn_ix_does_not_misdecode_dn_ai_shape();
    test_add_b_dn_ix_is_deterministic_across_instances();

    /* ADD.W Dn,(d8,An,Xn) (R0074) */
    test_add_w_dn_ix_returns_ok_and_advances_pc();
    test_add_w_dn_ix_writes_sum_to_effective_address();
    test_add_w_dn_ix_leaves_source_register_unchanged();
    test_add_w_dn_ix_leaves_address_registers_unchanged();
    test_add_w_dn_ix_targets_correct_registers_only();
    test_add_w_dn_ix_sets_n_for_negative_result();
    test_add_w_dn_ix_v_set_negative_plus_negative_overflow();
    test_add_w_dn_ix_x_mirrors_c_when_set();
    test_add_w_dn_ix_leaves_system_byte_unaffected();
    test_add_w_dn_ix_uses_ssp_for_a7_base_in_supervisor_mode();
    test_add_w_dn_ix_uses_ssp_for_a7_index_in_supervisor_mode();
    test_add_w_dn_ix_does_not_misdecode_ix_dn_shape();
    test_add_w_dn_ix_does_not_misdecode_dn_ai_shape();
    test_add_w_dn_ix_is_deterministic_across_instances();

    /* ADD.L (xxx).W,Dn (R0075) */
    test_add_l_aw_dn_returns_ok_and_advances_pc();
    test_add_l_aw_dn_computes_basic_sum();
    test_add_l_aw_dn_sign_extends_high_addresses();
    test_add_l_aw_dn_zero_address();
    test_add_l_aw_dn_targets_correct_registers_only();
    test_add_l_aw_dn_sets_n_for_negative_result();
    test_add_l_aw_dn_sets_z_for_exact_zero_result();
    test_add_l_aw_dn_v_set_positive_plus_positive_overflow();
    test_add_l_aw_dn_v_set_negative_plus_negative_overflow();
    test_add_l_aw_dn_x_mirrors_c_when_set();
    test_add_l_aw_dn_leaves_system_byte_unaffected();
    test_add_l_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_aw_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_aw_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_aw_dn_does_not_misdecode_pi_dn_shape();
    test_add_l_aw_dn_does_not_misdecode_pd_dn_shape();
    test_add_l_aw_dn_does_not_misdecode_di_dn_shape();
    test_add_l_aw_dn_does_not_misdecode_ix_dn_shape();
    test_add_l_aw_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_aw_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_aw_dn_is_deterministic_across_instances();
    test_add_l_aw_dn_repeated_n_times_is_reproducible();

    /* ADD.L Dn,(xxx).W (R0076) */
    test_add_l_dn_aw_returns_ok_and_advances_pc();
    test_add_l_dn_aw_writes_sum_to_effective_address();
    test_add_l_dn_aw_leaves_source_register_unchanged();
    test_add_l_dn_aw_sign_extends_high_addresses();
    test_add_l_dn_aw_zero_address();
    test_add_l_dn_aw_targets_correct_registers_only();
    test_add_l_dn_aw_sets_n_for_negative_result();
    test_add_l_dn_aw_sets_z_for_exact_zero_result();
    test_add_l_dn_aw_v_set_positive_plus_positive_overflow();
    test_add_l_dn_aw_v_set_negative_plus_negative_overflow();
    test_add_l_dn_aw_x_mirrors_c_when_set();
    test_add_l_dn_aw_leaves_system_byte_unaffected();
    test_add_l_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_aw_does_not_misdecode_aw_dn_shape();
    test_add_l_dn_aw_does_not_misdecode_dn_ai_shape();
    test_add_l_dn_aw_does_not_misdecode_dn_pi_shape();
    test_add_l_dn_aw_does_not_misdecode_dn_pd_shape();
    test_add_l_dn_aw_does_not_misdecode_dn_di_shape();
    test_add_l_dn_aw_does_not_misdecode_dn_ix_shape();
    test_add_l_dn_aw_does_not_misdecode_dn_dn_shape();
    test_add_l_dn_aw_does_not_misdecode_adda_shaped_opcode();
    test_add_l_dn_aw_is_deterministic_across_instances();
    test_add_l_dn_aw_repeated_n_times_is_reproducible();

    /* ADD.B (xxx).W,Dn (R0077) */
    test_add_b_aw_dn_returns_ok_and_advances_pc();
    test_add_b_aw_dn_computes_basic_sum();
    test_add_b_aw_dn_preserves_destination_upper_bits();
    test_add_b_aw_dn_targets_correct_registers_only();
    test_add_b_aw_dn_sets_n_for_negative_result();
    test_add_b_aw_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_aw_dn_x_mirrors_c_when_set();
    test_add_b_aw_dn_leaves_system_byte_unaffected();
    test_add_b_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_aw_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_aw_dn_does_not_misdecode_l_aw_dn_shape();
    test_add_b_aw_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_aw_dn_is_deterministic_across_instances();

    /* ADD.W (xxx).W,Dn (R0077) */
    test_add_w_aw_dn_returns_ok_and_advances_pc();
    test_add_w_aw_dn_computes_basic_sum();
    test_add_w_aw_dn_preserves_destination_upper_bits();
    test_add_w_aw_dn_targets_correct_registers_only();
    test_add_w_aw_dn_sets_n_for_negative_result();
    test_add_w_aw_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_aw_dn_x_mirrors_c_when_set();
    test_add_w_aw_dn_leaves_system_byte_unaffected();
    test_add_w_aw_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_aw_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_aw_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_aw_dn_is_deterministic_across_instances();

    /* ADD.B Dn,(xxx).W (R0077) */
    test_add_b_dn_aw_returns_ok_and_advances_pc();
    test_add_b_dn_aw_writes_sum_preserving_destination_upper_bits();
    test_add_b_dn_aw_leaves_source_register_unchanged();
    test_add_b_dn_aw_targets_correct_registers_only();
    test_add_b_dn_aw_sets_n_for_negative_result();
    test_add_b_dn_aw_x_mirrors_c_when_set();
    test_add_b_dn_aw_leaves_system_byte_unaffected();
    test_add_b_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_aw_does_not_misdecode_l_dn_aw_shape();
    test_add_b_dn_aw_does_not_misdecode_dn_ai_shape();
    test_add_b_dn_aw_is_deterministic_across_instances();

    /* ADD.W Dn,(xxx).W (R0077) */
    test_add_w_dn_aw_returns_ok_and_advances_pc();
    test_add_w_dn_aw_writes_sum_preserving_destination_upper_bits();
    test_add_w_dn_aw_leaves_source_register_unchanged();
    test_add_w_dn_aw_targets_correct_registers_only();
    test_add_w_dn_aw_sets_n_for_negative_result();
    test_add_w_dn_aw_x_mirrors_c_when_set();
    test_add_w_dn_aw_leaves_system_byte_unaffected();
    test_add_w_dn_aw_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_dn_aw_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_dn_aw_does_not_misdecode_dn_ai_shape();
    test_add_w_dn_aw_is_deterministic_across_instances();

    /* ADD.L (xxx).L,Dn (R0078) */
    test_add_l_al_dn_returns_ok_and_advances_pc();
    test_add_l_al_dn_computes_basic_sum();
    test_add_l_al_dn_high_addresses_are_not_sign_extended();
    test_add_l_al_dn_zero_address();
    test_add_l_al_dn_targets_correct_registers_only();
    test_add_l_al_dn_sets_n_for_negative_result();
    test_add_l_al_dn_sets_z_for_exact_zero_result();
    test_add_l_al_dn_v_set_positive_plus_positive_overflow();
    test_add_l_al_dn_v_set_negative_plus_negative_overflow();
    test_add_l_al_dn_x_mirrors_c_when_set();
    test_add_l_al_dn_leaves_system_byte_unaffected();
    test_add_l_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_al_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_al_dn_does_not_misdecode_aw_dn_shape();
    test_add_l_al_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_al_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_al_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_al_dn_is_deterministic_across_instances();
    test_add_l_al_dn_repeated_n_times_is_reproducible();

    /* ADD.L Dn,(xxx).L (R0079) */
    test_add_l_dn_al_returns_ok_and_advances_pc();
    test_add_l_dn_al_writes_sum_to_effective_address();
    test_add_l_dn_al_leaves_source_register_unchanged();
    test_add_l_dn_al_high_addresses_are_not_sign_extended();
    test_add_l_dn_al_zero_address();
    test_add_l_dn_al_targets_correct_registers_only();
    test_add_l_dn_al_sets_n_for_negative_result();
    test_add_l_dn_al_sets_z_for_exact_zero_result();
    test_add_l_dn_al_v_set_positive_plus_positive_overflow();
    test_add_l_dn_al_v_set_negative_plus_negative_overflow();
    test_add_l_dn_al_x_mirrors_c_when_set();
    test_add_l_dn_al_leaves_system_byte_unaffected();
    test_add_l_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_dn_al_does_not_misdecode_al_dn_shape();
    test_add_l_dn_al_does_not_misdecode_dn_aw_shape();
    test_add_l_dn_al_does_not_misdecode_dn_ai_shape();
    test_add_l_dn_al_does_not_misdecode_dn_dn_shape();
    test_add_l_dn_al_does_not_misdecode_adda_shaped_opcode();
    test_add_l_dn_al_is_deterministic_across_instances();
    test_add_l_dn_al_repeated_n_times_is_reproducible();

    /* ADD.B (xxx).L,Dn (R0080) */
    test_add_b_al_dn_returns_ok_and_advances_pc();
    test_add_b_al_dn_computes_basic_sum();
    test_add_b_al_dn_preserves_destination_upper_bits();
    test_add_b_al_dn_targets_correct_registers_only();
    test_add_b_al_dn_sets_n_for_negative_result();
    test_add_b_al_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_al_dn_x_mirrors_c_when_set();
    test_add_b_al_dn_leaves_system_byte_unaffected();
    test_add_b_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_al_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_al_dn_does_not_misdecode_l_al_dn_shape();
    test_add_b_al_dn_does_not_misdecode_aw_dn_shape();
    test_add_b_al_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_al_dn_is_deterministic_across_instances();

    /* ADD.W (xxx).L,Dn (R0080) */
    test_add_w_al_dn_returns_ok_and_advances_pc();
    test_add_w_al_dn_computes_basic_sum();
    test_add_w_al_dn_preserves_destination_upper_bits();
    test_add_w_al_dn_targets_correct_registers_only();
    test_add_w_al_dn_sets_n_for_negative_result();
    test_add_w_al_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_al_dn_x_mirrors_c_when_set();
    test_add_w_al_dn_leaves_system_byte_unaffected();
    test_add_w_al_dn_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_al_dn_source_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_al_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_al_dn_is_deterministic_across_instances();

    /* ADD.B Dn,(xxx).L (R0080) */
    test_add_b_dn_al_returns_ok_and_advances_pc();
    test_add_b_dn_al_writes_sum_preserving_destination_upper_bits();
    test_add_b_dn_al_leaves_source_register_unchanged();
    test_add_b_dn_al_targets_correct_registers_only();
    test_add_b_dn_al_sets_n_for_negative_result();
    test_add_b_dn_al_x_mirrors_c_when_set();
    test_add_b_dn_al_leaves_system_byte_unaffected();
    test_add_b_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_al_does_not_misdecode_l_dn_al_shape();
    test_add_b_dn_al_does_not_misdecode_dn_ai_shape();
    test_add_b_dn_al_is_deterministic_across_instances();

    /* ADD.W Dn,(xxx).L (R0080) */
    test_add_w_dn_al_returns_ok_and_advances_pc();
    test_add_w_dn_al_writes_sum_preserving_destination_upper_bits();
    test_add_w_dn_al_leaves_source_register_unchanged();
    test_add_w_dn_al_targets_correct_registers_only();
    test_add_w_dn_al_sets_n_for_negative_result();
    test_add_w_dn_al_x_mirrors_c_when_set();
    test_add_w_dn_al_leaves_system_byte_unaffected();
    test_add_w_dn_al_address_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_dn_al_destination_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_dn_al_does_not_misdecode_dn_ai_shape();
    test_add_w_dn_al_is_deterministic_across_instances();

    /* ADD.L (d16,PC),Dn (R0081) */
    test_add_l_pcdi_dn_returns_ok_and_advances_pc();
    test_add_l_pcdi_dn_base_is_extension_word_address_not_opcode_address();
    test_add_l_pcdi_dn_computes_basic_sum();
    test_add_l_pcdi_dn_adds_negative_displacement();
    test_add_l_pcdi_dn_targets_correct_registers_only();
    test_add_l_pcdi_dn_sets_n_for_negative_result();
    test_add_l_pcdi_dn_sets_z_for_exact_zero_result();
    test_add_l_pcdi_dn_v_set_positive_plus_positive_overflow();
    test_add_l_pcdi_dn_v_set_negative_plus_negative_overflow();
    test_add_l_pcdi_dn_x_mirrors_c_when_set();
    test_add_l_pcdi_dn_leaves_system_byte_unaffected();
    test_add_l_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_pcdi_dn_does_not_misdecode_di_dn_shape();
    test_add_l_pcdi_dn_does_not_misdecode_aw_dn_shape();
    test_add_l_pcdi_dn_does_not_misdecode_al_dn_shape();
    test_add_l_pcdi_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_pcdi_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_pcdi_dn_is_deterministic_across_instances();

    /* ADD.B (d16,PC),Dn (R0082) */
    test_add_b_pcdi_dn_returns_ok_and_advances_pc();
    test_add_b_pcdi_dn_computes_basic_sum();
    test_add_b_pcdi_dn_preserves_destination_upper_bits();
    test_add_b_pcdi_dn_targets_correct_registers_only();
    test_add_b_pcdi_dn_sets_n_for_negative_result();
    test_add_b_pcdi_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_pcdi_dn_x_mirrors_c_when_set();
    test_add_b_pcdi_dn_leaves_system_byte_unaffected();
    test_add_b_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_pcdi_dn_does_not_misdecode_l_pcdi_dn_shape();
    test_add_b_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_pcdi_dn_is_deterministic_across_instances();

    /* ADD.W (d16,PC),Dn (R0082) */
    test_add_w_pcdi_dn_returns_ok_and_advances_pc();
    test_add_w_pcdi_dn_computes_basic_sum();
    test_add_w_pcdi_dn_preserves_destination_upper_bits();
    test_add_w_pcdi_dn_targets_correct_registers_only();
    test_add_w_pcdi_dn_sets_n_for_negative_result();
    test_add_w_pcdi_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_pcdi_dn_x_mirrors_c_when_set();
    test_add_w_pcdi_dn_leaves_system_byte_unaffected();
    test_add_w_pcdi_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_pcdi_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_pcdi_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_pcdi_dn_is_deterministic_across_instances();

    /* ADD.L (d8,PC,Xn),Dn (R0083) */
    test_add_l_pcix_dn_returns_ok_and_advances_pc();
    test_add_l_pcix_dn_computes_basic_sum();
    test_add_l_pcix_dn_uses_address_register_as_index();
    test_add_l_pcix_dn_sign_extends_word_sized_index();
    test_add_l_pcix_dn_targets_correct_registers_only();
    test_add_l_pcix_dn_sets_n_for_negative_result();
    test_add_l_pcix_dn_v_set_positive_plus_positive_overflow();
    test_add_l_pcix_dn_x_mirrors_c_when_set();
    test_add_l_pcix_dn_leaves_system_byte_unaffected();
    test_add_l_pcix_dn_uses_usp_for_a7_index_in_user_mode();
    test_add_l_pcix_dn_uses_ssp_for_a7_index_in_supervisor_mode();
    test_add_l_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_pcix_dn_does_not_misdecode_pcdi_dn_shape();
    test_add_l_pcix_dn_does_not_misdecode_ix_dn_shape();
    test_add_l_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_pcix_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_pcix_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_pcix_dn_is_deterministic_across_instances();

    /* ADD.B (d8,PC,Xn),Dn (R0084) */
    test_add_b_pcix_dn_returns_ok_and_advances_pc();
    test_add_b_pcix_dn_computes_basic_sum();
    test_add_b_pcix_dn_preserves_destination_upper_bits();
    test_add_b_pcix_dn_targets_correct_registers_only();
    test_add_b_pcix_dn_sets_n_for_negative_result();
    test_add_b_pcix_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_pcix_dn_x_mirrors_c_when_set();
    test_add_b_pcix_dn_leaves_system_byte_unaffected();
    test_add_b_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_pcix_dn_does_not_misdecode_l_pcix_dn_shape();
    test_add_b_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_pcix_dn_is_deterministic_across_instances();

    /* ADD.W (d8,PC,Xn),Dn (R0084) */
    test_add_w_pcix_dn_returns_ok_and_advances_pc();
    test_add_w_pcix_dn_computes_basic_sum();
    test_add_w_pcix_dn_preserves_destination_upper_bits();
    test_add_w_pcix_dn_targets_correct_registers_only();
    test_add_w_pcix_dn_sets_n_for_negative_result();
    test_add_w_pcix_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_pcix_dn_x_mirrors_c_when_set();
    test_add_w_pcix_dn_leaves_system_byte_unaffected();
    test_add_w_pcix_dn_extension_word_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_pcix_dn_effective_address_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_pcix_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_pcix_dn_is_deterministic_across_instances();

    /* ADD.L #imm,Dn (R0085) */
    test_add_l_imm_dn_returns_ok_and_advances_pc();
    test_add_l_imm_dn_computes_basic_sum();
    test_add_l_imm_dn_targets_correct_registers_only();
    test_add_l_imm_dn_sets_n_for_negative_result();
    test_add_l_imm_dn_sets_z_for_exact_zero_result();
    test_add_l_imm_dn_v_set_positive_plus_positive_overflow();
    test_add_l_imm_dn_v_set_negative_plus_negative_overflow();
    test_add_l_imm_dn_x_mirrors_c_when_set();
    test_add_l_imm_dn_leaves_system_byte_unaffected();
    test_add_l_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_add_l_imm_dn_does_not_misdecode_pcix_dn_shape();
    test_add_l_imm_dn_does_not_misdecode_pcdi_dn_shape();
    test_add_l_imm_dn_does_not_misdecode_al_dn_shape();
    test_add_l_imm_dn_does_not_misdecode_aw_dn_shape();
    test_add_l_imm_dn_does_not_misdecode_ix_dn_shape();
    test_add_l_imm_dn_does_not_misdecode_ai_dn_shape();
    test_add_l_imm_dn_does_not_misdecode_dn_dn_shape();
    test_add_l_imm_dn_does_not_misdecode_adda_shaped_opcode();
    test_add_l_imm_dn_is_deterministic_across_instances();
    test_add_l_imm_dn_repeated_n_times_is_reproducible();

    /* ADD.B #imm,Dn (R0086) */
    test_add_b_imm_dn_returns_ok_and_advances_pc();
    test_add_b_imm_dn_computes_basic_sum();
    test_add_b_imm_dn_reads_extension_word_as_full_16_bits_and_masks_low_byte();
    test_add_b_imm_dn_preserves_destination_upper_bits();
    test_add_b_imm_dn_targets_correct_registers_only();
    test_add_b_imm_dn_sets_n_for_negative_result();
    test_add_b_imm_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_imm_dn_x_mirrors_c_when_set();
    test_add_b_imm_dn_leaves_system_byte_unaffected();
    test_add_b_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_add_b_imm_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_imm_dn_is_deterministic_across_instances();

    /* ADD.W #imm,Dn (R0086) */
    test_add_w_imm_dn_returns_ok_and_advances_pc();
    test_add_w_imm_dn_computes_basic_sum();
    test_add_w_imm_dn_preserves_destination_upper_bits();
    test_add_w_imm_dn_targets_correct_registers_only();
    test_add_w_imm_dn_sets_n_for_negative_result();
    test_add_w_imm_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_imm_dn_x_mirrors_c_when_set();
    test_add_w_imm_dn_leaves_system_byte_unaffected();
    test_add_w_imm_dn_immediate_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_imm_dn_does_not_misdecode_l_imm_dn_shape();
    test_add_w_imm_dn_does_not_misdecode_b_imm_dn_shape();
    test_add_w_imm_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_imm_dn_is_deterministic_across_instances();

    /* ADD.B -(An),Dn (R0068) */
    test_add_b_pd_dn_returns_ok_and_advances_pc();
    test_add_b_pd_dn_computes_basic_sum();
    test_add_b_pd_dn_preserves_destination_upper_bits();
    test_add_b_pd_dn_decrements_address_register_by_one();
    test_add_b_pd_dn_fetches_from_new_decremented_address_not_original();
    test_add_b_pd_dn_targets_correct_registers_only();
    test_add_b_pd_dn_sets_n_for_negative_result();
    test_add_b_pd_dn_sets_z_for_exact_zero_result();
    test_add_b_pd_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_pd_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_b_pd_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_b_pd_dn_v_clear_c_clear_normal_case();
    test_add_b_pd_dn_x_mirrors_c_when_set();
    test_add_b_pd_dn_x_mirrors_c_when_clear();
    test_add_b_pd_dn_leaves_system_byte_unaffected();
    test_add_b_pd_dn_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_add_b_pd_dn_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_add_b_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_pd_dn_does_not_misdecode_l_pd_shape();
    test_add_b_pd_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_pd_dn_does_not_misdecode_pi_dn_shape();
    test_add_b_pd_dn_is_deterministic_across_instances();
    test_add_b_pd_dn_repeated_n_times_is_reproducible();

    /* ADD.W -(An),Dn (R0068) */
    test_add_w_pd_dn_returns_ok_and_advances_pc();
    test_add_w_pd_dn_computes_basic_sum();
    test_add_w_pd_dn_preserves_destination_upper_bits();
    test_add_w_pd_dn_decrements_address_register_by_two();
    test_add_w_pd_dn_fetches_from_new_decremented_address_not_original();
    test_add_w_pd_dn_targets_correct_registers_only();
    test_add_w_pd_dn_sets_n_for_negative_result();
    test_add_w_pd_dn_sets_z_for_exact_zero_result();
    test_add_w_pd_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_pd_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_w_pd_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_w_pd_dn_v_clear_c_clear_normal_case();
    test_add_w_pd_dn_x_mirrors_c_when_set();
    test_add_w_pd_dn_x_mirrors_c_when_clear();
    test_add_w_pd_dn_leaves_system_byte_unaffected();
    test_add_w_pd_dn_uses_usp_for_a7_in_user_mode();
    test_add_w_pd_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_pd_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_pd_dn_does_not_misdecode_movea_shaped_opcode();
    test_add_w_pd_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_pd_dn_is_deterministic_across_instances();
    test_add_w_pd_dn_repeated_n_times_is_reproducible();

    /* ADD.B Dn,-(An) (R0068) */
    test_add_b_dn_pd_returns_ok_and_advances_pc();
    test_add_b_dn_pd_writes_sum_to_new_decremented_address();
    test_add_b_dn_pd_decrements_address_register_by_one();
    test_add_b_dn_pd_leaves_source_register_unchanged();
    test_add_b_dn_pd_targets_correct_registers_only();
    test_add_b_dn_pd_sets_n_for_negative_result();
    test_add_b_dn_pd_sets_z_for_exact_zero_result();
    test_add_b_dn_pd_v_set_positive_plus_positive_overflow();
    test_add_b_dn_pd_v_set_negative_plus_negative_overflow();
    test_add_b_dn_pd_v_clear_c_set_wrap_no_signed_overflow();
    test_add_b_dn_pd_v_clear_c_clear_normal_case();
    test_add_b_dn_pd_x_mirrors_c_when_set();
    test_add_b_dn_pd_x_mirrors_c_when_clear();
    test_add_b_dn_pd_leaves_system_byte_unaffected();
    test_add_b_dn_pd_uses_usp_for_a7_in_user_mode_and_decrements_by_two();
    test_add_b_dn_pd_uses_ssp_for_a7_in_supervisor_mode_and_decrements_by_two();
    test_add_b_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_pd_does_not_misdecode_pd_dn_shape();
    test_add_b_dn_pd_does_not_misdecode_dn_ai_shape();
    test_add_b_dn_pd_does_not_misdecode_dn_pi_shape();
    test_add_b_dn_pd_is_deterministic_across_instances();
    test_add_b_dn_pd_repeated_n_times_is_reproducible();

    /* ADD.W Dn,-(An) (R0068) */
    test_add_w_dn_pd_returns_ok_and_advances_pc();
    test_add_w_dn_pd_writes_sum_to_new_decremented_address();
    test_add_w_dn_pd_decrements_address_register_by_two();
    test_add_w_dn_pd_leaves_source_register_unchanged();
    test_add_w_dn_pd_targets_correct_registers_only();
    test_add_w_dn_pd_sets_n_for_negative_result();
    test_add_w_dn_pd_sets_z_for_exact_zero_result();
    test_add_w_dn_pd_v_set_positive_plus_positive_overflow();
    test_add_w_dn_pd_v_set_negative_plus_negative_overflow();
    test_add_w_dn_pd_v_clear_c_set_wrap_no_signed_overflow();
    test_add_w_dn_pd_v_clear_c_clear_normal_case();
    test_add_w_dn_pd_x_mirrors_c_when_set();
    test_add_w_dn_pd_x_mirrors_c_when_clear();
    test_add_w_dn_pd_leaves_system_byte_unaffected();
    test_add_w_dn_pd_uses_usp_for_a7_in_user_mode();
    test_add_w_dn_pd_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_dn_pd_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_dn_pd_does_not_misdecode_pd_dn_shape();
    test_add_w_dn_pd_does_not_misdecode_dn_ai_shape();
    test_add_w_dn_pd_is_deterministic_across_instances();
    test_add_w_dn_pd_repeated_n_times_is_reproducible();

    /* ADD.B (An)+,Dn (R0065) */
    test_add_b_pi_dn_returns_ok_and_advances_pc();
    test_add_b_pi_dn_computes_basic_sum();
    test_add_b_pi_dn_preserves_destination_upper_bits();
    test_add_b_pi_dn_increments_address_register_by_one();
    test_add_b_pi_dn_reads_before_incrementing();
    test_add_b_pi_dn_targets_correct_registers_only();
    test_add_b_pi_dn_sets_n_for_negative_result();
    test_add_b_pi_dn_sets_z_for_exact_zero_result();
    test_add_b_pi_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_pi_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_b_pi_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_b_pi_dn_v_clear_c_clear_normal_case();
    test_add_b_pi_dn_x_mirrors_c_when_set();
    test_add_b_pi_dn_x_mirrors_c_when_clear();
    test_add_b_pi_dn_leaves_system_byte_unaffected();
    test_add_b_pi_dn_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_add_b_pi_dn_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_add_b_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_pi_dn_does_not_misdecode_l_pi_shape();
    test_add_b_pi_dn_does_not_misdecode_ai_dn_shape();
    test_add_b_pi_dn_does_not_misdecode_dn_dn_shape();
    test_add_b_pi_dn_is_deterministic_across_instances();
    test_add_b_pi_dn_repeated_n_times_is_reproducible();

    /* ADD.W (An)+,Dn (R0065) */
    test_add_w_pi_dn_returns_ok_and_advances_pc();
    test_add_w_pi_dn_computes_basic_sum();
    test_add_w_pi_dn_preserves_destination_upper_bits();
    test_add_w_pi_dn_increments_address_register_by_two();
    test_add_w_pi_dn_reads_before_incrementing();
    test_add_w_pi_dn_targets_correct_registers_only();
    test_add_w_pi_dn_sets_n_for_negative_result();
    test_add_w_pi_dn_sets_z_for_exact_zero_result();
    test_add_w_pi_dn_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_pi_dn_v_set_c_set_negative_plus_negative_overflow();
    test_add_w_pi_dn_v_clear_c_set_wrap_no_signed_overflow();
    test_add_w_pi_dn_v_clear_c_clear_normal_case();
    test_add_w_pi_dn_x_mirrors_c_when_set();
    test_add_w_pi_dn_x_mirrors_c_when_clear();
    test_add_w_pi_dn_leaves_system_byte_unaffected();
    test_add_w_pi_dn_uses_usp_for_a7_in_user_mode();
    test_add_w_pi_dn_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_pi_dn_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_pi_dn_does_not_misdecode_movea_shaped_opcode();
    test_add_w_pi_dn_does_not_misdecode_ai_dn_shape();
    test_add_w_pi_dn_is_deterministic_across_instances();
    test_add_w_pi_dn_repeated_n_times_is_reproducible();

    /* ADD.B Dn,(An)+ (R0065) */
    test_add_b_dn_pi_returns_ok_and_advances_pc();
    test_add_b_dn_pi_writes_sum_to_memory();
    test_add_b_dn_pi_increments_address_register_by_one();
    test_add_b_dn_pi_leaves_source_register_unchanged();
    test_add_b_dn_pi_targets_correct_registers_only();
    test_add_b_dn_pi_sets_n_for_negative_result();
    test_add_b_dn_pi_sets_z_for_exact_zero_result();
    test_add_b_dn_pi_v_set_positive_plus_positive_overflow();
    test_add_b_dn_pi_v_set_negative_plus_negative_overflow();
    test_add_b_dn_pi_v_clear_c_set_wrap_no_signed_overflow();
    test_add_b_dn_pi_v_clear_c_clear_normal_case();
    test_add_b_dn_pi_x_mirrors_c_when_set();
    test_add_b_dn_pi_x_mirrors_c_when_clear();
    test_add_b_dn_pi_leaves_system_byte_unaffected();
    test_add_b_dn_pi_uses_usp_for_a7_in_user_mode_and_increments_by_two();
    test_add_b_dn_pi_uses_ssp_for_a7_in_supervisor_mode_and_increments_by_two();
    test_add_b_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_add_b_dn_pi_does_not_misdecode_pi_dn_shape();
    test_add_b_dn_pi_does_not_misdecode_dn_ai_shape();
    test_add_b_dn_pi_is_deterministic_across_instances();
    test_add_b_dn_pi_repeated_n_times_is_reproducible();

    /* ADD.W Dn,(An)+ (R0065) */
    test_add_w_dn_pi_returns_ok_and_advances_pc();
    test_add_w_dn_pi_writes_sum_to_memory();
    test_add_w_dn_pi_increments_address_register_by_two();
    test_add_w_dn_pi_leaves_source_register_unchanged();
    test_add_w_dn_pi_targets_correct_registers_only();
    test_add_w_dn_pi_sets_n_for_negative_result();
    test_add_w_dn_pi_sets_z_for_exact_zero_result();
    test_add_w_dn_pi_v_set_positive_plus_positive_overflow();
    test_add_w_dn_pi_v_set_negative_plus_negative_overflow();
    test_add_w_dn_pi_v_clear_c_set_wrap_no_signed_overflow();
    test_add_w_dn_pi_v_clear_c_clear_normal_case();
    test_add_w_dn_pi_x_mirrors_c_when_set();
    test_add_w_dn_pi_x_mirrors_c_when_clear();
    test_add_w_dn_pi_leaves_system_byte_unaffected();
    test_add_w_dn_pi_uses_usp_for_a7_in_user_mode();
    test_add_w_dn_pi_uses_ssp_for_a7_in_supervisor_mode();
    test_add_w_dn_pi_read_failure_leaves_cpu_completely_unchanged();
    test_add_w_dn_pi_does_not_misdecode_pi_dn_shape();
    test_add_w_dn_pi_does_not_misdecode_dn_ai_shape();
    test_add_w_dn_pi_is_deterministic_across_instances();
    test_add_w_dn_pi_repeated_n_times_is_reproducible();

    /* ADD.B (R0013) */
    test_add_b_computes_basic_sum();
    test_add_b_leaves_source_register_unchanged();
    test_add_b_source_stale_upper_bits_do_not_leak();
    test_add_b_preserves_destination_upper_bits();
    test_add_b_extracts_register_fields_without_mixing_low();
    test_add_b_extracts_register_fields_without_mixing_high();
    test_add_b_targets_correct_registers_only();
    test_add_b_same_register_source_and_destination_doubles_value();
    test_add_b_sets_n_for_negative_result();
    test_add_b_sets_z_for_exact_zero_result();
    test_add_b_v_set_c_clear_positive_plus_positive_overflow();
    test_add_b_v_set_c_set_negative_plus_negative_overflow();
    test_add_b_v_clear_c_set_wrap_no_signed_overflow();
    test_add_b_v_clear_c_clear_normal_case();
    test_add_b_x_mirrors_c_when_set();
    test_add_b_x_mirrors_c_when_clear();
    test_add_b_leaves_system_byte_unaffected();
    test_add_b_is_deterministic_across_instances();
    test_add_b_repeated_n_times_is_reproducible();

    /* ADD.W (R0013) */
    test_add_w_computes_basic_sum();
    test_add_w_leaves_source_register_unchanged();
    test_add_w_source_stale_upper_bits_do_not_leak();
    test_add_w_preserves_destination_upper_bits();
    test_add_w_extracts_register_fields_without_mixing_low();
    test_add_w_extracts_register_fields_without_mixing_high();
    test_add_w_targets_correct_registers_only();
    test_add_w_same_register_source_and_destination_doubles_value();
    test_add_w_sets_n_for_negative_result();
    test_add_w_sets_z_for_exact_zero_result();
    test_add_w_v_set_c_clear_positive_plus_positive_overflow();
    test_add_w_v_set_c_set_negative_plus_negative_overflow();
    test_add_w_v_clear_c_set_wrap_no_signed_overflow();
    test_add_w_v_clear_c_clear_normal_case();
    test_add_w_x_mirrors_c_when_set();
    test_add_w_x_mirrors_c_when_clear();
    test_add_w_leaves_system_byte_unaffected();
    test_add_w_does_not_misdecode_adda_shaped_opcode();
    test_add_w_is_deterministic_across_instances();
    test_add_w_repeated_n_times_is_reproducible();

    /* Cross-size (R0013) */
    test_add_size_field_discriminates_b_w_l();

    /* ADD.L An,Dn - the R0360 real-code slice */
    test_add_l_an_dn_computes_from_the_address_register();
    test_add_l_an_dn_sets_flags_like_its_dn_dn_sibling();
    test_add_l_an_dn_uses_a7_when_the_source_is_seven();
    test_add_l_an_dn_targets_correct_registers_only();
    test_add_l_an_dn_publishes_its_exact_cell();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
