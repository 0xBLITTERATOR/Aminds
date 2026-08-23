/*
 * test_cpu_timing_andi_eori_ori.c
 *
 * Host-Side Automated Validation for R0334 (Machine Timing milestone,
 * data-rollout batch B7, second slice): the 72 ANDI.B/W/L, EORI.B/W/L,
 * and ORI.B/W/L dispatch rows of Table 8-5's own ANDI/EORI/ORI rows
 * (transcribed in R0325's Research record, finding F-10).
 *
 * Same shape as ADDI/SUBI (R0333/B7's own first slice): a standalone
 * "op #,Dn" column and a composable "op #,M" column, one register
 * field at bits 2-0. ONE genuine numeric difference this Release's own
 * Gate 0 confirmed rather than assumed: ANDI's own Long "op #,Dn"
 * value is 14(3/0), where EORI/ORI (and ADDI/SUBI before them) all
 * share 16(3/0) - re-read directly from the transcribed source text
 * and cross-checked against handle_andi_l_dn's own real bus-access
 * count (r=3, matching the printed r regardless of the differing n) -
 * the same "n differs, r/w does not" pattern this campaign first
 * documented at Table 8-4's own ** bump cases (R0328/B2).
 *
 * ANDI, EORI, and ORI ALL carry two additional handlers each
 * (`handle_*_b_ccr`, `handle_*_w_sr`) beyond their own 8-mode x 3-size
 * grid - confirmed at this Release's own Gate 0 to implement "ANDI to
 * CCR"/"ANDI to SR" and their EORI/ORI counterparts, which belong to
 * Table 8-12 (Miscellaneous), not Table 8-5. These six forms are
 * DELIBERATELY left ungated (still UNAVAILABLE) by this Release - not
 * an oversight, a scope boundary, owned by whichever future batch
 * reaches Table 8-12.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_andi.c,
 * test_cpu_eori.c, and test_cpu_ori.c - not duplicated here.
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

static void test_andi_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0210u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_ai executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_b_ai publishes 16(3/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_andi_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0239u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_al executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_b_al publishes 24(5/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_andi_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0238u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_aw executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_b_aw publishes 20(4/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_andi_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0228u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_di executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_b_di publishes 20(4/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_andi_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ANDI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0200u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_dn executes");
    /* Table 8-5 ANDI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "andi_b_dn publishes 8(2/0) - Table 8-5 ANDI op #,Dn, standalone complete value");
}

static void test_andi_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0230u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_ix executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_b_ix publishes 22(4/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_andi_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0220u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_pd executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_b_pd publishes 18(3/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_andi_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0218u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_pi executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_b_pi publishes 16(3/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_andi_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0250u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_ai executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_w_ai publishes 16(3/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_andi_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0279u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_al executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_w_al publishes 24(5/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_andi_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0278u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_aw executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_w_aw publishes 20(4/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_andi_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0268u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_di executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_w_di publishes 20(4/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_andi_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ANDI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0240u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_dn executes");
    /* Table 8-5 ANDI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "andi_w_dn publishes 8(2/0) - Table 8-5 ANDI op #,Dn, standalone complete value");
}

static void test_andi_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0270u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_ix executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_w_ix publishes 22(4/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_andi_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0260u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_pd executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_w_pd publishes 18(3/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_andi_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0258u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_pi executes");
    /* Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "andi_w_pi publishes 16(3/1) - Table 8-5 ANDI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_andi_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0290u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_ai executes");
    /* Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(ai): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "andi_l_ai publishes 28(5/2) - Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(ai)");
}

static void test_andi_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x02B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    am_memory_write16(&memory, 0x00000018u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_al executes");
    /* Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(al): 36(7/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 36u &&
          cpu.last_instruction_timing.r == 7u &&
          cpu.last_instruction_timing.w == 2u,
          "andi_l_al publishes 36(7/2) - Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(al)");
}

static void test_andi_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x02B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_aw executes");
    /* Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(aw): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "andi_l_aw publishes 32(6/2) - Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(aw)");
}

static void test_andi_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x02A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_di executes");
    /* Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(di): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "andi_l_di publishes 32(6/2) - Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(di)");
}

static void test_andi_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ANDI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0280u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_dn executes");
    /* Table 8-5 ANDI op #,Dn, standalone complete value: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "andi_l_dn publishes 14(3/0) - Table 8-5 ANDI op #,Dn, standalone complete value");
}

static void test_andi_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x02B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_ix executes");
    /* Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(ix): 34(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 34u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "andi_l_ix publishes 34(6/2) - Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(ix)");
}

static void test_andi_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x02A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_pd executes");
    /* Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(pd): 30(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 30u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "andi_l_pd publishes 30(5/2) - Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(pd)");
}

static void test_andi_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_andi_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ANDI destination EA base */
    opcode = (uint16_t)(0x0298u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_pi executes");
    /* Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(pi): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "andi_l_pi publishes 28(5/2) - Table 8-5 ANDI op #,M base (20, 3, 2) + Table 8-1 EA(pi)");
}

static void test_eori_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A10u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_ai executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_b_ai publishes 16(3/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_eori_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0A39u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_al executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_b_al publishes 24(5/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_eori_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0A38u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_aw executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_b_aw publishes 20(4/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_eori_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A28u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_di executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_b_di publishes 20(4/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_eori_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* EORI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0A00u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_dn executes");
    /* Table 8-5 EORI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "eori_b_dn publishes 8(2/0) - Table 8-5 EORI op #,Dn, standalone complete value");
}

static void test_eori_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A30u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_ix executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_b_ix publishes 22(4/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_eori_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A20u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_pd executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_b_pd publishes 18(3/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_eori_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A18u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_pi executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_b_pi publishes 16(3/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_eori_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A50u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_ai executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_w_ai publishes 16(3/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_eori_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0A79u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_al executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_w_al publishes 24(5/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_eori_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0A78u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_aw executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_w_aw publishes 20(4/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_eori_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A68u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_di executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_w_di publishes 20(4/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_eori_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* EORI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0A40u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_dn executes");
    /* Table 8-5 EORI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "eori_w_dn publishes 8(2/0) - Table 8-5 EORI op #,Dn, standalone complete value");
}

static void test_eori_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A70u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_ix executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_w_ix publishes 22(4/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_eori_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A60u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_pd executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_w_pd publishes 18(3/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_eori_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A58u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_pi executes");
    /* Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "eori_w_pi publishes 16(3/1) - Table 8-5 EORI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_eori_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A90u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_ai executes");
    /* Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(ai): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "eori_l_ai publishes 28(5/2) - Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(ai)");
}

static void test_eori_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0AB9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    am_memory_write16(&memory, 0x00000018u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_al executes");
    /* Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(al): 36(7/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 36u &&
          cpu.last_instruction_timing.r == 7u &&
          cpu.last_instruction_timing.w == 2u,
          "eori_l_al publishes 36(7/2) - Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(al)");
}

static void test_eori_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0AB8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_aw executes");
    /* Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(aw): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "eori_l_aw publishes 32(6/2) - Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(aw)");
}

static void test_eori_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0AA8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_di executes");
    /* Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(di): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "eori_l_di publishes 32(6/2) - Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(di)");
}

static void test_eori_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* EORI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0A80u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_dn executes");
    /* Table 8-5 EORI op #,Dn, standalone complete value: 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "eori_l_dn publishes 16(3/0) - Table 8-5 EORI op #,Dn, standalone complete value");
}

static void test_eori_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0AB0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_ix executes");
    /* Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(ix): 34(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 34u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "eori_l_ix publishes 34(6/2) - Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(ix)");
}

static void test_eori_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0AA0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_pd executes");
    /* Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(pd): 30(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 30u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "eori_l_pd publishes 30(5/2) - Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(pd)");
}

static void test_eori_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_eori_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* EORI destination EA base */
    opcode = (uint16_t)(0x0A98u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_pi executes");
    /* Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(pi): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "eori_l_pi publishes 28(5/2) - Table 8-5 EORI op #,M base (20, 3, 2) + Table 8-1 EA(pi)");
}

static void test_ori_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0010u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_ai executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_b_ai publishes 16(3/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_ori_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0039u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_al executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_b_al publishes 24(5/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_ori_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0038u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_aw executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_b_aw publishes 20(4/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_ori_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0028u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_di executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_b_di publishes 20(4/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_ori_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ORI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0000u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_dn executes");
    /* Table 8-5 ORI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "ori_b_dn publishes 8(2/0) - Table 8-5 ORI op #,Dn, standalone complete value");
}

static void test_ori_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0030u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_ix executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_b_ix publishes 22(4/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_ori_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0020u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_pd executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_b_pd publishes 18(3/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_ori_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0018u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_pi executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_b_pi publishes 16(3/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_ori_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0050u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_ai executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ai): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_w_ai publishes 16(3/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ai)");
}

static void test_ori_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0079u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_al executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(al): 24(5/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_w_al publishes 24(5/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(al)");
}

static void test_ori_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0078u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_aw executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(aw): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_w_aw publishes 20(4/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(aw)");
}

static void test_ori_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0068u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_di executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(di): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_w_di publishes 20(4/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(di)");
}

static void test_ori_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ORI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0040u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_dn executes");
    /* Table 8-5 ORI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "ori_w_dn publishes 8(2/0) - Table 8-5 ORI op #,Dn, standalone complete value");
}

static void test_ori_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0070u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_ix executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ix): 22(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_w_ix publishes 22(4/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(ix)");
}

static void test_ori_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0060u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_pd executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pd): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_w_pd publishes 18(3/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pd)");
}

static void test_ori_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0058u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_pi executes");
    /* Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pi): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "ori_w_pi publishes 16(3/1) - Table 8-5 ORI op #,M base (12, 2, 1) + Table 8-1 EA(pi)");
}

static void test_ori_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0090u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_ai executes");
    /* Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(ai): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "ori_l_ai publishes 28(5/2) - Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(ai)");
}

static void test_ori_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x00B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    am_memory_write16(&memory, 0x00000018u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_al executes");
    /* Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(al): 36(7/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 36u &&
          cpu.last_instruction_timing.r == 7u &&
          cpu.last_instruction_timing.w == 2u,
          "ori_l_al publishes 36(7/2) - Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(al)");
}

static void test_ori_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x00B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_aw executes");
    /* Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(aw): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "ori_l_aw publishes 32(6/2) - Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(aw)");
}

static void test_ori_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x00A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_di executes");
    /* Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(di): 32(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "ori_l_di publishes 32(6/2) - Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(di)");
}

static void test_ori_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* ORI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0080u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_dn executes");
    /* Table 8-5 ORI op #,Dn, standalone complete value: 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "ori_l_dn publishes 16(3/0) - Table 8-5 ORI op #,Dn, standalone complete value");
}

static void test_ori_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x00B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_ix executes");
    /* Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(ix): 34(6/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 34u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 2u,
          "ori_l_ix publishes 34(6/2) - Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(ix)");
}

static void test_ori_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x00A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_pd executes");
    /* Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(pd): 30(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 30u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "ori_l_pd publishes 30(5/2) - Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(pd)");
}

static void test_ori_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_ori_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* ORI destination EA base */
    opcode = (uint16_t)(0x0098u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_pi executes");
    /* Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(pi): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "ori_l_pi publishes 28(5/2) - Table 8-5 ORI op #,M base (20, 3, 2) + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0334 Machine Timing - Batch B7 second slice (ANDI/EORI/ORI) verification ===\n\n");

    test_andi_b_ai_timing();
    test_andi_b_al_timing();
    test_andi_b_aw_timing();
    test_andi_b_di_timing();
    test_andi_b_dn_timing();
    test_andi_b_ix_timing();
    test_andi_b_pd_timing();
    test_andi_b_pi_timing();
    test_andi_w_ai_timing();
    test_andi_w_al_timing();
    test_andi_w_aw_timing();
    test_andi_w_di_timing();
    test_andi_w_dn_timing();
    test_andi_w_ix_timing();
    test_andi_w_pd_timing();
    test_andi_w_pi_timing();
    test_andi_l_ai_timing();
    test_andi_l_al_timing();
    test_andi_l_aw_timing();
    test_andi_l_di_timing();
    test_andi_l_dn_timing();
    test_andi_l_ix_timing();
    test_andi_l_pd_timing();
    test_andi_l_pi_timing();
    test_eori_b_ai_timing();
    test_eori_b_al_timing();
    test_eori_b_aw_timing();
    test_eori_b_di_timing();
    test_eori_b_dn_timing();
    test_eori_b_ix_timing();
    test_eori_b_pd_timing();
    test_eori_b_pi_timing();
    test_eori_w_ai_timing();
    test_eori_w_al_timing();
    test_eori_w_aw_timing();
    test_eori_w_di_timing();
    test_eori_w_dn_timing();
    test_eori_w_ix_timing();
    test_eori_w_pd_timing();
    test_eori_w_pi_timing();
    test_eori_l_ai_timing();
    test_eori_l_al_timing();
    test_eori_l_aw_timing();
    test_eori_l_di_timing();
    test_eori_l_dn_timing();
    test_eori_l_ix_timing();
    test_eori_l_pd_timing();
    test_eori_l_pi_timing();
    test_ori_b_ai_timing();
    test_ori_b_al_timing();
    test_ori_b_aw_timing();
    test_ori_b_di_timing();
    test_ori_b_dn_timing();
    test_ori_b_ix_timing();
    test_ori_b_pd_timing();
    test_ori_b_pi_timing();
    test_ori_w_ai_timing();
    test_ori_w_al_timing();
    test_ori_w_aw_timing();
    test_ori_w_di_timing();
    test_ori_w_dn_timing();
    test_ori_w_ix_timing();
    test_ori_w_pd_timing();
    test_ori_w_pi_timing();
    test_ori_l_ai_timing();
    test_ori_l_al_timing();
    test_ori_l_aw_timing();
    test_ori_l_di_timing();
    test_ori_l_dn_timing();
    test_ori_l_ix_timing();
    test_ori_l_pd_timing();
    test_ori_l_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
