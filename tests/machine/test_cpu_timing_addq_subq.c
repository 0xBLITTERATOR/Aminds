/*
 * test_cpu_timing_addq_subq.c
 *
 * Host-Side Automated Validation for R0337 (Machine Timing milestone,
 * data-rollout batch B7, fifth and final slice): the 52 ADDQ.B/W/L and
 * SUBQ.B/W/L dispatch rows of Table 8-5's own ADDQ/SUBQ rows
 * (transcribed in R0325's Research record, finding F-10) - the last
 * slice of Table 8-5, closing this table entirely.
 *
 * ADDQ/SUBQ's own shape is genuinely different from every mnemonic
 * this campaign has attached: a 3-bit "quick" immediate embedded
 * directly in the opcode word at bits 11-9 (no extension word for the
 * immediate itself, confirmed against handle_addq_b_dn - the data
 * field is extracted from the opcode word itself via
 * `(((opcode >> 9) - 1u) & 0x07u) + 1u`, remapping the 3-bit 0-7
 * encoding to the M68000's own 1-8 quick-data range), and a genuinely
 * three-way destination split unlike every other Table 8-5 mnemonic's
 * own two-way split: "op #,Dn" (standalone), "op #,An" (ALSO
 * standalone - not an EA-varying column despite superficially
 * resembling CMPA's own op<ea>,An column at Table 8-4; it only ever
 * describes the register-direct-An case), and "op #,M" (composable
 * with Table 8-1, covering the seven remaining addressing modes).
 * Register field convention: EA's own register at bits 2-0, matching
 * the ADDI-family's own convention - confirmed directly against
 * handle_addq_b_ai before this file was written.
 *
 * No Byte-sized "op #,An" form exists for either mnemonic (address
 * registers are never byte-accessed on the 68000), confirmed by
 * exhaustive handler enumeration (26 handlers each: the 8-mode x
 * 3-size grid of 24, plus _w_an and _l_an - no _b_an).
 *
 * The one genuine numeric asymmetry this slice's own Gate 0 confirmed
 * against real code: ADDQ's own Word "op #,An" value (4(1/0)) matches
 * its own "op #,Dn" value at the same size, but SUBQ's own Word
 * "op #,An" value (8(1/0)) is DOUBLE its own "op #,Dn" value (4(1/0))
 * - confirmed directly against handle_addq_w_an and handle_subq_w_an,
 * which are otherwise structurally identical (register read,
 * arithmetic, register write, zero memory access, r=1 implicit only)
 * - the same "n differs, r/w does not" pattern this campaign has
 * documented repeatedly since Table 8-4's own ** bump cases.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_addq.c and
 * test_cpu_subq.c - not duplicated here.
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

static void test_addq_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5010u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_ai executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_b_ai publishes 12(2/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_addq_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5039u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_al executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_b_al publishes 20(4/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_addq_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5038u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_aw executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_b_aw publishes 16(3/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_addq_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5028u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_di executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_b_di publishes 16(3/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_addq_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ADDQ destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x5000u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_dn executes");
    /* Table 8-5 ADDQ op #,Dn, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "addq_b_dn publishes 4(1/0) - Table 8-5 ADDQ op #,Dn, standalone complete value");
}

static void test_addq_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5030u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_ix executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_b_ix publishes 18(3/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_addq_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5020u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_pd executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_b_pd publishes 14(2/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_addq_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5018u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_pi executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_b_pi publishes 12(2/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_addq_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5050u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_ai executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_w_ai publishes 12(2/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_addq_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5079u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_al executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_w_al publishes 20(4/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_addq_w_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000000u; /* ADDQ destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x5048u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_an executes");
    /* Table 8-5 ADDQ op #,An, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "addq_w_an publishes 4(1/0) - Table 8-5 ADDQ op #,An, standalone complete value");
}

static void test_addq_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5078u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_aw executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_w_aw publishes 16(3/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_addq_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5068u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_di executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_w_di publishes 16(3/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_addq_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ADDQ destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x5040u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_dn executes");
    /* Table 8-5 ADDQ op #,Dn, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "addq_w_dn publishes 4(1/0) - Table 8-5 ADDQ op #,Dn, standalone complete value");
}

static void test_addq_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5070u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_ix executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_w_ix publishes 18(3/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_addq_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5060u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_pd executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_w_pd publishes 14(2/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_addq_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5058u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_pi executes");
    /* Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "addq_w_pi publishes 12(2/1) - Table 8-5 ADDQ op #,M base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_addq_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5090u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_ai executes");
    /* Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "addq_l_ai publishes 20(3/2) - Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(ai)");
}

static void test_addq_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x50B9u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_al executes");
    /* Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "addq_l_al publishes 28(5/2) - Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(al)");
}

static void test_addq_l_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000000u; /* ADDQ destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x5088u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_an executes");
    /* Table 8-5 ADDQ op #,An, standalone complete value: 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "addq_l_an publishes 8(1/0) - Table 8-5 ADDQ op #,An, standalone complete value");
}

static void test_addq_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x50B8u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_aw executes");
    /* Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "addq_l_aw publishes 24(4/2) - Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(aw)");
}

static void test_addq_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x50A8u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_di executes");
    /* Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "addq_l_di publishes 24(4/2) - Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(di)");
}

static void test_addq_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ADDQ destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x5080u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_dn executes");
    /* Table 8-5 ADDQ op #,Dn, standalone complete value: 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "addq_l_dn publishes 8(1/0) - Table 8-5 ADDQ op #,Dn, standalone complete value");
}

static void test_addq_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x50B0u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_ix executes");
    /* Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "addq_l_ix publishes 26(4/2) - Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(ix)");
}

static void test_addq_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x50A0u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_pd executes");
    /* Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "addq_l_pd publishes 22(3/2) - Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(pd)");
}

static void test_addq_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addq_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDQ destination EA base */
    opcode = (uint16_t)(0x5098u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_pi executes");
    /* Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "addq_l_pi publishes 20(3/2) - Table 8-5 ADDQ op #,M base (12, 1, 2) + Table 8-1 EA(pi)");
}

static void test_subq_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5110u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_ai executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_b_ai publishes 12(2/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_subq_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5139u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_al executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_b_al publishes 20(4/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_subq_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5138u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_aw executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_b_aw publishes 16(3/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_subq_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5128u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_di executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_b_di publishes 16(3/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_subq_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* SUBQ destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x5100u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_dn executes");
    /* Table 8-5 SUBQ op #,Dn, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "subq_b_dn publishes 4(1/0) - Table 8-5 SUBQ op #,Dn, standalone complete value");
}

static void test_subq_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5130u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_ix executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_b_ix publishes 18(3/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_subq_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5120u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_pd executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_b_pd publishes 14(2/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_subq_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5118u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_pi executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_b_pi publishes 12(2/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_subq_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5150u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_ai executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_w_ai publishes 12(2/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_subq_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5179u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_al executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_w_al publishes 20(4/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_subq_w_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000000u; /* SUBQ destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x5148u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_an executes");
    /* Table 8-5 SUBQ op #,An, standalone complete value: 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "subq_w_an publishes 8(1/0) - Table 8-5 SUBQ op #,An, standalone complete value");
}

static void test_subq_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x5178u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_aw executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_w_aw publishes 16(3/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_subq_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5168u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_di executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_w_di publishes 16(3/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_subq_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* SUBQ destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x5140u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_dn executes");
    /* Table 8-5 SUBQ op #,Dn, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "subq_w_dn publishes 4(1/0) - Table 8-5 SUBQ op #,Dn, standalone complete value");
}

static void test_subq_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5170u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_ix executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_w_ix publishes 18(3/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_subq_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5160u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_pd executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_w_pd publishes 14(2/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_subq_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5158u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_pi executes");
    /* Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "subq_w_pi publishes 12(2/1) - Table 8-5 SUBQ op #,M base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_subq_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5190u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_ai executes");
    /* Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "subq_l_ai publishes 20(3/2) - Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(ai)");
}

static void test_subq_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x51B9u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_al executes");
    /* Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "subq_l_al publishes 28(5/2) - Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(al)");
}

static void test_subq_l_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000000u; /* SUBQ destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x5188u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_an executes");
    /* Table 8-5 SUBQ op #,An, standalone complete value: 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "subq_l_an publishes 8(1/0) - Table 8-5 SUBQ op #,An, standalone complete value");
}

static void test_subq_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x51B8u | 0x0600u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_aw executes");
    /* Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "subq_l_aw publishes 24(4/2) - Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(aw)");
}

static void test_subq_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x51A8u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_di executes");
    /* Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "subq_l_di publishes 24(4/2) - Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(di)");
}

static void test_subq_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* SUBQ destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x5180u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_dn executes");
    /* Table 8-5 SUBQ op #,Dn, standalone complete value: 8(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "subq_l_dn publishes 8(1/0) - Table 8-5 SUBQ op #,Dn, standalone complete value");
}

static void test_subq_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x51B0u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_ix executes");
    /* Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "subq_l_ix publishes 26(4/2) - Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(ix)");
}

static void test_subq_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x51A0u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_pd executes");
    /* Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "subq_l_pd publishes 22(3/2) - Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(pd)");
}

static void test_subq_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subq_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBQ destination EA base */
    opcode = (uint16_t)(0x5198u | 0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_pi executes");
    /* Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "subq_l_pi publishes 20(3/2) - Table 8-5 SUBQ op #,M base (12, 1, 2) + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0337 Machine Timing - Batch B7 fifth slice (ADDQ/SUBQ) verification ===\n\n");

    test_addq_b_ai_timing();
    test_addq_b_al_timing();
    test_addq_b_aw_timing();
    test_addq_b_di_timing();
    test_addq_b_dn_timing();
    test_addq_b_ix_timing();
    test_addq_b_pd_timing();
    test_addq_b_pi_timing();
    test_addq_w_ai_timing();
    test_addq_w_al_timing();
    test_addq_w_an_timing();
    test_addq_w_aw_timing();
    test_addq_w_di_timing();
    test_addq_w_dn_timing();
    test_addq_w_ix_timing();
    test_addq_w_pd_timing();
    test_addq_w_pi_timing();
    test_addq_l_ai_timing();
    test_addq_l_al_timing();
    test_addq_l_an_timing();
    test_addq_l_aw_timing();
    test_addq_l_di_timing();
    test_addq_l_dn_timing();
    test_addq_l_ix_timing();
    test_addq_l_pd_timing();
    test_addq_l_pi_timing();
    test_subq_b_ai_timing();
    test_subq_b_al_timing();
    test_subq_b_aw_timing();
    test_subq_b_di_timing();
    test_subq_b_dn_timing();
    test_subq_b_ix_timing();
    test_subq_b_pd_timing();
    test_subq_b_pi_timing();
    test_subq_w_ai_timing();
    test_subq_w_al_timing();
    test_subq_w_an_timing();
    test_subq_w_aw_timing();
    test_subq_w_di_timing();
    test_subq_w_dn_timing();
    test_subq_w_ix_timing();
    test_subq_w_pd_timing();
    test_subq_w_pi_timing();
    test_subq_l_ai_timing();
    test_subq_l_al_timing();
    test_subq_l_an_timing();
    test_subq_l_aw_timing();
    test_subq_l_di_timing();
    test_subq_l_dn_timing();
    test_subq_l_ix_timing();
    test_subq_l_pd_timing();
    test_subq_l_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
