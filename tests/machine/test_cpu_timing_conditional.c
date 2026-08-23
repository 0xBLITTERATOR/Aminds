/*
 * test_cpu_timing_conditional.c
 *
 * Host-Side Automated Validation for R0345 (Machine Timing milestone,
 * data-rollout batch B11): the 18 remaining Table 8-9 dispatch rows -
 * BRA, BSR and the sixteen DBcc forms. Bcc's own fourteen rows were
 * attached by R0326's proof set, so this Release closes the table.
 *
 * TWO THINGS MAKE THIS BATCH DIFFERENT.
 *
 * 1. DBcc prints THREE outcome-dependent cells, not two:
 *      cc true                       12(2/0)
 *      cc false, count not expired   10(2/0)   (branch taken)
 *      cc false, counter expired     14(3/0)
 *    That extends the outcome-dependent EXACT selection R0341
 *    established for Scc from two constants to three - and unlike Scc,
 *    the cells differ in `r` as well as `n`. resolve_dbcc has exactly
 *    three success paths, one per cell, verified against its body
 *    before any constant was written.
 *
 * 2. BRA and BSR print the SAME cell for Byte and Word displacement.
 *    A byte-displacement branch carries its displacement inside the
 *    opcode and reads no extension word, so it performs one read FEWER
 *    than the printed figure - S-1's fetch-ahead again. R0326's X-P1
 *    anticipated this for BRA.B but conditionally ("if resolver-
 *    shared"), and handle_bra is not resolver-shared; it is therefore
 *    recorded here as X-P8 (BRA.B) and X-P9 (BSR.B) rather than
 *    silently folded into X-P1. DBcc's counter-expired cell is the
 *    third such case, X-P10.
 *
 * This file publishes and asserts the DOCUMENTED figures, per
 * ADR-0014's contract. The real-access side of X-P8/X-P9/X-P10 is
 * asserted separately in test_cpu_timing_access_count.c.
 *
 * Reachability: DBT's condition is unconditionally true, so only its
 * cc-true cell exists; DBRA/DBF's is unconditionally false, so only its
 * two false cells exist. 14 x 3 + 1 + 2 = 45 reachable DBcc forms.
 *
 * NULL/uninitialized-argument handling, opcode correctness, branch
 * targets and PC advancement are already covered by this project's own
 * BRA/BSR/DBcc suites - not duplicated here.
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

static void expect(const am_cpu_t *cpu, unsigned n, unsigned r, unsigned w, const char *what)
{
    char msg[220];
    snprintf(msg, sizeof(msg), "%s publishes %u(%u/%u)", what, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}

static void test_bra_bsr_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_bra_bsr_timing\n");

    /* BRA.B : Table 8-9 10(2/0) - real access is 1 read SHORT (X-P8/X-P9): no extension word exists */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x02u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bra.byte executes");
    expect(&cpu, 10u, 2u, 0u, "bra.byte");

    /* BRA.W : Table 8-9 10(2/0) - real access matches */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x00u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bra.word executes");
    expect(&cpu, 10u, 2u, 0u, "bra.word");

    /* BSR.B : Table 8-9 18(2/2) - real access is 1 read SHORT (X-P8/X-P9): no extension word exists */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSR_MATCH | 0x02u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bsr.byte executes");
    expect(&cpu, 18u, 2u, 2u, "bsr.byte");

    /* BSR.W : Table 8-9 18(2/2) - real access matches */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSR_MATCH | 0x00u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bsr.word executes");
    expect(&cpu, 18u, 2u, 2u, "bsr.word");

}

