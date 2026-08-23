/*
 * test_cpu_timing_and_or.c
 *
 * Host-Side Automated Validation for R0330 (Machine Timing milestone,
 * data-rollout batch B4): the 106 AND.B/W/L and OR.B/W/L dispatch rows
 * of Table 8-4's "AND" and "OR" rows (the M68000 User's Manual's
 * Standard Instruction timing table, transcribed in R0325's Research
 * record, finding F-10), composed with Table 8-1's Effective Address
 * Calculation Times per Section 8's own "+" rule.
 *
 * AND and OR share one file (not two, unlike MOVE/ADD/SUB's own single-
 * mnemonic files) because their Table 8-4 rows are identical to each
 * other - confirmed by two independent transcription passes agreeing
 * with zero disagreement - and because neither has an ANDA/ORA
 * counterpart: Table 8-4's own "op<ea>,An" column is "-" for both, so
 * every form here is one of only two shapes, "op<ea>,Dn" or
 * "op Dn,<M>", unlike ADD/SUB's three-shape family.
 *
 * AND has a pre-existing, documented asymmetry unrelated to this
 * Release: AND.B and AND.W have no PC-relative-displacement source
 * form at all (only AND.L does) - a known feature of this codebase's
 * own CPU Architecture milestone history, not a defect, and not
 * something this Release changes. AND therefore contributes 52 forms
 * (17+17+18) where OR contributes the full 54 (18+18+18).
 *
 * The composition mechanism, the ** bump rule's own reading, and the
 * opcode encoding convention (register operand always at bits 11-9,
 * the EA's own register always at bits 2-0, regardless of direction)
 * are all inherited from R0328/R0329 unchanged, and were re-verified
 * directly against AND's and OR's own handler code
 * (handle_and_b_ai_dn, handle_and_b_dn_ai, handle_and_b_dn_pd,
 * handle_and_b_dn_aw, handle_or_l_dn_al) before this file was written.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_and.c and
 * test_cpu_or.c - not duplicated here.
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

static void test_and_b_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC010u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_ai_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_ai_dn publishes 8(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_and_b_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC039u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_al_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_al_dn publishes 16(4/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_and_b_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC038u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_aw_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_aw_dn publishes 12(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_and_b_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_di_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_di_dn publishes 12(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_and_b_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC110u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_ai executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "and_b_dn_ai publishes 12(2/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_and_b_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC139u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_al executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "and_b_dn_al publishes 20(4/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(al)");
}

static void test_and_b_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC138u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_aw executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "and_b_dn_aw publishes 16(3/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_and_b_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC128u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_di executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "and_b_dn_di publishes 16(3/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(di)");
}

static void test_and_b_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xC000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_dn_dn publishes 4(1/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_and_b_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC130u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_ix executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "and_b_dn_ix publishes 18(3/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_and_b_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC120u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_pd executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "and_b_dn_pd publishes 14(2/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_and_b_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC118u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_pi executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "and_b_dn_pi publishes 12(2/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_and_b_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC03Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_imm_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_imm_dn publishes 8(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_and_b_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_ix_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_ix_dn publishes 14(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_and_b_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC03Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_pcix_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_pcix_dn publishes 14(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_and_b_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_pd_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_pd_dn publishes 10(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_and_b_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_b_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_pi_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_b_pi_dn publishes 8(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_and_l_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC090u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_ai_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_ai_dn publishes 14(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_and_l_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC0B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_al_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_al_dn publishes 22(5/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_and_l_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC0B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_aw_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_aw_dn publishes 18(4/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_and_l_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC0A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_di_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_di_dn publishes 18(4/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_and_l_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC190u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_ai executes");
    /* Table 8-4 AND op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "and_l_dn_ai publishes 20(3/2) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_and_l_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC1B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_al executes");
    /* Table 8-4 AND op Dn,<M> base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "and_l_dn_al publishes 28(5/2) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(al)");
}

static void test_and_l_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC1B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_aw executes");
    /* Table 8-4 AND op Dn,<M> base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "and_l_dn_aw publishes 24(4/2) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_and_l_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC1A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_di executes");
    /* Table 8-4 AND op Dn,<M> base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "and_l_dn_di publishes 24(4/2) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(di)");
}

static void test_and_l_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xC080u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_dn_dn publishes 8(1/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_and_l_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC1B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_ix executes");
    /* Table 8-4 AND op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "and_l_dn_ix publishes 26(4/2) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_and_l_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC1A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_pd executes");
    /* Table 8-4 AND op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "and_l_dn_pd publishes 22(3/2) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_and_l_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC198u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_pi executes");
    /* Table 8-4 AND op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "and_l_dn_pi publishes 20(3/2) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_and_l_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC0BCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_imm_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(imm): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_imm_dn publishes 16(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_and_l_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC0B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_ix_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_ix_dn publishes 20(4/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_and_l_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC0BAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_pcdi_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_pcdi_dn publishes 18(4/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_and_l_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC0BBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_pcix_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_pcix_dn publishes 20(4/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_and_l_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC0A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_pd_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_pd_dn publishes 16(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_and_l_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_l_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC098u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_pi_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_l_pi_dn publishes 14(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_and_w_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC050u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_ai_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_ai_dn publishes 8(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_and_w_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC079u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_al_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_al_dn publishes 16(4/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_and_w_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC078u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_aw_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_aw_dn publishes 12(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_and_w_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC068u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_di_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_di_dn publishes 12(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_and_w_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC150u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_ai executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "and_w_dn_ai publishes 12(2/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_and_w_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC179u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_al executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "and_w_dn_al publishes 20(4/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(al)");
}

static void test_and_w_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC178u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_aw executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "and_w_dn_aw publishes 16(3/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_and_w_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC168u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_di executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "and_w_dn_di publishes 16(3/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(di)");
}

static void test_and_w_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xC040u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_dn_dn publishes 4(1/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_and_w_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC170u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_ix executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "and_w_dn_ix publishes 18(3/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_and_w_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC160u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_pd executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "and_w_dn_pd publishes 14(2/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_and_w_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC158u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_pi executes");
    /* Table 8-4 AND op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "and_w_dn_pi publishes 12(2/1) - Table 8-4 AND op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_and_w_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC07Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_imm_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_imm_dn publishes 8(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_and_w_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC070u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_ix_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_ix_dn publishes 14(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_and_w_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xC07Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_pcix_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_pcix_dn publishes 14(3/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_and_w_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC060u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_pd_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_pd_dn publishes 10(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_and_w_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_and_w_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* AND register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xC058u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_pi_dn executes");
    /* Table 8-4 AND op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "and_w_pi_dn publishes 8(2/0) - Table 8-4 AND op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_or_b_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8010u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_ai_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_ai_dn publishes 8(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_or_b_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8039u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_al_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_al_dn publishes 16(4/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_or_b_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8038u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_aw_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_aw_dn publishes 12(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_or_b_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_di_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_di_dn publishes 12(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_or_b_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8110u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_ai executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "or_b_dn_ai publishes 12(2/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_or_b_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8139u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_al executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "or_b_dn_al publishes 20(4/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(al)");
}

static void test_or_b_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8138u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_aw executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "or_b_dn_aw publishes 16(3/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_or_b_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8128u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_di executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "or_b_dn_di publishes 16(3/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(di)");
}

static void test_or_b_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x8000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_dn_dn publishes 4(1/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_or_b_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8130u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_ix executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "or_b_dn_ix publishes 18(3/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_or_b_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8120u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_pd executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "or_b_dn_pd publishes 14(2/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_or_b_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8118u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_pi executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "or_b_dn_pi publishes 12(2/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_or_b_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x803Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_imm_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_imm_dn publishes 8(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_or_b_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_ix_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_ix_dn publishes 14(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_or_b_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x803Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_pcdi_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_pcdi_dn publishes 12(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_or_b_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x803Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_pcix_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_pcix_dn publishes 14(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_or_b_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_pd_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_pd_dn publishes 10(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_or_b_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_b_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_pi_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_b_pi_dn publishes 8(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_or_l_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8090u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_ai_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_ai_dn publishes 14(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_or_l_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x80B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_al_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_al_dn publishes 22(5/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_or_l_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x80B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_aw_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_aw_dn publishes 18(4/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_or_l_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x80A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_di_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_di_dn publishes 18(4/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_or_l_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8190u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_ai executes");
    /* Table 8-4 OR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "or_l_dn_ai publishes 20(3/2) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_or_l_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x81B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_al executes");
    /* Table 8-4 OR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "or_l_dn_al publishes 28(5/2) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(al)");
}

static void test_or_l_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x81B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_aw executes");
    /* Table 8-4 OR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "or_l_dn_aw publishes 24(4/2) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_or_l_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x81A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_di executes");
    /* Table 8-4 OR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "or_l_dn_di publishes 24(4/2) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(di)");
}

static void test_or_l_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x8080u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_dn_dn publishes 8(1/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_or_l_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x81B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_ix executes");
    /* Table 8-4 OR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "or_l_dn_ix publishes 26(4/2) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_or_l_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x81A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_pd executes");
    /* Table 8-4 OR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "or_l_dn_pd publishes 22(3/2) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_or_l_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8198u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_pi executes");
    /* Table 8-4 OR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "or_l_dn_pi publishes 20(3/2) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_or_l_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x80BCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_imm_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(imm): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_imm_dn publishes 16(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_or_l_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x80B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_ix_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_ix_dn publishes 20(4/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_or_l_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x80BAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_pcdi_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_pcdi_dn publishes 18(4/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_or_l_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x80BBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_pcix_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_pcix_dn publishes 20(4/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_or_l_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x80A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_pd_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_pd_dn publishes 16(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_or_l_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_l_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8098u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_pi_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_l_pi_dn publishes 14(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_or_w_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8050u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_ai_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_ai_dn publishes 8(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_or_w_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8079u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_al_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_al_dn publishes 16(4/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_or_w_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8078u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_aw_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_aw_dn publishes 12(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_or_w_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8068u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_di_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_di_dn publishes 12(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_or_w_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8150u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_ai executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "or_w_dn_ai publishes 12(2/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_or_w_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8179u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_al executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "or_w_dn_al publishes 20(4/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(al)");
}

static void test_or_w_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x8178u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_aw executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "or_w_dn_aw publishes 16(3/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_or_w_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8168u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_di executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "or_w_dn_di publishes 16(3/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(di)");
}

static void test_or_w_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x8040u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_dn_dn publishes 4(1/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_or_w_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8170u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_ix executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "or_w_dn_ix publishes 18(3/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_or_w_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8160u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_pd executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "or_w_dn_pd publishes 14(2/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_or_w_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8158u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_pi executes");
    /* Table 8-4 OR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "or_w_dn_pi publishes 12(2/1) - Table 8-4 OR op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_or_w_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x807Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_imm_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_imm_dn publishes 8(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_or_w_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8070u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_ix_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_ix_dn publishes 14(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_or_w_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x807Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_pcdi_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_pcdi_dn publishes 12(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_or_w_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0x807Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_pcix_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_pcix_dn publishes 14(3/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_or_w_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8060u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_pd_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_pd_dn publishes 10(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_or_w_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_or_w_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* OR register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x8058u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_pi_dn executes");
    /* Table 8-4 OR op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "or_w_pi_dn publishes 8(2/0) - Table 8-4 OR op <ea>,Dn + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0330 Machine Timing - Batch B4 (AND/OR) verification ===\n\n");

    test_and_b_ai_dn_timing();
    test_and_b_al_dn_timing();
    test_and_b_aw_dn_timing();
    test_and_b_di_dn_timing();
    test_and_b_dn_ai_timing();
    test_and_b_dn_al_timing();
    test_and_b_dn_aw_timing();
    test_and_b_dn_di_timing();
    test_and_b_dn_dn_timing();
    test_and_b_dn_ix_timing();
    test_and_b_dn_pd_timing();
    test_and_b_dn_pi_timing();
    test_and_b_imm_dn_timing();
    test_and_b_ix_dn_timing();
    test_and_b_pcix_dn_timing();
    test_and_b_pd_dn_timing();
    test_and_b_pi_dn_timing();
    test_and_l_ai_dn_timing();
    test_and_l_al_dn_timing();
    test_and_l_aw_dn_timing();
    test_and_l_di_dn_timing();
    test_and_l_dn_ai_timing();
    test_and_l_dn_al_timing();
    test_and_l_dn_aw_timing();
    test_and_l_dn_di_timing();
    test_and_l_dn_dn_timing();
    test_and_l_dn_ix_timing();
    test_and_l_dn_pd_timing();
    test_and_l_dn_pi_timing();
    test_and_l_imm_dn_timing();
    test_and_l_ix_dn_timing();
    test_and_l_pcdi_dn_timing();
    test_and_l_pcix_dn_timing();
    test_and_l_pd_dn_timing();
    test_and_l_pi_dn_timing();
    test_and_w_ai_dn_timing();
    test_and_w_al_dn_timing();
    test_and_w_aw_dn_timing();
    test_and_w_di_dn_timing();
    test_and_w_dn_ai_timing();
    test_and_w_dn_al_timing();
    test_and_w_dn_aw_timing();
    test_and_w_dn_di_timing();
    test_and_w_dn_dn_timing();
    test_and_w_dn_ix_timing();
    test_and_w_dn_pd_timing();
    test_and_w_dn_pi_timing();
    test_and_w_imm_dn_timing();
    test_and_w_ix_dn_timing();
    test_and_w_pcix_dn_timing();
    test_and_w_pd_dn_timing();
    test_and_w_pi_dn_timing();
    test_or_b_ai_dn_timing();
    test_or_b_al_dn_timing();
    test_or_b_aw_dn_timing();
    test_or_b_di_dn_timing();
    test_or_b_dn_ai_timing();
    test_or_b_dn_al_timing();
    test_or_b_dn_aw_timing();
    test_or_b_dn_di_timing();
    test_or_b_dn_dn_timing();
    test_or_b_dn_ix_timing();
    test_or_b_dn_pd_timing();
    test_or_b_dn_pi_timing();
    test_or_b_imm_dn_timing();
    test_or_b_ix_dn_timing();
    test_or_b_pcdi_dn_timing();
    test_or_b_pcix_dn_timing();
    test_or_b_pd_dn_timing();
    test_or_b_pi_dn_timing();
    test_or_l_ai_dn_timing();
    test_or_l_al_dn_timing();
    test_or_l_aw_dn_timing();
    test_or_l_di_dn_timing();
    test_or_l_dn_ai_timing();
    test_or_l_dn_al_timing();
    test_or_l_dn_aw_timing();
    test_or_l_dn_di_timing();
    test_or_l_dn_dn_timing();
    test_or_l_dn_ix_timing();
    test_or_l_dn_pd_timing();
    test_or_l_dn_pi_timing();
    test_or_l_imm_dn_timing();
    test_or_l_ix_dn_timing();
    test_or_l_pcdi_dn_timing();
    test_or_l_pcix_dn_timing();
    test_or_l_pd_dn_timing();
    test_or_l_pi_dn_timing();
    test_or_w_ai_dn_timing();
    test_or_w_al_dn_timing();
    test_or_w_aw_dn_timing();
    test_or_w_di_dn_timing();
    test_or_w_dn_ai_timing();
    test_or_w_dn_al_timing();
    test_or_w_dn_aw_timing();
    test_or_w_dn_di_timing();
    test_or_w_dn_dn_timing();
    test_or_w_dn_ix_timing();
    test_or_w_dn_pd_timing();
    test_or_w_dn_pi_timing();
    test_or_w_imm_dn_timing();
    test_or_w_ix_dn_timing();
    test_or_w_pcdi_dn_timing();
    test_or_w_pcix_dn_timing();
    test_or_w_pd_dn_timing();
    test_or_w_pi_dn_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
