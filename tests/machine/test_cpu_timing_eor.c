/*
 * test_cpu_timing_eor.c
 *
 * Host-Side Automated Validation for R0331 (Machine Timing milestone,
 * data-rollout batch B5): the 24 EOR.B/W/L dispatch rows of Table
 * 8-4's "EOR" row (transcribed in R0325's Research record, finding
 * F-10).
 *
 * EOR's own shape is genuinely different from every other mnemonic
 * this campaign has attached (MOVE/MOVEA, ADD/ADDA, SUB/SUBA, AND/OR):
 * its "op<ea>,Dn" column carries no "+" and is marked *** ("Only
 * available effective address mode is data register direct"). This
 * batch's own Gate 0 verified, by direct inspection of the actual
 * handler bodies (not by assuming the footnote's own plain-English
 * reading), that the ***-marked cell is the COMPLETE, standalone cost
 * of EOR Dn,Dn - handle_eor_b_dn_dn and handle_eor_l_dn_dn both
 * contain '(void)memory;' and perform zero real bus accesses beyond
 * the dispatcher's own opcode fetch, matching the printed cell exactly
 * with no EA composition needed. Every other EOR form (Dn,<ea> with ea
 * != Dn) genuinely IS a read-modify-write against memory - confirmed
 * against handle_eor_b_dn_ai's own body (a real am_memory_read8
 * immediately followed by am_memory_write8) - and composes with Table
 * 8-1 through the "op Dn,<M>" column exactly like every prior batch's
 * own dn_m kind.
 *
 * EOR's own register field convention (Dn source always at bits 11-9,
 * the destination's own An base register, when one exists, always at
 * bits 2-0) was confirmed directly against handle_eor_b_dn_dn and
 * handle_eor_b_dn_ai before this file was written.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_eor.c - not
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

static void test_eor_b_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB110u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_ai executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_b_dn_ai publishes 12(2/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_eor_b_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB139u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_al executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_b_dn_al publishes 20(4/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_eor_b_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB138u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_aw executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_b_dn_aw publishes 16(3/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_eor_b_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB128u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_di executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_b_dn_di publishes 16(3/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_eor_b_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    /* destination IS the source register (EOR Dn,Dn) - no separate register needed */
    opcode = (uint16_t)(0xB100u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_dn executes");
    /* Table 8-4 EOR op<ea>,Dn, ***-marked (EOR Dn,Dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "eor_b_dn_dn publishes 4(1/0) - Table 8-4 EOR op<ea>,Dn, ***-marked (EOR Dn,Dn)");
}

static void test_eor_b_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB130u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_ix executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_b_dn_ix publishes 18(3/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_eor_b_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB120u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_pd executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_b_dn_pd publishes 14(2/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_eor_b_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_b_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB118u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_pi executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_b_dn_pi publishes 12(2/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_eor_l_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB190u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_ai executes");
    /* Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "eor_l_dn_ai publishes 20(3/2) - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ai)");
}

static void test_eor_l_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB1B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_al executes");
    /* Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "eor_l_dn_al publishes 28(5/2) - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(al)");
}

static void test_eor_l_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB1B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_aw executes");
    /* Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "eor_l_dn_aw publishes 24(4/2) - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(aw)");
}

static void test_eor_l_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB1A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_di executes");
    /* Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "eor_l_dn_di publishes 24(4/2) - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(di)");
}

static void test_eor_l_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    /* destination IS the source register (EOR Dn,Dn) - no separate register needed */
    opcode = (uint16_t)(0xB180u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_dn executes");
    /* Table 8-4 EOR op<ea>,Dn, ***-marked (EOR Dn,Dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "eor_l_dn_dn publishes 8(1/0) - Table 8-4 EOR op<ea>,Dn, ***-marked (EOR Dn,Dn)");
}

static void test_eor_l_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB1B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_ix executes");
    /* Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "eor_l_dn_ix publishes 26(4/2) - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ix)");
}

static void test_eor_l_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB1A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_pd executes");
    /* Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "eor_l_dn_pd publishes 22(3/2) - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pd)");
}

static void test_eor_l_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_l_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB198u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_pi executes");
    /* Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "eor_l_dn_pi publishes 20(3/2) - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pi)");
}

static void test_eor_w_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB150u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_ai executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_w_dn_ai publishes 12(2/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_eor_w_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB179u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_al executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_w_dn_al publishes 20(4/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_eor_w_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB178u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_aw executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_w_dn_aw publishes 16(3/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_eor_w_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB168u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_di executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_w_dn_di publishes 16(3/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_eor_w_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    /* destination IS the source register (EOR Dn,Dn) - no separate register needed */
    opcode = (uint16_t)(0xB140u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_dn executes");
    /* Table 8-4 EOR op<ea>,Dn, ***-marked (EOR Dn,Dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "eor_w_dn_dn publishes 4(1/0) - Table 8-4 EOR op<ea>,Dn, ***-marked (EOR Dn,Dn)");
}

static void test_eor_w_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB170u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_ix executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_w_dn_ix publishes 18(3/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_eor_w_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB160u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_pd executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_w_dn_pd publishes 14(2/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_eor_w_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eor_w_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* EOR source Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* EOR destination An base */
    opcode = (uint16_t)(0xB158u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_pi executes");
    /* Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "eor_w_dn_pi publishes 12(2/1) - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0331 Machine Timing - Batch B5 (EOR) verification ===\n\n");

    test_eor_b_dn_ai_timing();
    test_eor_b_dn_al_timing();
    test_eor_b_dn_aw_timing();
    test_eor_b_dn_di_timing();
    test_eor_b_dn_dn_timing();
    test_eor_b_dn_ix_timing();
    test_eor_b_dn_pd_timing();
    test_eor_b_dn_pi_timing();
    test_eor_l_dn_ai_timing();
    test_eor_l_dn_al_timing();
    test_eor_l_dn_aw_timing();
    test_eor_l_dn_di_timing();
    test_eor_l_dn_dn_timing();
    test_eor_l_dn_ix_timing();
    test_eor_l_dn_pd_timing();
    test_eor_l_dn_pi_timing();
    test_eor_w_dn_ai_timing();
    test_eor_w_dn_al_timing();
    test_eor_w_dn_aw_timing();
    test_eor_w_dn_di_timing();
    test_eor_w_dn_dn_timing();
    test_eor_w_dn_ix_timing();
    test_eor_w_dn_pd_timing();
    test_eor_w_dn_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
