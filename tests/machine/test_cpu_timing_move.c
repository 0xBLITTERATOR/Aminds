/*
 * test_cpu_timing_move.c
 *
 * Host-Side Automated Validation for R0327 (Machine Timing milestone,
 * data-rollout batch B1): the 76 MOVE.B/W/L and MOVEA.W/L dispatch rows
 * of Tables 8-2/8-3 (the M68000 User's Manual's Move Byte/Word and Move
 * Long instruction-timing matrices, transcribed in R0325's Research
 * record, finding F-10) that R0326's own proof set left un-attached.
 * Two forms in this same family - MOVE.L Dn,(An) and MOVE.W (An),Dn -
 * were already attached by R0326 itself and are not repeated here.
 *
 * Every expected n(r/w) below is transcribed INDEPENDENTLY from the
 * printed table cell (named in each test's own comment by row and
 * column), not copied from the implementation constants in am_cpu.c -
 * the double-entry defence ADR-0014 established at R0326 and this
 * batch's own Gate 0/1 planning committed to reusing. A second,
 * machine-independent transcription pass (a direct regex parse of the
 * same markdown table, run separately from the hand-typed values used
 * to generate this file) found zero disagreements across all 76 rows
 * before this file was written.
 *
 * Register convention used throughout, chosen for economy, not
 * semantics (every value is timing-irrelevant - only the ACCESS PATTERN
 * a real opcode encoding forces is what these tests exercise): register
 * 0 (D0 or A0) always plays whichever role needs an effective-address
 * BASE register or a plain register-direct read on the "addressing
 * mode" side of a form; register 1 (D1 or A1, or A1 alone for MOVEA's
 * always-present destination) always plays the Dn-direct or MOVEA-
 * destination role. An index register inside a (d8,An,Xn) extension
 * word is always D0 as well (0x0800 = index D0, Long, disp8 0) - a
 * separate encoded field from the opcode's own register selectors, so
 * this never collides with register 0's other use as a base register.
 * Base address 0x100 and absolute address 0x200 are both even and well
 * inside the 512 KiB chip window (ADR-0016) with room for every access size in either
 * direction, including predecrement's An-4 and postincrement's An+4.
 *
 * NULL/uninitialized-argument handling, opcode value correctness (the
 * actual data moved) and PC advancement are already fully covered by
 * test_cpu_move.c - not duplicated here. This file asserts exactly one
 * new fact per form: that the timing field new since R0326
 * (am_cpu_t.last_instruction_timing) matches the documented cell.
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

static void test_movea_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2050u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_ai executes");
    /* Table 8-3, row (An), column An, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_ai publishes Table 8-3 row (An) column An: 12(3/0)");
}

static void test_movea_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x2079u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_al executes");
    /* Table 8-3, row (xxx).L, column An, printed: 20(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_al publishes Table 8-3 row (xxx).L column An: 20(5/0)");
}

static void test_movea_l_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2048u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_an executes");
    /* Table 8-3, row An, column An, printed: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_an publishes Table 8-3 row An column An: 4(1/0)");
}

static void test_movea_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x2078u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_aw executes");
    /* Table 8-3, row (xxx).W, column An, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_aw publishes Table 8-3 row (xxx).W column An: 16(4/0)");
}

static void test_movea_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2068u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_di executes");
    /* Table 8-3, row (d16,An), column An, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_di publishes Table 8-3 row (d16,An) column An: 16(4/0)");
}

static void test_movea_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2040u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_dn executes");
    /* Table 8-3, row Dn, column An, printed: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_dn publishes Table 8-3 row Dn column An: 4(1/0)");
}

static void test_movea_l_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x207Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_imm executes");
    /* Table 8-3, row #<data>, column An, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_imm publishes Table 8-3 row #<data> column An: 12(3/0)");
}

static void test_movea_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2070u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_ix executes");
    /* Table 8-3, row (d8,An,Xn), column An, printed: 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_ix publishes Table 8-3 row (d8,An,Xn) column An: 18(4/0)");
}

static void test_movea_l_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x207Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_pcdi executes");
    /* Table 8-3, row (d16,PC), column An, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_pcdi publishes Table 8-3 row (d16,PC) column An: 16(4/0)");
}

static void test_movea_l_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x207Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_pcix executes");
    /* Table 8-3, row (d8,PC,Xn), column An, printed: 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_pcix publishes Table 8-3 row (d8,PC,Xn) column An: 18(4/0)");
}

static void test_movea_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2060u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_pd executes");
    /* Table 8-3, row -(An), column An, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_pd publishes Table 8-3 row -(An) column An: 14(3/0)");
}

static void test_movea_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2058u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_pi executes");
    /* Table 8-3, row (An)+, column An, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_l_pi publishes Table 8-3 row (An)+ column An: 12(3/0)");
}

static void test_movea_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3050u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_ai executes");
    /* Table 8-2, row (An), column An, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_ai publishes Table 8-2 row (An) column An: 8(2/0)");
}

static void test_movea_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x3079u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_al executes");
    /* Table 8-2, row (xxx).L, column An, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_al publishes Table 8-2 row (xxx).L column An: 16(4/0)");
}

static void test_movea_w_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3048u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_an executes");
    /* Table 8-2, row An, column An, printed: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_an publishes Table 8-2 row An column An: 4(1/0)");
}

static void test_movea_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x3078u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_aw executes");
    /* Table 8-2, row (xxx).W, column An, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_aw publishes Table 8-2 row (xxx).W column An: 12(3/0)");
}

static void test_movea_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3068u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_di executes");
    /* Table 8-2, row (d16,An), column An, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_di publishes Table 8-2 row (d16,An) column An: 12(3/0)");
}

static void test_movea_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3040u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_dn executes");
    /* Table 8-2, row Dn, column An, printed: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_dn publishes Table 8-2 row Dn column An: 4(1/0)");
}

static void test_movea_w_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x307Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_imm executes");
    /* Table 8-2, row #<data>, column An, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_imm publishes Table 8-2 row #<data> column An: 8(2/0)");
}

static void test_movea_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3070u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_ix executes");
    /* Table 8-2, row (d8,An,Xn), column An, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_ix publishes Table 8-2 row (d8,An,Xn) column An: 14(3/0)");
}

static void test_movea_w_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x307Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_pcdi executes");
    /* Table 8-2, row (d16,PC), column An, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_pcdi publishes Table 8-2 row (d16,PC) column An: 12(3/0)");
}

static void test_movea_w_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0x307Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_pcix executes");
    /* Table 8-2, row (d8,PC,Xn), column An, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_pcix publishes Table 8-2 row (d8,PC,Xn) column An: 14(3/0)");
}

static void test_movea_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3060u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_pd executes");
    /* Table 8-2, row -(An), column An, printed: 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_pd publishes Table 8-2 row -(An) column An: 10(2/0)");
}

static void test_movea_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movea_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* MOVEA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3058u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_pi executes");
    /* Table 8-2, row (An)+, column An, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "movea_w_pi publishes Table 8-2 row (An)+ column An: 8(2/0)");
}

static void test_move_b_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1010u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_ai_dn executes");
    /* Table 8-2, row (An), column Dn, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_ai_dn publishes Table 8-2 row (An) column Dn: 8(2/0)");
}

static void test_move_b_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1039u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_al_dn executes");
    /* Table 8-2, row (xxx).L, column Dn, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_al_dn publishes Table 8-2 row (xxx).L column Dn: 16(4/0)");
}

static void test_move_b_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1038u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_aw_dn executes");
    /* Table 8-2, row (xxx).W, column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_aw_dn publishes Table 8-2 row (xxx).W column Dn: 12(3/0)");
}

static void test_move_b_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_di_dn executes");
    /* Table 8-2, row (d16,An), column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_di_dn publishes Table 8-2 row (d16,An) column Dn: 12(3/0)");
}

static void test_move_b_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x1080u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_ai executes");
    /* Table 8-2, row Dn, column (An), printed: 8(1/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 1u,
          "move_b_dn_ai publishes Table 8-2 row Dn column (An): 8(1/1)");
}

static void test_move_b_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x13C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_al executes");
    /* Table 8-2, row Dn, column (xxx).L, printed: 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "move_b_dn_al publishes Table 8-2 row Dn column (xxx).L: 16(3/1)");
}

static void test_move_b_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x11C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_aw executes");
    /* Table 8-2, row Dn, column (xxx).W, printed: 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "move_b_dn_aw publishes Table 8-2 row Dn column (xxx).W: 12(2/1)");
}

static void test_move_b_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x1140u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_di executes");
    /* Table 8-2, row Dn, column (d16,An), printed: 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "move_b_dn_di publishes Table 8-2 row Dn column (d16,An): 12(2/1)");
}

static void test_move_b_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_dn executes");
    /* Table 8-2, row Dn, column Dn, printed: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_dn_dn publishes Table 8-2 row Dn column Dn: 4(1/0)");
}

static void test_move_b_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x1180u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_ix executes");
    /* Table 8-2, row Dn, column (d8,An,Xn), printed: 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "move_b_dn_ix publishes Table 8-2 row Dn column (d8,An,Xn): 14(2/1)");
}

static void test_move_b_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x1100u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_pd executes");
    /* Table 8-2, row Dn, column -(An), printed: 8(1/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 1u,
          "move_b_dn_pd publishes Table 8-2 row Dn column -(An): 8(1/1)");
}

static void test_move_b_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x10C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_pi executes");
    /* Table 8-2, row Dn, column (An)+, printed: 8(1/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 1u,
          "move_b_dn_pi publishes Table 8-2 row Dn column (An)+: 8(1/1)");
}

static void test_move_b_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x103Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_imm_dn executes");
    /* Table 8-2, row #<data>, column Dn, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_imm_dn publishes Table 8-2 row #<data> column Dn: 8(2/0)");
}

static void test_move_b_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_ix_dn executes");
    /* Table 8-2, row (d8,An,Xn), column Dn, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_ix_dn publishes Table 8-2 row (d8,An,Xn) column Dn: 14(3/0)");
}

static void test_move_b_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x103Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_pcdi_dn executes");
    /* Table 8-2, row (d16,PC), column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_pcdi_dn publishes Table 8-2 row (d16,PC) column Dn: 12(3/0)");
}

static void test_move_b_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x103Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_pcix_dn executes");
    /* Table 8-2, row (d8,PC,Xn), column Dn, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_pcix_dn publishes Table 8-2 row (d8,PC,Xn) column Dn: 14(3/0)");
}

static void test_move_b_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_pd_dn executes");
    /* Table 8-2, row -(An), column Dn, printed: 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_pd_dn publishes Table 8-2 row -(An) column Dn: 10(2/0)");
}

static void test_move_b_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_b_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x1018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_pi_dn executes");
    /* Table 8-2, row (An)+, column Dn, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "move_b_pi_dn publishes Table 8-2 row (An)+ column Dn: 8(2/0)");
}

static void test_move_l_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2010u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_ai_dn executes");
    /* Table 8-3, row (An), column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_ai_dn publishes Table 8-3 row (An) column Dn: 12(3/0)");
}

static void test_move_l_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2039u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_al_dn executes");
    /* Table 8-3, row (xxx).L, column Dn, printed: 20(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_al_dn publishes Table 8-3 row (xxx).L column Dn: 20(5/0)");
}

static void test_move_l_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2038u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_aw_dn executes");
    /* Table 8-3, row (xxx).W, column Dn, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_aw_dn publishes Table 8-3 row (xxx).W column Dn: 16(4/0)");
}

static void test_move_l_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_di_dn executes");
    /* Table 8-3, row (d16,An), column Dn, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_di_dn publishes Table 8-3 row (d16,An) column Dn: 16(4/0)");
}

static void test_move_l_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x23C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_al executes");
    /* Table 8-3, row Dn, column (xxx).L, printed: 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "move_l_dn_al publishes Table 8-3 row Dn column (xxx).L: 20(3/2)");
}

static void test_move_l_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x21C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_aw executes");
    /* Table 8-3, row Dn, column (xxx).W, printed: 16(2/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 2u,
          "move_l_dn_aw publishes Table 8-3 row Dn column (xxx).W: 16(2/2)");
}

static void test_move_l_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2140u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_di executes");
    /* Table 8-3, row Dn, column (d16,An), printed: 16(2/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 2u,
          "move_l_dn_di publishes Table 8-3 row Dn column (d16,An): 16(2/2)");
}

static void test_move_l_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_dn executes");
    /* Table 8-3, row Dn, column Dn, printed: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_dn_dn publishes Table 8-3 row Dn column Dn: 4(1/0)");
}

static void test_move_l_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2180u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_ix executes");
    /* Table 8-3, row Dn, column (d8,An,Xn), printed: 18(2/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 2u,
          "move_l_dn_ix publishes Table 8-3 row Dn column (d8,An,Xn): 18(2/2)");
}

static void test_move_l_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x2100u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_pd executes");
    /* Table 8-3, row Dn, column -(An), printed: 12(1/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 2u,
          "move_l_dn_pd publishes Table 8-3 row Dn column -(An): 12(1/2)");
}

static void test_move_l_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x20C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_pi executes");
    /* Table 8-3, row Dn, column (An)+, printed: 12(1/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 2u,
          "move_l_dn_pi publishes Table 8-3 row Dn column (An)+: 12(1/2)");
}

static void test_move_l_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x203Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_imm_dn executes");
    /* Table 8-3, row #<data>, column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_imm_dn publishes Table 8-3 row #<data> column Dn: 12(3/0)");
}

static void test_move_l_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_ix_dn executes");
    /* Table 8-3, row (d8,An,Xn), column Dn, printed: 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_ix_dn publishes Table 8-3 row (d8,An,Xn) column Dn: 18(4/0)");
}

static void test_move_l_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x203Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_pcdi_dn executes");
    /* Table 8-3, row (d16,PC), column Dn, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_pcdi_dn publishes Table 8-3 row (d16,PC) column Dn: 16(4/0)");
}

static void test_move_l_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x203Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_pcix_dn executes");
    /* Table 8-3, row (d8,PC,Xn), column Dn, printed: 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_pcix_dn publishes Table 8-3 row (d8,PC,Xn) column Dn: 18(4/0)");
}

static void test_move_l_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_pd_dn executes");
    /* Table 8-3, row -(An), column Dn, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_pd_dn publishes Table 8-3 row -(An) column Dn: 14(3/0)");
}

static void test_move_l_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x2018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_pi_dn executes");
    /* Table 8-3, row (An)+, column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_l_pi_dn publishes Table 8-3 row (An)+ column Dn: 12(3/0)");
}

static void test_move_w_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3039u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_al_dn executes");
    /* Table 8-2, row (xxx).L, column Dn, printed: 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_al_dn publishes Table 8-2 row (xxx).L column Dn: 16(4/0)");
}

static void test_move_w_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3038u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_aw_dn executes");
    /* Table 8-2, row (xxx).W, column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_aw_dn publishes Table 8-2 row (xxx).W column Dn: 12(3/0)");
}

static void test_move_w_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_di_dn executes");
    /* Table 8-2, row (d16,An), column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_di_dn publishes Table 8-2 row (d16,An) column Dn: 12(3/0)");
}

static void test_move_w_dn_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3080u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_ai executes");
    /* Table 8-2, row Dn, column (An), printed: 8(1/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 1u,
          "move_w_dn_ai publishes Table 8-2 row Dn column (An): 8(1/1)");
}

static void test_move_w_dn_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x33C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_al executes");
    /* Table 8-2, row Dn, column (xxx).L, printed: 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "move_w_dn_al publishes Table 8-2 row Dn column (xxx).L: 16(3/1)");
}

static void test_move_w_dn_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x31C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_aw executes");
    /* Table 8-2, row Dn, column (xxx).W, printed: 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "move_w_dn_aw publishes Table 8-2 row Dn column (xxx).W: 12(2/1)");
}

static void test_move_w_dn_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3140u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_di executes");
    /* Table 8-2, row Dn, column (d16,An), printed: 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "move_w_dn_di publishes Table 8-2 row Dn column (d16,An): 12(2/1)");
}

static void test_move_w_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_dn executes");
    /* Table 8-2, row Dn, column Dn, printed: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_dn_dn publishes Table 8-2 row Dn column Dn: 4(1/0)");
}

static void test_move_w_dn_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3180u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_ix executes");
    /* Table 8-2, row Dn, column (d8,An,Xn), printed: 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "move_w_dn_ix publishes Table 8-2 row Dn column (d8,An,Xn): 14(2/1)");
}

static void test_move_w_dn_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x3100u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_pd executes");
    /* Table 8-2, row Dn, column -(An), printed: 8(1/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 1u,
          "move_w_dn_pd publishes Table 8-2 row Dn column -(An): 8(1/1)");
}

static void test_move_w_dn_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_dn_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x30C0u | (0u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_pi executes");
    /* Table 8-2, row Dn, column (An)+, printed: 8(1/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 1u,
          "move_w_dn_pi publishes Table 8-2 row Dn column (An)+: 8(1/1)");
}

static void test_move_w_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x303Cu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_imm_dn executes");
    /* Table 8-2, row #<data>, column Dn, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_imm_dn publishes Table 8-2 row #<data> column Dn: 8(2/0)");
}

static void test_move_w_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_ix_dn executes");
    /* Table 8-2, row (d8,An,Xn), column Dn, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_ix_dn publishes Table 8-2 row (d8,An,Xn) column Dn: 14(3/0)");
}

static void test_move_w_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x303Au | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_pcdi_dn executes");
    /* Table 8-2, row (d16,PC), column Dn, printed: 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_pcdi_dn publishes Table 8-2 row (d16,PC) column Dn: 12(3/0)");
}

static void test_move_w_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x303Bu | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_pcix_dn executes");
    /* Table 8-2, row (d8,PC,Xn), column Dn, printed: 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_pcix_dn publishes Table 8-2 row (d8,PC,Xn) column Dn: 14(3/0)");
}

static void test_move_w_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_pd_dn executes");
    /* Table 8-2, row -(An), column Dn, printed: 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_pd_dn publishes Table 8-2 row -(An) column Dn: 10(2/0)");
}

static void test_move_w_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    opcode = (uint16_t)(0x3018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_pi_dn executes");
    /* Table 8-2, row (An)+, column Dn, printed: 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "move_w_pi_dn publishes Table 8-2 row (An)+ column Dn: 8(2/0)");
}

/*
 * R0391 - THE LAST QUARANTINED CELL, RESOLVED. Was asserted as an
 * absence from R0361; now asserted as the page-verified value.
 *
 * MOVE.L (d16,PC),(xxx).L is printed 32(5/2) in Table 8-3 while the
 * table's own additive structure requires 32(6/2), and the access
 * pattern agrees with the structure (opcode 1 + displacement word 1 +
 * source long 2 + destination address words 2 = 6 reads). That is the
 * discrepancy research finding F-10 flagged at R0325; R0326 quarantined
 * the cell, R0327 explicitly left it untouched, and R0361 implemented
 * the form while still withholding its data.
 *
 * ADR-0014 Decision 5 permits a flagged cell to carry data after a
 * PAGE-IMAGE VERIFICATION. Francesco supplied page images of Tables
 * 8-2 and 8-3 on 2026-08-26; they confirm 32(5/2) as printed, and
 * confirm the other 191 matrix cells against what was already stored.
 * The condition the ADR names is met, so the cell carries the printed
 * value and the row publishes.
 *
 * THE READ COUNT REMAINS ANOMALOUS ON PURPOSE. Two independent
 * arguments give 6 and the page gives 5. ADR-0014 Decision 1 defines
 * r/w as "the DOCUMENTED word bus-cycle counts" - the documented
 * figure is precisely what the field holds, so 5 is what belongs here.
 * If this project ever needs the count of accesses actually performed,
 * that is a different quantity and needs its own field, not a quiet
 * correction of this one.
 */
