/*
 * test_cpu_timing_nbcd.c
 *
 * Host-Side Automated Validation for R0339 (Machine Timing milestone,
 * data-rollout batch B8, second slice): the 8 NBCD dispatch rows of
 * Table 8-6's own NBCD row (transcribed in R0325's Research record,
 * finding F-10).
 *
 * NBCD is Byte-only (Register=6(1/0), Memory=8(1/1)+ - a single size,
 * no B/W/L split at all) and shares CLR/NEG/NEGX/NOT's own exact shape
 * (R0338/B8 slice 1): the bare handler name (`handle_nbcd`, no suffix)
 * is the Register form, and its own memory forms perform a real
 * destination read followed by a real write - confirmed directly
 * against handle_nbcd_ai before this file was written. NBCD's own BCD
 * (packed decimal) arithmetic is irrelevant to timing data; only the
 * bus-access shape matters here.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_nbcd.c - not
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

static void test_nbcd_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x4800u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_reg executes");
    /* Table 8-6 NBCD Register, standalone complete value: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "nbcd_reg publishes 6(1/0) - Table 8-6 NBCD Register, standalone complete value");
}

static void test_nbcd_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4810u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_ai executes");
    /* Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "nbcd_ai publishes 12(2/1) - Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_nbcd_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4818u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_pi executes");
    /* Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "nbcd_pi publishes 12(2/1) - Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_nbcd_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4820u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_pd executes");
    /* Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "nbcd_pd publishes 14(2/1) - Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_nbcd_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4828u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_di executes");
    /* Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "nbcd_di publishes 16(3/1) - Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_nbcd_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4830u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_ix executes");
    /* Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "nbcd_ix publishes 18(3/1) - Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_nbcd_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x4838u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_aw executes");
    /* Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "nbcd_aw publishes 16(3/1) - Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_nbcd_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_nbcd_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x4839u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_al executes");
    /* Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "nbcd_al publishes 20(4/1) - Table 8-6 NBCD Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

int main(void)
{
    printf("=== Aminds R0339 Machine Timing - Batch B8 second slice (NBCD) verification ===\n\n");

    test_nbcd_reg_timing();
    test_nbcd_ai_timing();
    test_nbcd_pi_timing();
    test_nbcd_pd_timing();
    test_nbcd_di_timing();
    test_nbcd_ix_timing();
    test_nbcd_aw_timing();
    test_nbcd_al_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
