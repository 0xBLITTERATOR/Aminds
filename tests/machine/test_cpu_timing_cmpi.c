/*
 * test_cpu_timing_cmpi.c
 *
 * Host-Side Automated Validation for R0335 (Machine Timing milestone,
 * data-rollout batch B7, third slice): the 24 CMPI.B/W/L dispatch rows
 * of Table 8-5's own CMPI row (transcribed in R0325's Research record,
 * finding F-10).
 *
 * CMPI shares R0333/R0334's own single-register-field opcode
 * convention and standalone "op #,Dn" column, but its own "op #,M"
 * column is genuinely different from ADDI/SUBI/ANDI/EORI/ORI's own:
 * CMPI only ever compares against memory, it never writes back - the
 * same "compare never stores" shape CMP itself had at Table 8-4
 * (R0332/B6). Confirmed directly against handle_cmpi_b_ai: a real
 * am_memory_read8 against the destination, with NO corresponding
 * am_memory_write8 anywhere in the handler - w=0 throughout, for every
 * form at every size. CMPI's own "op #,M" base (8(2/0) at B/W,
 * 12(3/0) at L) is correspondingly much smaller than ADDI's own
 * memory-destination base (12(2/1) at B/W, 20(3/2) at L), consistent
 * with performing no write and one fewer bus cycle's worth of work.
 *
 * CMPI's own Long "op #,Dn" value (14(3/0)) happens to match ANDI's
 * own Long value from R0334 - noted as an observed fact, not offered
 * as an explanation, since no primary-source statement connecting the
 * two was found (No Fabricated Knowledge, Manifest Sec 6.4).
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_cmpi.c - not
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

static void test_cmpi_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C10u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_ai executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ai), read-only: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_ai publishes 12(3/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ai), read-only");
}

static void test_cmpi_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0C39u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_al executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(al), read-only: 20(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_al publishes 20(5/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(al), read-only");
}

static void test_cmpi_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0C38u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_aw executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(aw), read-only: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_aw publishes 16(4/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(aw), read-only");
}

static void test_cmpi_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C28u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_di executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(di), read-only: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_di publishes 16(4/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(di), read-only");
}

static void test_cmpi_b_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* CMPI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0C00u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_dn executes");
    /* Table 8-5 CMPI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_dn publishes 8(2/0) - Table 8-5 CMPI op #,Dn, standalone complete value");
}

static void test_cmpi_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C30u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_ix executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ix), read-only: 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_ix publishes 18(4/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ix), read-only");
}

static void test_cmpi_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C20u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_pd executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pd), read-only: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_pd publishes 14(3/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pd), read-only");
}

static void test_cmpi_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C18u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_pi executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pi), read-only: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_b_pi publishes 12(3/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pi), read-only");
}

static void test_cmpi_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C50u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_ai executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ai), read-only: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_ai publishes 12(3/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ai), read-only");
}

static void test_cmpi_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0C79u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_al executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(al), read-only: 20(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_al publishes 20(5/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(al), read-only");
}

static void test_cmpi_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0C78u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_aw executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(aw), read-only: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_aw publishes 16(4/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(aw), read-only");
}

static void test_cmpi_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C68u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_di executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(di), read-only: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_di publishes 16(4/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(di), read-only");
}

static void test_cmpi_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* CMPI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0C40u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_dn executes");
    /* Table 8-5 CMPI op #,Dn, standalone complete value: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_dn publishes 8(2/0) - Table 8-5 CMPI op #,Dn, standalone complete value");
}

static void test_cmpi_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C70u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_ix executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ix), read-only: 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_ix publishes 18(4/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(ix), read-only");
}

static void test_cmpi_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C60u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_pd executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pd), read-only: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_pd publishes 14(3/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pd), read-only");
}

static void test_cmpi_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C58u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_pi executes");
    /* Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pi), read-only: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_w_pi publishes 12(3/0) - Table 8-5 CMPI op #,M base (8, 2, 0) + Table 8-1 EA(pi), read-only");
}

static void test_cmpi_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C90u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_ai executes");
    /* Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(ai), read-only: 20(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_ai publishes 20(5/0) - Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(ai), read-only");
}

static void test_cmpi_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0CB9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    am_memory_write16(&memory, 0x00000018u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_al executes");
    /* Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(al), read-only: 28(7/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 7u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_al publishes 28(7/0) - Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(al), read-only");
}

static void test_cmpi_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x0CB8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_aw executes");
    /* Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(aw), read-only: 24(6/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_aw publishes 24(6/0) - Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(aw), read-only");
}

static void test_cmpi_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0CA8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_di executes");
    /* Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(di), read-only: 24(6/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_di publishes 24(6/0) - Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(di), read-only");
}

static void test_cmpi_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* CMPI destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x0C80u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_dn executes");
    /* Table 8-5 CMPI op #,Dn, standalone complete value: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_dn publishes 14(3/0) - Table 8-5 CMPI op #,Dn, standalone complete value");
}

static void test_cmpi_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0CB0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    am_memory_write16(&memory, 0x00000016u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_ix executes");
    /* Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(ix), read-only: 26(6/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 6u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_ix publishes 26(6/0) - Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(ix), read-only");
}

static void test_cmpi_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0CA0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_pd executes");
    /* Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(pd), read-only: 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_pd publishes 22(5/0) - Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(pd), read-only");
}

static void test_cmpi_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpi_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CMPI destination EA base */
    opcode = (uint16_t)(0x0C98u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_pi executes");
    /* Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(pi), read-only: 20(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpi_l_pi publishes 20(5/0) - Table 8-5 CMPI op #,M base (12, 3, 0) + Table 8-1 EA(pi), read-only");
}

int main(void)
{
    printf("=== Aminds R0335 Machine Timing - Batch B7 third slice (CMPI) verification ===\n\n");

    test_cmpi_b_ai_timing();
    test_cmpi_b_al_timing();
    test_cmpi_b_aw_timing();
    test_cmpi_b_di_timing();
    test_cmpi_b_dn_timing();
    test_cmpi_b_ix_timing();
    test_cmpi_b_pd_timing();
    test_cmpi_b_pi_timing();
    test_cmpi_w_ai_timing();
    test_cmpi_w_al_timing();
    test_cmpi_w_aw_timing();
    test_cmpi_w_di_timing();
    test_cmpi_w_dn_timing();
    test_cmpi_w_ix_timing();
    test_cmpi_w_pd_timing();
    test_cmpi_w_pi_timing();
    test_cmpi_l_ai_timing();
    test_cmpi_l_al_timing();
    test_cmpi_l_aw_timing();
    test_cmpi_l_di_timing();
    test_cmpi_l_dn_timing();
    test_cmpi_l_ix_timing();
    test_cmpi_l_pd_timing();
    test_cmpi_l_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