static void test_dbt_dbra_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_dbt_dbra_timing\n");

    /* DBT: the condition is unconditionally TRUE - only the cc-true cell is reachable */
    /* DBT - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBT_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbt true executes");
    expect(&cpu, 12u, 2u, 0u, "dbt true");

    /* DBRA (DBF): the condition is unconditionally FALSE - only the two false cells are reachable */
    /* DBRA - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBRA_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbra taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbra taken");

    /* DBRA - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBRA_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbra expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbra expired");

}

static void test_dbcc_conditions_a(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_dbcc_conditions_a\n");

    /* DBHI - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBHI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbhi true executes");
    expect(&cpu, 12u, 2u, 0u, "dbhi true");

    /* DBHI - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBHI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbhi taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbhi taken");

    /* DBHI - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBHI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbhi expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbhi expired");

    /* DBLS - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbls true executes");
    expect(&cpu, 12u, 2u, 0u, "dbls true");

    /* DBLS - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbls taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbls taken");

    /* DBLS - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbls expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbls expired");

    /* DBCC - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCC_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcc true executes");
    expect(&cpu, 12u, 2u, 0u, "dbcc true");

    /* DBCC - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCC_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcc taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbcc taken");

    /* DBCC - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCC_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcc expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbcc expired");

    /* DBCS - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcs true executes");
    expect(&cpu, 12u, 2u, 0u, "dbcs true");

    /* DBCS - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcs taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbcs taken");

    /* DBCS - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcs expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbcs expired");

    /* DBNE - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBNE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbne true executes");
    expect(&cpu, 12u, 2u, 0u, "dbne true");

    /* DBNE - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBNE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbne taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbne taken");

    /* DBNE - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBNE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbne expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbne expired");

    /* DBEQ - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBEQ_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbeq true executes");
    expect(&cpu, 12u, 2u, 0u, "dbeq true");

    /* DBEQ - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBEQ_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbeq taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbeq taken");

    /* DBEQ - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBEQ_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbeq expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbeq expired");

    /* DBVC - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVC_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvc true executes");
    expect(&cpu, 12u, 2u, 0u, "dbvc true");

    /* DBVC - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVC_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvc taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbvc taken");

    /* DBVC - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVC_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvc expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbvc expired");

}

static void test_dbcc_conditions_b(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_dbcc_conditions_b\n");

    /* DBVS - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvs true executes");
    expect(&cpu, 12u, 2u, 0u, "dbvs true");

    /* DBVS - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvs taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbvs taken");

    /* DBVS - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVS_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvs expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbvs expired");

    /* DBPL - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBPL_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbpl true executes");
    expect(&cpu, 12u, 2u, 0u, "dbpl true");

    /* DBPL - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBPL_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbpl taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbpl taken");

    /* DBPL - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBPL_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbpl expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbpl expired");

    /* DBMI - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBMI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbmi true executes");
    expect(&cpu, 12u, 2u, 0u, "dbmi true");

    /* DBMI - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBMI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbmi taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbmi taken");

    /* DBMI - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBMI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbmi expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbmi expired");

    /* DBGE - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbge true executes");
    expect(&cpu, 12u, 2u, 0u, "dbge true");

    /* DBGE - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbge taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbge taken");

    /* DBGE - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbge expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbge expired");

    /* DBLT - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLT_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dblt true executes");
    expect(&cpu, 12u, 2u, 0u, "dblt true");

    /* DBLT - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLT_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dblt taken executes");
    expect(&cpu, 10u, 2u, 0u, "dblt taken");

    /* DBLT - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLT_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dblt expired executes");
    expect(&cpu, 14u, 3u, 0u, "dblt expired");

    /* DBGT - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGT_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbgt true executes");
    expect(&cpu, 12u, 2u, 0u, "dbgt true");

    /* DBGT - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGT_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbgt taken executes");
    expect(&cpu, 10u, 2u, 0u, "dbgt taken");

    /* DBGT - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGT_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbgt expired executes");
    expect(&cpu, 14u, 3u, 0u, "dbgt expired");

    /* DBLE - true: Table 8-9 12(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dble true executes");
    expect(&cpu, 12u, 2u, 0u, "dble true");

    /* DBLE - taken: Table 8-9 10(2/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dble taken executes");
    expect(&cpu, 10u, 2u, 0u, "dble taken");

    /* DBLE - expired: Table 8-9 14(3/0) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLE_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dble expired executes");
    expect(&cpu, 14u, 3u, 0u, "dble expired");

}

int main(void)
{
    printf("=== Aminds R0345 Machine Timing - Batch B11 (Table 8-9 Conditional) verification ===\n\n");

    test_bra_bsr_timing();
    test_dbt_dbra_timing();
    test_dbcc_conditions_a();
    test_dbcc_conditions_b();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
