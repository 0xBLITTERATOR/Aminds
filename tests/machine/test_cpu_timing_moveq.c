/*
 * test_cpu_timing_moveq.c
 *
 * Host-Side Automated Validation for R0336 (Machine Timing milestone,
 * data-rollout batch B7, fourth slice): the single MOVEQ dispatch row
 * of Table 8-5's own MOVEQ row (transcribed in R0325's Research
 * record, finding F-10).
 *
 * MOVEQ is the smallest possible slice in this campaign: exactly one
 * dispatch row (`k_opcode_table`'s own MOVEQ entry), one printed value
 * (`4(1/0)`), no addressing-mode surface at all. Its own opcode
 * encoding is also genuinely different from every other Table 8-5
 * mnemonic this campaign has attached: the destination register sits
 * at bits 11-9 (Table 8-4's own convention, not the ADDI-family's
 * bits-2-0 convention), and the "immediate" is the low byte of the
 * opcode word itself (bits 7-0, sign-extended to 32 bits) - confirmed
 * directly against `handle_moveq`'s own body (`(void)memory;`, zero
 * bus access beyond the dispatcher's own opcode fetch, `cpu->pc += 2u`
 * with no extension word at all) before this file was written.
 *
 * Three forms are exercised - different destination registers and
 * both positive and negative immediate values - not because the
 * timing could plausibly differ (it cannot: the handler's own bus
 * behaviour does not depend on the register index or the immediate's
 * own value), but to confirm the published cell is genuinely
 * value-independent, not an artifact of one particular test case.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_moveq.c - not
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

static void test_moveq_d0_positive_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_moveq_d0_positive_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x7000u | (0u << 9) | 0x2Au); /* MOVEQ #$2A,D0 */
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "moveq_d0_positive executes");
    /* Table 8-5 MOVEQ, single printed value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "moveq_d0_positive publishes 4(1/0) - Table 8-5 MOVEQ, single printed value");
}

static void test_moveq_d7_negative_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_moveq_d7_negative_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x7000u | (7u << 9) | 0xFFu); /* MOVEQ #-1,D7 */
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "moveq_d7_negative executes");
    /* Table 8-5 MOVEQ, single printed value: 4(1/0) - register index and immediate value do not affect timing */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "moveq_d7_negative publishes 4(1/0) - Table 8-5 MOVEQ, single printed value");
}

static void test_moveq_d3_zero_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_moveq_d3_zero_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x7000u | (3u << 9) | 0x00u); /* MOVEQ #0,D3 */
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "moveq_d3_zero executes");
    /* Table 8-5 MOVEQ, single printed value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "moveq_d3_zero publishes 4(1/0) - Table 8-5 MOVEQ, single printed value");
}

int main(void)
{
    printf("=== Aminds R0336 Machine Timing - Batch B7 fourth slice (MOVEQ) verification ===\n\n");

    test_moveq_d0_positive_timing();
    test_moveq_d7_negative_timing();
    test_moveq_d3_zero_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
