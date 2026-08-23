/*
 * test_cpu_timing_tst.c
 *
 * Host-Side Automated Validation for R0342 (Machine Timing milestone,
 * data-rollout batch B8, fifth and final slice): the 24 TST dispatch
 * rows of Table 8-6's own TST row (transcribed in R0325's Research
 * record, finding F-10) - closing Table 8-6 entirely.
 *
 * TST is the campaign's first read-only mnemonic whose Memory base
 * equals its own Register value at every size (4(1/0)), with no
 * "double for Long" pattern the way CLR/NEG/NEGX/NOT/NBCD/TAS all
 * show - confirmed directly against handle_tst_b, handle_tst_l,
 * handle_tst_b_ai and handle_tst_l_al before any constant was written:
 * every handler performs exactly one destination read (register forms
 * read cpu->d[reg] directly; memory forms issue one am_memory_read*
 * call), no write, and PC advances uniformly by addressing-mode
 * category (2/4/6) regardless of operand size. Composition is
 * Table 8-6's own (4, 1, 0) base plus Table 8-1's own EA time per
 * mode, reusing the same shared EA table this whole campaign has
 * already cross-validated (R0328 ADD's own Table 8-1 rows, most
 * recently reused unchanged at R0338-R0340).
 *
 * Per ADR-0014's own contract, the DOCUMENTED n(r/w) is what this file
 * publishes and asserts.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_tst.c - not
 * duplicated here.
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

static void test_tst_b_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_reg executes");
    /* Table 8-6 TST Register, standalone complete value (4, 1, 0) - Byte, identical across all sizes (no write, no long-doubling) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_reg publishes 4(1/0) - Table 8-6 TST Register form");
}

static void test_tst_w_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_reg executes");
    /* Table 8-6 TST Register, standalone complete value (4, 1, 0) - Word, identical across all sizes (no write, no long-doubling) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_reg publishes 4(1/0) - Table 8-6 TST Register form");
}

static void test_tst_l_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_reg executes");
    /* Table 8-6 TST Register, standalone complete value (4, 1, 0) - Long, identical across all sizes (no write, no long-doubling) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_reg publishes 4(1/0) - Table 8-6 TST Register form");
}

static void test_tst_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_ai executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(ai, Byte,Word): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_ai publishes 8(2/0) - Table 8-6 TST Memory form");
}

static void test_tst_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_pi executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(pi, Byte,Word): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_pi publishes 8(2/0) - Table 8-6 TST Memory form");
}

static void test_tst_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_pd executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(pd, Byte,Word): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_pd publishes 10(2/0) - Table 8-6 TST Memory form");
}

static void test_tst_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_di executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(di, Byte,Word): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_di publishes 12(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_ix executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(ix, Byte,Word): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_ix publishes 14(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_aw executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(aw, Byte,Word): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_aw publishes 12(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_al executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(al, Byte,Word): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_b_al publishes 16(4/0) - Table 8-6 TST Memory form");
}

static void test_tst_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_ai executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(ai, Byte,Word): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_ai publishes 8(2/0) - Table 8-6 TST Memory form");
}

static void test_tst_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_pi executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(pi, Byte,Word): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_pi publishes 8(2/0) - Table 8-6 TST Memory form");
}

static void test_tst_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_pd executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(pd, Byte,Word): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_pd publishes 10(2/0) - Table 8-6 TST Memory form");
}

static void test_tst_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_di executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(di, Byte,Word): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_di publishes 12(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_ix executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(ix, Byte,Word): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_ix publishes 14(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_aw executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(aw, Byte,Word): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_aw publishes 12(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_al executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(al, Byte,Word): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_w_al publishes 16(4/0) - Table 8-6 TST Memory form");
}

static void test_tst_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_ai executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(ai, Long): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_ai publishes 12(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_pi executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(pi, Long): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_pi publishes 12(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_pd executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(pd, Long): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_pd publishes 14(3/0) - Table 8-6 TST Memory form");
}

static void test_tst_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_di executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(di, Long): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_di publishes 16(4/0) - Table 8-6 TST Memory form");
}

static void test_tst_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_ix executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(ix, Long): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_ix publishes 18(4/0) - Table 8-6 TST Memory form");
}

static void test_tst_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_AW_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_aw executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(aw, Long): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_aw publishes 16(4/0) - Table 8-6 TST Memory form");
}

static void test_tst_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tst_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_AL_MATCH);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_al executes");
    /* Table 8-6 TST Memory base (4, 1, 0) + Table 8-1 EA(al, Long): 20(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "tst_l_al publishes 20(5/0) - Table 8-6 TST Memory form");
}

int main(void)
{
    printf("=== Aminds R0342 Machine Timing - Batch B8 fifth slice (TST) verification ===\n\n");

    test_tst_b_reg_timing();
    test_tst_w_reg_timing();
    test_tst_l_reg_timing();
    test_tst_b_ai_timing();
    test_tst_b_pi_timing();
    test_tst_b_pd_timing();
    test_tst_b_di_timing();
    test_tst_b_ix_timing();
    test_tst_b_aw_timing();
    test_tst_b_al_timing();
    test_tst_w_ai_timing();
    test_tst_w_pi_timing();
    test_tst_w_pd_timing();
    test_tst_w_di_timing();
    test_tst_w_ix_timing();
    test_tst_w_aw_timing();
    test_tst_w_al_timing();
    test_tst_l_ai_timing();
    test_tst_l_pi_timing();
    test_tst_l_pd_timing();
    test_tst_l_di_timing();
    test_tst_l_ix_timing();
    test_tst_l_aw_timing();
    test_tst_l_al_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
