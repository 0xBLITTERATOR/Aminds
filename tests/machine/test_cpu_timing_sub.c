/*
 * test_cpu_timing_sub.c
 *
 * Host-Side Automated Validation for R0329 (Machine Timing milestone,
 * data-rollout batch B3): the 78 SUB.B/W/L and SUBA.W/L dispatch rows
 * of Table 8-4's "SUB" row (the M68000 User's Manual's Standard
 * Instruction timing table, transcribed in R0325's Research record,
 * finding F-10), composed with Table 8-1's Effective Address
 * Calculation Times per Section 8's own "+" rule.
 *
 * Table 8-4's own printed SUB row is identical to its ADD/ADDA row
 * (same base cells, same ** register-direct/immediate Long-size bump)
 * - confirmed by direct comparison of both rows' own printed text, not
 * assumed by mnemonic analogy. The composition mechanism, the **
 * bump's own reading (bumped base, THEN Table 8-1's EA time still
 * added on top - verified at R0328 against handle_add_l_dn_dn and
 * handle_add_l_imm_dn's own real access counts), and the opcode
 * encoding convention (the register operand - Dn for SUB, An for SUBA
 * - is always at bits 11-9, the EA's own register always at bits 2-0,
 * regardless of direction) are all inherited from R0328 UNCHANGED and
 * were re-verified directly against SUB's own handler code
 * (handle_sub_b_ai_dn, handle_sub_b_dn_ai, handle_sub_b_dn_pd,
 * handle_sub_b_dn_aw, handle_suba_w_ai) before this file was written,
 * so this suite's first run needed no correction.
 *
 * NULL/uninitialized-argument handling, opcode value correctness (the
 * actual difference computed, the CCR effects) and PC advancement are
 * already fully covered by test_cpu_sub.c - not duplicated here.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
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

static void test_sub_b_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9010u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_ai_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_ai_dn publishes 8(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_sub_b_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9039u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_al_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_al_dn publishes 16(4/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_sub_b_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9038u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_aw_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_aw_dn publishes 12(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_sub_b_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_di_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_di_dn publishes 12(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_sub_b_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9110u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_ai executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_b_dn_ai publishes 12(2/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_sub_b_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9139u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_al executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_b_dn_al publishes 20(4/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(al)");
}

static void test_sub_b_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9138u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_aw executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_b_dn_aw publishes 16(3/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_sub_b_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9128u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_di executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_b_dn_di publishes 16(3/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(di)");
}

static void test_sub_b_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x9000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_dn_dn publishes 4(1/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_sub_b_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9130u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_ix executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_b_dn_ix publishes 18(3/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_sub_b_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9120u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_pd executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_b_dn_pd publishes 14(2/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_sub_b_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9118u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_pi executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_b_dn_pi publishes 12(2/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_sub_b_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x903Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_imm_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_imm_dn publishes 8(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_sub_b_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_ix_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_ix_dn publishes 14(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_sub_b_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x903Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_pcdi_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_pcdi_dn publishes 12(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_sub_b_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x903Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_pcix_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_pcix_dn publishes 14(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_sub_b_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_pd_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_pd_dn publishes 10(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_sub_b_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_b_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_pi_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_b_pi_dn publishes 8(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_sub_l_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9090u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_ai_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_ai_dn publishes 14(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_sub_l_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x90B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_al_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_al_dn publishes 22(5/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_sub_l_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x90B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_aw_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_aw_dn publishes 18(4/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_sub_l_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_di_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_di_dn publishes 18(4/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_sub_l_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9190u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_ai executes");
    /* Table 8-4 SUB op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "sub_l_dn_ai publishes 20(3/2) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_sub_l_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x91B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_al executes");
    /* Table 8-4 SUB op Dn,<M> base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "sub_l_dn_al publishes 28(5/2) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(al)");
}

static void test_sub_l_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x91B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_aw executes");
    /* Table 8-4 SUB op Dn,<M> base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "sub_l_dn_aw publishes 24(4/2) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_sub_l_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_di executes");
    /* Table 8-4 SUB op Dn,<M> base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "sub_l_dn_di publishes 24(4/2) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(di)");
}

static void test_sub_l_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x9080u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_dn_dn publishes 8(1/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_sub_l_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_ix executes");
    /* Table 8-4 SUB op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "sub_l_dn_ix publishes 26(4/2) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_sub_l_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_pd executes");
    /* Table 8-4 SUB op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "sub_l_dn_pd publishes 22(3/2) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_sub_l_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9198u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_pi executes");
    /* Table 8-4 SUB op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "sub_l_dn_pi publishes 20(3/2) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_sub_l_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x90BCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_imm_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(imm): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_imm_dn publishes 16(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_sub_l_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_ix_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_ix_dn publishes 20(4/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_sub_l_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x90BAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_pcdi_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_pcdi_dn publishes 18(4/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_sub_l_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x90BBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_pcix_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_pcix_dn publishes 20(4/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_sub_l_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_pd_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_pd_dn publishes 16(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_sub_l_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_l_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9098u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_pi_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_l_pi_dn publishes 14(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_sub_w_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9050u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_ai_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_ai_dn publishes 8(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_sub_w_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9079u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_al_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_al_dn publishes 16(4/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_sub_w_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9078u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_aw_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_aw_dn publishes 12(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_sub_w_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9068u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_di_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_di_dn publishes 12(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_sub_w_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9150u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_ai executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_w_dn_ai publishes 12(2/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_sub_w_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9179u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_al executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_w_dn_al publishes 20(4/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(al)");
}

static void test_sub_w_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x9178u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_aw executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_w_dn_aw publishes 16(3/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_sub_w_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9168u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_di executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_w_dn_di publishes 16(3/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(di)");
}

static void test_sub_w_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x9040u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_dn_dn publishes 4(1/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_sub_w_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9170u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_ix executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_w_dn_ix publishes 18(3/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_sub_w_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9160u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_pd executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_w_dn_pd publishes 14(2/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_sub_w_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9158u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_pi executes");
    /* Table 8-4 SUB op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "sub_w_dn_pi publishes 12(2/1) - Table 8-4 SUB op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_sub_w_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x907Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_imm_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_imm_dn publishes 8(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_sub_w_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9070u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_ix_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_ix_dn publishes 14(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_sub_w_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x907Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_pcdi_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_pcdi_dn publishes 12(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_sub_w_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x907Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_pcix_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_pcix_dn publishes 14(3/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_sub_w_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9060u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_pd_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_pd_dn publishes 10(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_sub_w_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sub_w_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* SUB register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x9058u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_pi_dn executes");
    /* Table 8-4 SUB op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "sub_w_pi_dn publishes 8(2/0) - Table 8-4 SUB op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_suba_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91D0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_ai executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_ai publishes 14(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(ai)");
}

static void test_suba_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x91F9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_al executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_al publishes 22(5/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(al)");
}

static void test_suba_l_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91C8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_an executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(an): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_an publishes 8(1/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(an)");
}

static void test_suba_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x91F8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_aw executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_aw publishes 18(4/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(aw)");
}

static void test_suba_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91E8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_di executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_di publishes 18(4/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(di)");
}

static void test_suba_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x91C0u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_dn executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_dn publishes 8(1/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(dn)");
}

static void test_suba_l_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x91FCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_imm executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(imm): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_imm publishes 16(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(imm)");
}

static void test_suba_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91F0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_ix executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_ix publishes 20(4/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(ix)");
}

static void test_suba_l_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x91FAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_pcdi executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_pcdi publishes 18(4/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pcdi)");
}

static void test_suba_l_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x91FBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_pcix executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_pcix publishes 20(4/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pcix)");
}

static void test_suba_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91E0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_pd executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_pd publishes 16(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pd)");
}

static void test_suba_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x91D8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_pi executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_l_pi publishes 14(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pi)");
}

static void test_suba_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90D0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_ai executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(ai): 12(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_ai publishes 12(2/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(ai)");
}

static void test_suba_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x90F9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_al executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(al): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_al publishes 20(4/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(al)");
}

static void test_suba_w_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90C8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_an executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(an): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_an publishes 8(1/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(an)");
}

static void test_suba_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x90F8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_aw executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(aw): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_aw publishes 16(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(aw)");
}

static void test_suba_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90E8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_di executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(di): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_di publishes 16(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(di)");
}

static void test_suba_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x90C0u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_dn executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_dn publishes 8(1/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(dn)");
}

static void test_suba_w_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x90FCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_imm executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(imm): 12(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_imm publishes 12(2/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(imm)");
}

static void test_suba_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90F0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_ix executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(ix): 18(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_ix publishes 18(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(ix)");
}

static void test_suba_w_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x90FAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_pcdi executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(pcdi): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_pcdi publishes 16(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pcdi)");
}

static void test_suba_w_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x90FBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_pcix executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(pcix): 18(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_pcix publishes 18(3/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pcix)");
}

static void test_suba_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90E0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_pd executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(pd): 14(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_pd publishes 14(2/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pd)");
}

static void test_suba_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_suba_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* SUBA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x90D8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_pi executes");
    /* Table 8-4 SUB op <ea>,An (SUBA) base (8, 1, 0) + Table 8-1 EA(pi): 12(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "suba_w_pi publishes 12(2/0) - Table 8-4 SUB op <ea>,An (SUBA) + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0329 Machine Timing - Batch B3 (SUB/SUBA) verification ===\n\n");

    test_sub_b_ai_dn_timing();
    test_sub_b_al_dn_timing();
    test_sub_b_aw_dn_timing();
    test_sub_b_di_dn_timing();
    test_sub_b_dn_ai_timing();
    test_sub_b_dn_al_timing();
    test_sub_b_dn_aw_timing();
    test_sub_b_dn_di_timing();
    test_sub_b_dn_dn_timing();
    test_sub_b_dn_ix_timing();
    test_sub_b_dn_pd_timing();
    test_sub_b_dn_pi_timing();
    test_sub_b_imm_dn_timing();
    test_sub_b_ix_dn_timing();
    test_sub_b_pcdi_dn_timing();
    test_sub_b_pcix_dn_timing();
    test_sub_b_pd_dn_timing();
    test_sub_b_pi_dn_timing();
    test_sub_l_ai_dn_timing();
    test_sub_l_al_dn_timing();
    test_sub_l_aw_dn_timing();
    test_sub_l_di_dn_timing();
    test_sub_l_dn_ai_timing();
    test_sub_l_dn_al_timing();
    test_sub_l_dn_aw_timing();
    test_sub_l_dn_di_timing();
    test_sub_l_dn_dn_timing();
    test_sub_l_dn_ix_timing();
    test_sub_l_dn_pd_timing();
    test_sub_l_dn_pi_timing();
    test_sub_l_imm_dn_timing();
    test_sub_l_ix_dn_timing();
    test_sub_l_pcdi_dn_timing();
    test_sub_l_pcix_dn_timing();
    test_sub_l_pd_dn_timing();
    test_sub_l_pi_dn_timing();
    test_sub_w_ai_dn_timing();
    test_sub_w_al_dn_timing();
    test_sub_w_aw_dn_timing();
    test_sub_w_di_dn_timing();
    test_sub_w_dn_ai_timing();
    test_sub_w_dn_al_timing();
    test_sub_w_dn_aw_timing();
    test_sub_w_dn_di_timing();
    test_sub_w_dn_dn_timing();
    test_sub_w_dn_ix_timing();
    test_sub_w_dn_pd_timing();
    test_sub_w_dn_pi_timing();
    test_sub_w_imm_dn_timing();
    test_sub_w_ix_dn_timing();
    test_sub_w_pcdi_dn_timing();
    test_sub_w_pcix_dn_timing();
    test_sub_w_pd_dn_timing();
    test_sub_w_pi_dn_timing();
    test_suba_l_ai_timing();
    test_suba_l_al_timing();
    test_suba_l_an_timing();
    test_suba_l_aw_timing();
    test_suba_l_di_timing();
    test_suba_l_dn_timing();
    test_suba_l_imm_timing();
    test_suba_l_ix_timing();
    test_suba_l_pcdi_timing();
    test_suba_l_pcix_timing();
    test_suba_l_pd_timing();
    test_suba_l_pi_timing();
    test_suba_w_ai_timing();
    test_suba_w_al_timing();
    test_suba_w_an_timing();
    test_suba_w_aw_timing();
    test_suba_w_di_timing();
    test_suba_w_dn_timing();
    test_suba_w_imm_timing();
    test_suba_w_ix_timing();
    test_suba_w_pcdi_timing();
    test_suba_w_pcix_timing();
    test_suba_w_pd_timing();
    test_suba_w_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
