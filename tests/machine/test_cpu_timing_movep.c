/*
 * test_cpu_timing_movep.c
 *
 * Host-Side Automated Validation for R0350 (Machine Timing milestone,
 * data-rollout batch B16): Table 8-13's four MOVEP rows.
 *
 * MOVEP is the campaign's only instruction whose documented read and
 * write counts are BYTE counts: it transfers alternating bytes to or
 * from consecutive odd/even addresses, two bytes at Word size and four
 * at Long, while every other Section 8 table counts word bus cycles.
 * That was verified against all four handlers before any constant was
 * written rather than assumed from the printed numbers, and the model
 * performs exactly the documented accesses - all four cells match, with
 * nothing to disclose.
 *
 * NULL/argument handling, the alternating-byte order and PC
 * advancement are covered by this project's own MOVEP suite.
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

static void test_movep_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movep_timing\n");

    /* movep_l_er: Table 8-13 24(6/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_L_ER_MATCH | (0u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_l_er executes");
    expect(&cpu, 24u, 6u, 0u, "movep_l_er");

    /* movep_l_re: Table 8-13 24(2/4) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_L_RE_MATCH | (0u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_l_re executes");
    expect(&cpu, 24u, 2u, 4u, "movep_l_re");

    /* movep_w_er: Table 8-13 16(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_W_ER_MATCH | (0u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_w_er executes");
    expect(&cpu, 16u, 4u, 0u, "movep_w_er");

    /* movep_w_re: Table 8-13 16(2/2) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_W_RE_MATCH | (0u << 9) | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_w_re executes");
    expect(&cpu, 16u, 2u, 2u, "movep_w_re");

}

int main(void)
{
    printf("=== Aminds R0350 Machine Timing - Batch B16 (Table 8-13 MOVEP) verification ===\n\n");

    test_movep_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
