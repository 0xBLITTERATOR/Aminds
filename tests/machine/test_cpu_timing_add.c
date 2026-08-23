/*
 * test_cpu_timing_add.c
 *
 * Host-Side Automated Validation for R0328 (Machine Timing milestone,
 * data-rollout batch B2): the 77 ADD.B/W/L and ADDA.W/L dispatch rows
 * of Table 8-4's "ADD/ADDA" row (the M68000 User's Manual's Standard
 * Instruction timing table, transcribed in R0325's Research record,
 * finding F-10), composed with Table 8-1's Effective Address
 * Calculation Times (also F-10) per Section 8's own "+" rule. One form
 * - ADD.W (An),Dn - was already attached by R0326's own proof set and
 * is not repeated here.
 *
 * UNLIKE B1 (a flat matrix lookup), every cell here is a COMPOSITION:
 * a Table 8-4 base cell (one of three - "op <ea>,An" for ADDA, "op
 * <ea>,Dn" for ADD reading into a register, "op Dn,<M>" for ADD writing
 * to memory) plus the addressing mode's own Table 8-1 effective-address
 * cost. At Long size, the "op <ea>,An"/"op <ea>,Dn" base is documented
 * as 6(1/0), INCREASED to 8(1/0) when the effective address mode is
 * register direct or immediate (Table 8-4's own ** footnote) - "the
 * base time of six clock periods is increased to eight ... (effective
 * address time should also be added)". This file's own values were
 * verified three ways before any of them were compared: (1) a
 * hand-typed transcription of Tables 8-1/8-4; (2) a separate regex
 * parse of the same markdown source, run independently; (3) tracing
 * the ACTUAL handler code for the two cases the ** rule bears on most
 * directly - handle_add_l_dn_dn performs exactly one read (the opcode
 * fetch only, no memory access at all), matching the bumped-base r=1
 * exactly; handle_add_l_imm_dn performs exactly three (fetch plus one
 * am_memory_read32, counted as two word cycles per ADR-0013 3(a)),
 * matching the bumped-base-plus-immediate-EA r=3 exactly. All three
 * agreed.
 *
 * OPCODE ENCODING NOTE, found and fixed during this file's own
 * authoring (not a defect in the published data, only in the FIRST
 * DRAFT of this file's own opcode construction): ADD's standard-
 * instruction format always places the register operand (Dn for the
 * "op <ea>,Dn"/"op Dn,<M>" forms, An for ADDA's "op <ea>,An") at bits
 * 11-9, and the effective address's own register (if the addressing
 * mode needs one) at bits 2-0 - regardless of which side of the
 * mnemonic that register plays. This is NOT the same convention
 * test_cpu_timing_move.c uses for MOVE, which swaps the two fields
 * between its own source and destination directions. Verified directly
 * against handle_add_b_ai_dn, handle_add_b_dn_ai, handle_add_b_dn_pd
 * and handle_add_b_dn_aw's own field-extraction code before this file's
 * final form was written; a first draft that reused MOVE's own field
 * convention produced 12 failures (5 with a coincidentally-still-valid
 * but wrong effective address, 7 with a broken MASK/MATCH decode) that
 * never reached the published data - a genuine test-authoring bug,
 * caught and fixed before any check passed, disclosed here per this
 * project's own practice of recording what a suite's own first run
 * found.
 *
 * NULL/uninitialized-argument handling, opcode value correctness (the
 * actual sum computed, the CCR effects) and PC advancement are already
 * fully covered by test_cpu_add.c - not duplicated here.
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

static void test_add_b_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD010u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_ai_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_ai_dn publishes 8(2/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_add_b_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD039u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_al_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_al_dn publishes 16(4/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_add_b_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD038u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_aw_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_aw_dn publishes 12(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_add_b_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_di_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_di_dn publishes 12(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_add_b_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD110u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_ai executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "add_b_dn_ai publishes 12(2/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_add_b_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD139u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_al executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "add_b_dn_al publishes 20(4/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(al)");
}

static void test_add_b_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD138u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_aw executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "add_b_dn_aw publishes 16(3/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_add_b_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD128u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_di executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "add_b_dn_di publishes 16(3/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(di)");
}

static void test_add_b_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xD000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_dn_dn publishes 4(1/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_add_b_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD130u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_ix executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "add_b_dn_ix publishes 18(3/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_add_b_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD120u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_pd executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "add_b_dn_pd publishes 14(2/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_add_b_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD118u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_pi executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "add_b_dn_pi publishes 12(2/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_add_b_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD03Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_imm_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_imm_dn publishes 8(2/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_add_b_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_ix_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_ix_dn publishes 14(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_add_b_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD03Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_pcdi_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_pcdi_dn publishes 12(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_add_b_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD03Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_pcix_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_pcix_dn publishes 14(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_add_b_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_pd_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_pd_dn publishes 10(2/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_add_b_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_b_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_pi_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "add_b_pi_dn publishes 8(2/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_add_l_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD090u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_ai_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_ai_dn publishes 14(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(ai)");
}

static void test_add_l_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD0B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_al_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_al_dn publishes 22(5/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_add_l_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD0B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_aw_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_aw_dn publishes 18(4/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_add_l_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_di_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_di_dn publishes 18(4/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_add_l_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD190u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_ai executes");
    /* Table 8-4 op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "add_l_dn_ai publishes 20(3/2) - Table 8-4 op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_add_l_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD1B9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_al executes");
    /* Table 8-4 op Dn,<M> base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "add_l_dn_al publishes 28(5/2) - Table 8-4 op Dn,<M> + Table 8-1 EA(al)");
}

static void test_add_l_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD1B8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_aw executes");
    /* Table 8-4 op Dn,<M> base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "add_l_dn_aw publishes 24(4/2) - Table 8-4 op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_add_l_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_di executes");
    /* Table 8-4 op Dn,<M> base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "add_l_dn_di publishes 24(4/2) - Table 8-4 op Dn,<M> + Table 8-1 EA(di)");
}

static void test_add_l_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xD080u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_dn executes");
    /* Table 8-4 op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_dn_dn publishes 8(1/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_add_l_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_ix executes");
    /* Table 8-4 op Dn,<M> base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "add_l_dn_ix publishes 26(4/2) - Table 8-4 op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_add_l_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_pd executes");
    /* Table 8-4 op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "add_l_dn_pd publishes 22(3/2) - Table 8-4 op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_add_l_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD198u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_pi executes");
    /* Table 8-4 op Dn,<M> base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "add_l_dn_pi publishes 20(3/2) - Table 8-4 op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_add_l_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD0BCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_imm_dn executes");
    /* Table 8-4 op <ea>,Dn base (8, 1, 0) + Table 8-1 EA(imm): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_imm_dn publishes 16(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_add_l_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_ix_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_ix_dn publishes 20(4/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_add_l_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD0BAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_pcdi_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_pcdi_dn publishes 18(4/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_add_l_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD0BBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_pcix_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_pcix_dn publishes 20(4/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_add_l_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_pd_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_pd_dn publishes 16(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_add_l_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_l_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD098u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_pi_dn executes");
    /* Table 8-4 op <ea>,Dn base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_l_pi_dn publishes 14(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_add_w_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD079u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_al_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_al_dn publishes 16(4/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(al)");
}

static void test_add_w_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD078u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_aw_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_aw_dn publishes 12(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(aw)");
}

static void test_add_w_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD068u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_di_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_di_dn publishes 12(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(di)");
}

static void test_add_w_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD150u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_ai executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "add_w_dn_ai publishes 12(2/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(ai)");
}

static void test_add_w_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD179u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_al executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "add_w_dn_al publishes 20(4/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(al)");
}

static void test_add_w_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD178u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_aw executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "add_w_dn_aw publishes 16(3/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(aw)");
}

static void test_add_w_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD168u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_di executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "add_w_dn_di publishes 16(3/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(di)");
}

static void test_add_w_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xD040u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_dn_dn publishes 4(1/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(dn)");
}

static void test_add_w_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD170u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_ix executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "add_w_dn_ix publishes 18(3/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(ix)");
}

static void test_add_w_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD160u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_pd executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "add_w_dn_pd publishes 14(2/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(pd)");
}

static void test_add_w_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD158u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_pi executes");
    /* Table 8-4 op Dn,<M> base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "add_w_dn_pi publishes 12(2/1) - Table 8-4 op Dn,<M> + Table 8-1 EA(pi)");
}

static void test_add_w_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD07Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_imm_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_imm_dn publishes 8(2/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(imm)");
}

static void test_add_w_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD070u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_ix_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_ix_dn publishes 14(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(ix)");
}

static void test_add_w_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD07Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_pcdi_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_pcdi_dn publishes 12(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pcdi)");
}

static void test_add_w_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    opcode = (uint16_t)(0xD07Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_pcix_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_pcix_dn publishes 14(3/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pcix)");
}

static void test_add_w_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD060u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_pd_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_pd_dn publishes 10(2/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pd)");
}

static void test_add_w_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* ADD register operand (Dn) - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD058u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_pi_dn executes");
    /* Table 8-4 op <ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "add_w_pi_dn publishes 8(2/0) - Table 8-4 op <ea>,Dn + Table 8-1 EA(pi)");
}

static void test_adda_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1D0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_ai executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_ai publishes 14(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(ai)");
}

static void test_adda_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD1F9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_al executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_al publishes 22(5/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(al)");
}

static void test_adda_l_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1C8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_an executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(an): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_an publishes 8(1/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(an)");
}

static void test_adda_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD1F8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_aw executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_aw publishes 18(4/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(aw)");
}

static void test_adda_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1E8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_di executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_di publishes 18(4/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(di)");
}

static void test_adda_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xD1C0u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_dn executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_dn publishes 8(1/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(dn)");
}

static void test_adda_l_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD1FCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_imm executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(imm): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_imm publishes 16(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(imm)");
}

static void test_adda_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1F0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_ix executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_ix publishes 20(4/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(ix)");
}

static void test_adda_l_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD1FAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_pcdi executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_pcdi publishes 18(4/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pcdi)");
}

static void test_adda_l_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD1FBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_pcix executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_pcix publishes 20(4/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pcix)");
}

static void test_adda_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1E0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_pd executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_pd publishes 16(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pd)");
}

static void test_adda_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD1D8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_pi executes");
    /* Table 8-4 op <ea>,An (ADDA) base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_l_pi publishes 14(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pi)");
}

static void test_adda_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0D0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_ai executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(ai): 12(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_ai publishes 12(2/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(ai)");
}

static void test_adda_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD0F9u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_al executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(al): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_al publishes 20(4/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(al)");
}

static void test_adda_w_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0C8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_an executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(an): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_an publishes 8(1/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(an)");
}

static void test_adda_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD0F8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_aw executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(aw): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_aw publishes 16(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(aw)");
}

static void test_adda_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0E8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_di executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(di): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_di publishes 16(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(di)");
}

static void test_adda_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0xD0C0u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_dn executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(dn): 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_dn publishes 8(1/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(dn)");
}

static void test_adda_w_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD0FCu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_imm executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(imm): 12(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_imm publishes 12(2/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(imm)");
}

static void test_adda_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0F0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_ix executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(ix): 18(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_ix publishes 18(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(ix)");
}

static void test_adda_w_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD0FAu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_pcdi executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(pcdi): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_pcdi publishes 16(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pcdi)");
}

static void test_adda_w_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xD0FBu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_pcix executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(pcix): 18(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_pcix publishes 18(3/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pcix)");
}

static void test_adda_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0E0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_pd executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(pd): 14(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_pd publishes 14(2/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pd)");
}

static void test_adda_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_adda_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* ADDA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0xD0D8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_pi executes");
    /* Table 8-4 op <ea>,An (ADDA) base (8, 1, 0) + Table 8-1 EA(pi): 12(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "adda_w_pi publishes 12(2/0) - Table 8-4 op <ea>,An (ADDA) + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0328 Machine Timing - Batch B2 (ADD/ADDA) verification ===\n\n");

    test_add_b_ai_dn_timing();
    test_add_b_al_dn_timing();
    test_add_b_aw_dn_timing();
    test_add_b_di_dn_timing();
    test_add_b_dn_ai_timing();
    test_add_b_dn_al_timing();
    test_add_b_dn_aw_timing();
    test_add_b_dn_di_timing();
    test_add_b_dn_dn_timing();
    test_add_b_dn_ix_timing();
    test_add_b_dn_pd_timing();
    test_add_b_dn_pi_timing();
    test_add_b_imm_dn_timing();
    test_add_b_ix_dn_timing();
    test_add_b_pcdi_dn_timing();
    test_add_b_pcix_dn_timing();
    test_add_b_pd_dn_timing();
    test_add_b_pi_dn_timing();
    test_add_l_ai_dn_timing();
    test_add_l_al_dn_timing();
    test_add_l_aw_dn_timing();
    test_add_l_di_dn_timing();
    test_add_l_dn_ai_timing();
    test_add_l_dn_al_timing();
    test_add_l_dn_aw_timing();
    test_add_l_dn_di_timing();
    test_add_l_dn_dn_timing();
    test_add_l_dn_ix_timing();
    test_add_l_dn_pd_timing();
    test_add_l_dn_pi_timing();
    test_add_l_imm_dn_timing();
    test_add_l_ix_dn_timing();
    test_add_l_pcdi_dn_timing();
    test_add_l_pcix_dn_timing();
    test_add_l_pd_dn_timing();
    test_add_l_pi_dn_timing();
    test_add_w_al_dn_timing();
    test_add_w_aw_dn_timing();
    test_add_w_di_dn_timing();
    test_add_w_dn_ai_timing();
    test_add_w_dn_al_timing();
    test_add_w_dn_aw_timing();
    test_add_w_dn_di_timing();
    test_add_w_dn_dn_timing();
    test_add_w_dn_ix_timing();
    test_add_w_dn_pd_timing();
    test_add_w_dn_pi_timing();
    test_add_w_imm_dn_timing();
    test_add_w_ix_dn_timing();
    test_add_w_pcdi_dn_timing();
    test_add_w_pcix_dn_timing();
    test_add_w_pd_dn_timing();
    test_add_w_pi_dn_timing();
    test_adda_l_ai_timing();
    test_adda_l_al_timing();
    test_adda_l_an_timing();
    test_adda_l_aw_timing();
    test_adda_l_di_timing();
    test_adda_l_dn_timing();
    test_adda_l_imm_timing();
    test_adda_l_ix_timing();
    test_adda_l_pcdi_timing();
    test_adda_l_pcix_timing();
    test_adda_l_pd_timing();
    test_adda_l_pi_timing();
    test_adda_w_ai_timing();
    test_adda_w_al_timing();
    test_adda_w_an_timing();
    test_adda_w_aw_timing();
    test_adda_w_di_timing();
    test_adda_w_dn_timing();
    test_adda_w_imm_timing();
    test_adda_w_ix_timing();
    test_adda_w_pcdi_timing();
    test_adda_w_pcix_timing();
    test_adda_w_pd_timing();
    test_adda_w_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