static void test_move_l_pcdi_al_publishes_the_page_verified_cell(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t stored = 0u;

    printf("test_move_l_pcdi_al_publishes_the_page_verified_cell\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* MOVE.L (d16,PC),(xxx).L - 0x23FA, the only fixed encoding in the
     * matrix whose both operands are sub-modes of mode 7. */
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_MOVE_L_PCDI_AL_MATCH);
    am_memory_write16(&memory, 0x00000012u, 0x01EEu); /* 0x12 + 0x1EE = 0x200 */
    am_memory_write32(&memory, 0x00000014u, 0x00000280u);
    am_memory_write32(&memory, 0x00000200u, 0x0BADC0DEu);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.L (d16,PC),(xxx).L executes - the form is implemented");
    am_memory_read32(&memory, 0x00000280u, &stored);
    CHECK(stored == 0x0BADC0DEu && cpu.pc == 0x00000018u,
          "...and it really moved the long and advanced pc by 8 (2 + 2 + 4)");
    CHECK(cpu.last_instruction_timing.kind
              == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 32u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "*** and it now publishes EXACT 32(5/2) - the value Table 8-3 prints, "
          "confirmed by page image on 2026-08-26, which is the condition ADR-0014 "
          "Decision 5 names for a flagged cell to carry data. The read count is 5 "
          "and NOT the structurally-derived 6 on purpose: r/w hold the DOCUMENTED "
          "bus-cycle counts (Decision 1), so a structural argument does not get to "
          "overwrite the page. This was the campaign's last unattached cell");
}

