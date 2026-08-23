/*
 * test_cpu_timing_multiprecision.c
 *
 * Host-Side Automated Validation for R0348 (Machine Timing milestone,
 * data-rollout batch B14): Table 8-11's 19 rows - ADDX, SUBX, CMPM,
 * ABCD, SBCD - closing the table.
 *
 * Table 8-11 prints two columns, `op Dn,Dn` and `op M,M`, and the M,M
 * column is predecrement-only on the MC68000 - which is exactly what
 * the dispatch surface holds (`_pd` handlers). CMPM has no register
 * column at all: it exists only as (An)+,(An)+, so the table prints
 * "-" beside its three M,M cells.
 *
 * WHAT IS NOTABLE HERE IS THE ABSENCE OF ANYTHING NOTABLE. Every one
 * of the 19 forms matches its documented r/w exactly against the real
 * bus: no exception-list entry, no numbered convention, no disclosed
 * simplification, no transcription flag. After TAS's bus lock (S-2),
 * MOVEM's extra word (S-3) and four separate prefetch entries
 * (X-P8..X-P12), a table whose figures are simply true of the model as
 * written is worth recording as such rather than passing over.
 *
 * NULL/argument handling, extended-arithmetic semantics, the X flag and
 * PC advancement are covered by this project's own ADDX/SUBX/CMPM/
 * ABCD/SBCD suites - not duplicated here.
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
    char msg[200];
    snprintf(msg, sizeof(msg), "%s publishes %u(%u/%u)", what, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}

static void test_addx_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_addx_timing\n");

    /* addx_b: Table 8-11 op Dn,Dn 4(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_B_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_b executes");
    expect(&cpu, 4u, 1u, 0u, "addx_b");

    /* addx_b_pd: Table 8-11 op M,M 18(3/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_B_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_b_pd executes");
    expect(&cpu, 18u, 3u, 1u, "addx_b_pd");

    /* addx_l: Table 8-11 op Dn,Dn 8(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_L_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_l executes");
    expect(&cpu, 8u, 1u, 0u, "addx_l");

    /* addx_l_pd: Table 8-11 op M,M 30(5/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_L_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_l_pd executes");
    expect(&cpu, 30u, 5u, 2u, "addx_l_pd");

    /* addx_w: Table 8-11 op Dn,Dn 4(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_W_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_w executes");
    expect(&cpu, 4u, 1u, 0u, "addx_w");

    /* addx_w_pd: Table 8-11 op M,M 18(3/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_W_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_w_pd executes");
    expect(&cpu, 18u, 3u, 1u, "addx_w_pd");

}

static void test_subx_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_subx_timing\n");

    /* subx_b: Table 8-11 op Dn,Dn 4(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_B_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_b executes");
    expect(&cpu, 4u, 1u, 0u, "subx_b");

    /* subx_b_pd: Table 8-11 op M,M 18(3/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_B_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_b_pd executes");
    expect(&cpu, 18u, 3u, 1u, "subx_b_pd");

    /* subx_l: Table 8-11 op Dn,Dn 8(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_L_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_l executes");
    expect(&cpu, 8u, 1u, 0u, "subx_l");

    /* subx_l_pd: Table 8-11 op M,M 30(5/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_L_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_l_pd executes");
    expect(&cpu, 30u, 5u, 2u, "subx_l_pd");

    /* subx_w: Table 8-11 op Dn,Dn 4(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_W_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_w executes");
    expect(&cpu, 4u, 1u, 0u, "subx_w");

    /* subx_w_pd: Table 8-11 op M,M 18(3/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_W_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_w_pd executes");
    expect(&cpu, 18u, 3u, 1u, "subx_w_pd");

}

static void test_cmpm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpm_timing\n");

    /* cmpm_b: Table 8-11 op M,M 12(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPM_B_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpm_b executes");
    expect(&cpu, 12u, 3u, 0u, "cmpm_b");

    /* cmpm_l: Table 8-11 op M,M 20(5/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPM_L_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpm_l executes");
    expect(&cpu, 20u, 5u, 0u, "cmpm_l");

    /* cmpm_w: Table 8-11 op M,M 12(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPM_W_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpm_w executes");
    expect(&cpu, 12u, 3u, 0u, "cmpm_w");

}

static void test_bcd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_bcd_timing\n");

    /* abcd: Table 8-11 op Dn,Dn 6(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ABCD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "abcd executes");
    expect(&cpu, 6u, 1u, 0u, "abcd");

    /* abcd_pd: Table 8-11 op M,M 18(3/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ABCD_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "abcd_pd executes");
    expect(&cpu, 18u, 3u, 1u, "abcd_pd");

    /* sbcd: Table 8-11 op Dn,Dn 6(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SBCD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sbcd executes");
    expect(&cpu, 6u, 1u, 0u, "sbcd");

    /* sbcd_pd: Table 8-11 op M,M 18(3/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_SBCD_PD_MATCH | (1u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sbcd_pd executes");
    expect(&cpu, 18u, 3u, 1u, "sbcd_pd");

}

int main(void)
{
    printf("=== Aminds R0348 Machine Timing - Batch B14 (Table 8-11 Multiprecision) verification ===\n\n");

    test_addx_timing();
    test_subx_timing();
    test_cmpm_timing();
    test_bcd_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
