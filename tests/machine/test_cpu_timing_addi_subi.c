/*
 * test_cpu_timing_addi_subi.c
 *
 * Host-Side Automated Validation for R0333 (Machine Timing milestone,
 * data-rollout batch B7, first slice): the 48 ADDI.B/W/L and
 * SUBI.B/W/L dispatch rows of Table 8-5's "ADDI" and "SUBI" rows
 * (transcribed in R0325's Research record, finding F-10) - the first
 * batch to attach data from a table other than Table 8-4 (which B1-B6
 * closed out completely).
 *
 * Table 8-5's own shape differs from every Table 8-4 mnemonic this
 * campaign has attached: its "op #,Dn" column carries NO "+" sign at
 * any size - it is a complete, standalone value for the register-direct
 * case, not a composition base (the same shape EOR's own ***-marked
 * cell had at Table 8-4, but here it is the PRINTED convention for
 * every Table 8-5 immediate mnemonic, not a special case needing its
 * own footnote). Only the "op #,M" column carries "+" and composes
 * with Table 8-1. Confirmed directly against handle_addi_b_dn (zero
 * memory access beyond the immediate word read) before any constant
 * was written.
 *
 * ADDI and SUBI share byte-for-byte identical printed values (the same
 * relationship ADD/ADDA and SUB/SUBA had at Table 8-4), and were
 * grouped into one Release as this campaign's own first Table 8-5
 * slice - simplest and most directly analogous to the already-proven
 * ADD/SUB composition mechanism, leaving ANDI/EORI/ORI's own CCR/SR-
 * adjacent forms, CMPI's own "no write" shape, MOVEQ's own no-
 * extension-word shape, and ADDQ/SUBQ's own quick-immediate shape to
 * later B7-family slices.
 *
 * ADDI/SUBI's own register field convention (the EA's own register
 * always at bits 2-0; NO second register field at bits 11-9 at all,
 * since immediate instructions have only one register operand -
 * unlike every Table 8-4 mnemonic, which always has two) was confirmed
 * directly against handle_addi_b_ai and handle_subi_w_dn before this
 * file was written.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_addi.c and
 * test_cpu_subi.c - not duplicated here.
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

static void test_addi_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0610u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_ai executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_b_ai publishes 16(3/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_addi_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0639u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_al executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_b_al publishes 24(5/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_addi_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0638u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_aw executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_b_aw publishes 20(4/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_addi_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0628u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_di executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_b_di publishes 20(4/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_addi_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ADDI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_dn executes");
    /* Table 8-5 ADDI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "addi_b_dn publishes 8(2/0) - Table 8-5 ADDI op #,Dn, standalone complete value");
}

static void test_addi_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0630u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_ix executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_b_ix publishes 22(4/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_addi_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0620u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_pd executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_b_pd publishes 18(3/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_addi_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0618u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_pi executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_b_pi publishes 16(3/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_addi_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0650u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_ai executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_w_ai publishes 16(3/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_addi_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0679u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_al executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_w_al publishes 24(5/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_addi_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0678u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_aw executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_w_aw publishes 20(4/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_addi_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0668u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_di executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_w_di publishes 20(4/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_addi_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ADDI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0640u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_dn executes");
    /* Table 8-5 ADDI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "addi_w_dn publishes 8(2/0) - Table 8-5 ADDI op #,Dn, standalone complete value");
}

static void test_addi_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0670u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_ix executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_w_ix publishes 22(4/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_addi_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0660u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_pd executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_w_pd publishes 18(3/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_addi_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0658u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_pi executes");
    /* Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "addi_w_pi publishes 16(3/1) - Table 8-5 ADDI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_addi_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0690u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_ai executes");
    /* Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(ai): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "addi_l_ai publishes 28(5/2) - Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(ai)");
}

static void test_addi_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x06B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    am_memory_write16(&memory, 0x00000018u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_al executes");
    /* Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(al): 36(7/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 36u &&
          cpu.last_instruction_timing.r == 7u &&
          cpu.last_instruction_timing.w == 2u,
          "addi_l_al publishes 36(7/2) - Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(al)");
}

static void test_addi_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x06B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_aw executes");
    /* Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(aw): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "addi_l_aw publishes 32(6/2) - Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(aw)");
}

static void test_addi_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x06A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_di executes");
    /* Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(di): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "addi_l_di publishes 32(6/2) - Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(di)");
}

static void test_addi_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ADDI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0680u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_dn executes");
    /* Table 8-5 ADDI op #,Dn, standalone complete value: 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "addi_l_dn publishes 16(3/0) - Table 8-5 ADDI op #,Dn, standalone complete value");
}

static void test_addi_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x06B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_ix executes");
    /* Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(ix): 34(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 34u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "addi_l_ix publishes 34(6/2) - Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(ix)");
}

static void test_addi_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x06A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_pd executes");
    /* Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(pd): 30(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 30u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "addi_l_pd publishes 30(5/2) - Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(pd)");
}

static void test_addi_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addi_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ADDI destination EA base */
    opcode = (uint16_t)(0x0698u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_pi executes");
    /* Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(pi): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "addi_l_pi publishes 28(5/2) - Table 8-5 ADDI op #,M base (20, 3, 2) + Table 8-1 EA(pi)");
}

static void test_subi_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0410u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_ai executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_b_ai publishes 16(3/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_subi_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0439u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_al executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_b_al publishes 24(5/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_subi_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0438u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_aw executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_b_aw publishes 20(4/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_subi_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0428u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_di executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_b_di publishes 20(4/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_subi_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* SUBI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0400u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_dn executes");
    /* Table 8-5 SUBI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "subi_b_dn publishes 8(2/0) - Table 8-5 SUBI op #,Dn, standalone complete value");
}

static void test_subi_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0430u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_ix executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_b_ix publishes 22(4/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_subi_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0420u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_pd executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_b_pd publishes 18(3/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_subi_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0418u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_pi executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_b_pi publishes 16(3/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_subi_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0450u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_ai executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_w_ai publishes 16(3/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_subi_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0479u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_al executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_w_al publishes 24(5/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_subi_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0478u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_aw executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_w_aw publishes 20(4/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_subi_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0468u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_di executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_w_di publishes 20(4/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_subi_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* SUBI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0440u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_dn executes");
    /* Table 8-5 SUBI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "subi_w_dn publishes 8(2/0) - Table 8-5 SUBI op #,Dn, standalone complete value");
}

static void test_subi_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0470u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_ix executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_w_ix publishes 22(4/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_subi_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0460u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_pd executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_w_pd publishes 18(3/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_subi_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0458u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_pi executes");
    /* Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "subi_w_pi publishes 16(3/1) - Table 8-5 SUBI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_subi_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0490u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_ai executes");
    /* Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(ai): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "subi_l_ai publishes 28(5/2) - Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(ai)");
}

static void test_subi_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x04B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    am_memory_write16(&memory, 0x00000018u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_al executes");
    /* Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(al): 36(7/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 36u &&
          cpu.last_instruction_timing.r == 7u &&
          cpu.last_instruction_timing.w == 2u,
          "subi_l_al publishes 36(7/2) - Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(al)");
}

static void test_subi_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x04B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_aw executes");
    /* Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(aw): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "subi_l_aw publishes 32(6/2) - Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(aw)");
}

static void test_subi_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x04A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_di executes");
    /* Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(di): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "subi_l_di publishes 32(6/2) - Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(di)");
}

static void test_subi_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* SUBI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0480u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_dn executes");
    /* Table 8-5 SUBI op #,Dn, standalone complete value: 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "subi_l_dn publishes 16(3/0) - Table 8-5 SUBI op #,Dn, standalone complete value");
}

static void test_subi_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x04B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_ix executes");
    /* Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(ix): 34(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 34u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "subi_l_ix publishes 34(6/2) - Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(ix)");
}

static void test_subi_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x04A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_pd executes");
    /* Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(pd): 30(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 30u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "subi_l_pd publishes 30(5/2) - Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(pd)");
}

static void test_subi_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subi_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* SUBI destination EA base */
    opcode = (uint16_t)(0x0498u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_pi executes");
    /* Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(pi): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "subi_l_pi publishes 28(5/2) - Table 8-5 SUBI op #,M base (20, 3, 2) + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0333 Machine Timing - Batch B7 (ADDI/SUBI) verification ===\n\n");

    test_addi_b_ai_timing();
    test_addi_b_al_timing();
    test_addi_b_aw_timing();
    test_addi_b_di_timing();
    test_addi_b_dn_timing();
    test_addi_b_ix_timing();
    test_addi_b_pd_timing();
    test_addi_b_pi_timing();
    test_addi_w_ai_timing();
    test_addi_w_al_timing();
    test_addi_w_aw_timing();
    test_addi_w_di_timing();
    test_addi_w_dn_timing();
    test_addi_w_ix_timing();
    test_addi_w_pd_timing();
    test_addi_w_pi_timing();
    test_addi_l_ai_timing();
    test_addi_l_al_timing();
    test_addi_l_aw_timing();
    test_addi_l_di_timing();
    test_addi_l_dn_timing();
    test_addi_l_ix_timing();
    test_addi_l_pd_timing();
    test_addi_l_pi_timing();
    test_subi_b_ai_timing();
    test_subi_b_al_timing();
    test_subi_b_aw_timing();
    test_subi_b_di_timing();
    test_subi_b_dn_timing();
    test_subi_b_ix_timing();
    test_subi_b_pd_timing();
    test_subi_b_pi_timing();
    test_subi_w_ai_timing();
    test_subi_w_al_timing();
    test_subi_w_aw_timing();
    test_subi_w_di_timing();
    test_subi_w_dn_timing();
    test_subi_w_ix_timing();
    test_subi_w_pd_timing();
    test_subi_w_pi_timing();
    test_subi_l_ai_timing();
    test_subi_l_al_timing();
    test_subi_l_aw_timing();
    test_subi_l_di_timing();
    test_subi_l_dn_timing();
    test_subi_l_ix_timing();
    test_subi_l_pd_timing();
    test_subi_l_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