int main(void)
{
    printf("=== Aminds R0327 Machine Timing - Batch B1 (MOVE/MOVEA) verification ===\n\n");

    test_movea_l_ai_timing();
    test_movea_l_al_timing();
    test_movea_l_an_timing();
    test_movea_l_aw_timing();
    test_movea_l_di_timing();
    test_movea_l_dn_timing();
    test_movea_l_imm_timing();
    test_movea_l_ix_timing();
    test_movea_l_pcdi_timing();
    test_movea_l_pcix_timing();
    test_movea_l_pd_timing();
    test_movea_l_pi_timing();
    test_movea_w_ai_timing();
    test_movea_w_al_timing();
    test_movea_w_an_timing();
    test_movea_w_aw_timing();
    test_movea_w_di_timing();
    test_movea_w_dn_timing();
    test_movea_w_imm_timing();
    test_movea_w_ix_timing();
    test_movea_w_pcdi_timing();
    test_movea_w_pcix_timing();
    test_movea_w_pd_timing();
    test_movea_w_pi_timing();
    test_move_b_ai_dn_timing();
    test_move_b_al_dn_timing();
    test_move_b_aw_dn_timing();
    test_move_b_di_dn_timing();
    test_move_b_dn_ai_timing();
    test_move_b_dn_al_timing();
    test_move_b_dn_aw_timing();
    test_move_b_dn_di_timing();
    test_move_b_dn_dn_timing();
    test_move_b_dn_ix_timing();
    test_move_b_dn_pd_timing();
    test_move_b_dn_pi_timing();
    test_move_b_imm_dn_timing();
    test_move_b_ix_dn_timing();
    test_move_b_pcdi_dn_timing();
    test_move_b_pcix_dn_timing();
    test_move_b_pd_dn_timing();
    test_move_b_pi_dn_timing();
    test_move_l_ai_dn_timing();
    test_move_l_al_dn_timing();
    test_move_l_aw_dn_timing();
    test_move_l_di_dn_timing();
    test_move_l_dn_al_timing();
    test_move_l_dn_aw_timing();
    test_move_l_dn_di_timing();
    test_move_l_dn_dn_timing();
    test_move_l_dn_ix_timing();
    test_move_l_dn_pd_timing();
    test_move_l_dn_pi_timing();
    test_move_l_imm_dn_timing();
    test_move_l_ix_dn_timing();
    test_move_l_pcdi_dn_timing();
    test_move_l_pcix_dn_timing();
    test_move_l_pd_dn_timing();
    test_move_l_pi_dn_timing();
    test_move_w_al_dn_timing();
    test_move_w_aw_dn_timing();
    test_move_w_di_dn_timing();
    test_move_w_dn_ai_timing();
    test_move_w_dn_al_timing();
    test_move_w_dn_aw_timing();
    test_move_w_dn_di_timing();
    test_move_w_dn_dn_timing();
    test_move_w_dn_ix_timing();
    test_move_w_dn_pd_timing();
    test_move_w_dn_pi_timing();
    test_move_w_imm_dn_timing();
    test_move_w_ix_dn_timing();
    test_move_w_pcdi_dn_timing();
    test_move_w_pcix_dn_timing();
    test_move_w_pd_dn_timing();
    test_move_w_pi_dn_timing();

    /* R0361 - the one cell that publishes an absence. */
    test_move_l_pcdi_al_publishes_the_page_verified_cell();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
