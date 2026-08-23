/*
 * test_cpu_timing_clr_neg_negx_not.c
 *
 * Host-Side Automated Validation for R0338 (Machine Timing milestone,
 * data-rollout batch B8, first slice): the 96 CLR.B/W/L, NEG.B/W/L,
 * NEGX.B/W/L, and NOT.B/W/L dispatch rows of Table 8-6's own
 * identical-shaped rows (transcribed in R0325's Research record,
 * finding F-10) - the first batch to attach data outside Table 8-5
 * (which B7's own five slices closed entirely).
 *
 * CLR, NEG, NEGX, and NOT print byte-for-byte IDENTICAL values at
 * every size (Register B/W=4(1/0), L=6(1/0); Memory B/W=8(1/1)+,
 * L=12(1/2)+) - the same relationship AND/OR shared at Table 8-4
 * (R0330/B4) and most of Table 8-5's own plain-immediate family
 * shared (R0334/B7 slice 2). Confirmed directly against
 * handle_clr_b_ai: unlike the earlier CMPI/CMP shape, single-operand
 * memory forms perform a REAL destination read (even when the read's
 * own result is discarded, as CLR's own is - documented directly in
 * the handler's own comment, citing AM_CPU_OPCODE_CLR_B_AI_MASK's own
 * doc comment in am_cpu.h: "real hardware performs this read before
 * the write for a memory destination") followed by a real write - the
 * same read-modify-write bus shape ADD/SUB/AND/OR's own memory forms
 * had at Table 8-4.
 *
 * Register-form handler naming is genuinely different from every
 * mnemonic this campaign has attached from Table 8-4 or Table 8-5: the
 * bare size suffix (`handle_clr_b`, not `handle_clr_b_dn`) IS the
 * register form, since a single-operand instruction has only one
 * operand to select, not two - confirmed directly before writing the
 * generator, rather than assuming the "_dn" suffix convention carried
 * over.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_clr.c,
 * test_cpu_neg.c, test_cpu_negx.c, and test_cpu_not.c - not duplicated
 * here.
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

static void test_clr_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4210u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_ai executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_b_ai publishes 12(2/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_clr_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4239u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_al executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_b_al publishes 20(4/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_clr_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4238u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_aw executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_b_aw publishes 16(3/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_clr_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4228u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_di executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_b_di publishes 16(3/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_clr_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4230u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_ix executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_b_ix publishes 18(3/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_clr_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4220u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_pd executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_b_pd publishes 14(2/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_clr_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4218u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_pi executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_b_pi publishes 12(2/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_clr_b_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_b_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* CLR operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4200u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_reg executes");
    /* Table 8-6 CLR Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "clr_b_reg publishes 4(1/0) - Table 8-6 CLR Register, standalone complete value");
}

static void test_clr_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4250u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_ai executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_w_ai publishes 12(2/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_clr_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4279u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_al executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_w_al publishes 20(4/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_clr_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4278u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_aw executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_w_aw publishes 16(3/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_clr_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4268u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_di executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_w_di publishes 16(3/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_clr_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4270u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_ix executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_w_ix publishes 18(3/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_clr_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4260u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_pd executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_w_pd publishes 14(2/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_clr_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4258u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_pi executes");
    /* Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "clr_w_pi publishes 12(2/1) - Table 8-6 CLR Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_clr_w_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_w_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* CLR operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4240u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_reg executes");
    /* Table 8-6 CLR Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "clr_w_reg publishes 4(1/0) - Table 8-6 CLR Register, standalone complete value");
}

static void test_clr_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4290u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_ai executes");
    /* Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "clr_l_ai publishes 20(3/2) - Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(ai)");
}

static void test_clr_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x42B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_al executes");
    /* Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "clr_l_al publishes 28(5/2) - Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(al)");
}

static void test_clr_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x42B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_aw executes");
    /* Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "clr_l_aw publishes 24(4/2) - Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(aw)");
}

static void test_clr_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x42A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_di executes");
    /* Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "clr_l_di publishes 24(4/2) - Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(di)");
}

static void test_clr_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x42B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_ix executes");
    /* Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "clr_l_ix publishes 26(4/2) - Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(ix)");
}

static void test_clr_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x42A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_pd executes");
    /* Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "clr_l_pd publishes 22(3/2) - Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(pd)");
}

static void test_clr_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* CLR operand EA base */
    opcode = (uint16_t)(0x4298u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_pi executes");
    /* Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "clr_l_pi publishes 20(3/2) - Table 8-6 CLR Memory base (12, 1, 2) + Table 8-1 EA(pi)");
}

static void test_clr_l_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_clr_l_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* CLR operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4280u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_reg executes");
    /* Table 8-6 CLR Register, standalone complete value: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "clr_l_reg publishes 6(1/0) - Table 8-6 CLR Register, standalone complete value");
}

static void test_neg_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4410u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_ai executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_b_ai publishes 12(2/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_neg_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4439u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_al executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_b_al publishes 20(4/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_neg_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4438u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_aw executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_b_aw publishes 16(3/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_neg_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4428u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_di executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_b_di publishes 16(3/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_neg_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4430u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_ix executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_b_ix publishes 18(3/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_neg_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4420u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_pd executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_b_pd publishes 14(2/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_neg_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4418u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_pi executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_b_pi publishes 12(2/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_neg_b_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_b_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NEG operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4400u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_reg executes");
    /* Table 8-6 NEG Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "neg_b_reg publishes 4(1/0) - Table 8-6 NEG Register, standalone complete value");
}

static void test_neg_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4450u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_ai executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_w_ai publishes 12(2/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_neg_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4479u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_al executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_w_al publishes 20(4/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_neg_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4478u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_aw executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_w_aw publishes 16(3/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_neg_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4468u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_di executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_w_di publishes 16(3/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_neg_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4470u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_ix executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_w_ix publishes 18(3/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_neg_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4460u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_pd executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_w_pd publishes 14(2/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_neg_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4458u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_pi executes");
    /* Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "neg_w_pi publishes 12(2/1) - Table 8-6 NEG Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_neg_w_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_w_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NEG operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4440u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_reg executes");
    /* Table 8-6 NEG Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "neg_w_reg publishes 4(1/0) - Table 8-6 NEG Register, standalone complete value");
}

static void test_neg_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4490u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_ai executes");
    /* Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "neg_l_ai publishes 20(3/2) - Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(ai)");
}

static void test_neg_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x44B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_al executes");
    /* Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "neg_l_al publishes 28(5/2) - Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(al)");
}

static void test_neg_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x44B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_aw executes");
    /* Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "neg_l_aw publishes 24(4/2) - Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(aw)");
}

static void test_neg_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x44A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_di executes");
    /* Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "neg_l_di publishes 24(4/2) - Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(di)");
}

static void test_neg_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x44B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_ix executes");
    /* Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "neg_l_ix publishes 26(4/2) - Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(ix)");
}

static void test_neg_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x44A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_pd executes");
    /* Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "neg_l_pd publishes 22(3/2) - Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(pd)");
}

static void test_neg_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEG operand EA base */
    opcode = (uint16_t)(0x4498u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_pi executes");
    /* Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "neg_l_pi publishes 20(3/2) - Table 8-6 NEG Memory base (12, 1, 2) + Table 8-1 EA(pi)");
}

static void test_neg_l_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_neg_l_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NEG operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4480u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_reg executes");
    /* Table 8-6 NEG Register, standalone complete value: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "neg_l_reg publishes 6(1/0) - Table 8-6 NEG Register, standalone complete value");
}

static void test_negx_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4010u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_ai executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_b_ai publishes 12(2/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_negx_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4039u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_al executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_b_al publishes 20(4/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_negx_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4038u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_aw executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_b_aw publishes 16(3/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_negx_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4028u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_di executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_b_di publishes 16(3/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_negx_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4030u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_ix executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_b_ix publishes 18(3/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_negx_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4020u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_pd executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_b_pd publishes 14(2/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_negx_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4018u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_pi executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_b_pi publishes 12(2/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_negx_b_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_b_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NEGX operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4000u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_reg executes");
    /* Table 8-6 NEGX Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "negx_b_reg publishes 4(1/0) - Table 8-6 NEGX Register, standalone complete value");
}

static void test_negx_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4050u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_ai executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_w_ai publishes 12(2/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_negx_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4079u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_al executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_w_al publishes 20(4/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_negx_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4078u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_aw executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_w_aw publishes 16(3/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_negx_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4068u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_di executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_w_di publishes 16(3/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_negx_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4070u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_ix executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_w_ix publishes 18(3/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_negx_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4060u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_pd executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_w_pd publishes 14(2/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_negx_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4058u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_pi executes");
    /* Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "negx_w_pi publishes 12(2/1) - Table 8-6 NEGX Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_negx_w_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_w_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NEGX operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4040u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_reg executes");
    /* Table 8-6 NEGX Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "negx_w_reg publishes 4(1/0) - Table 8-6 NEGX Register, standalone complete value");
}

static void test_negx_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4090u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_ai executes");
    /* Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "negx_l_ai publishes 20(3/2) - Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(ai)");
}

static void test_negx_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x40B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_al executes");
    /* Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "negx_l_al publishes 28(5/2) - Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(al)");
}

static void test_negx_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x40B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_aw executes");
    /* Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "negx_l_aw publishes 24(4/2) - Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(aw)");
}

static void test_negx_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x40A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_di executes");
    /* Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "negx_l_di publishes 24(4/2) - Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(di)");
}

static void test_negx_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x40B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_ix executes");
    /* Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "negx_l_ix publishes 26(4/2) - Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(ix)");
}

static void test_negx_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x40A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_pd executes");
    /* Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "negx_l_pd publishes 22(3/2) - Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(pd)");
}

static void test_negx_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NEGX operand EA base */
    opcode = (uint16_t)(0x4098u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_pi executes");
    /* Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "negx_l_pi publishes 20(3/2) - Table 8-6 NEGX Memory base (12, 1, 2) + Table 8-1 EA(pi)");
}

static void test_negx_l_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_negx_l_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NEGX operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4080u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_reg executes");
    /* Table 8-6 NEGX Register, standalone complete value: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "negx_l_reg publishes 6(1/0) - Table 8-6 NEGX Register, standalone complete value");
}

static void test_not_b_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4610u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_ai executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "not_b_ai publishes 12(2/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_not_b_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4639u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_al executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "not_b_al publishes 20(4/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_not_b_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4638u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_aw executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "not_b_aw publishes 16(3/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_not_b_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4628u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_di executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "not_b_di publishes 16(3/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_not_b_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4630u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_ix executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "not_b_ix publishes 18(3/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_not_b_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4620u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_pd executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "not_b_pd publishes 14(2/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_not_b_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4618u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_pi executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "not_b_pi publishes 12(2/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_not_b_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_b_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NOT operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4600u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_reg executes");
    /* Table 8-6 NOT Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "not_b_reg publishes 4(1/0) - Table 8-6 NOT Register, standalone complete value");
}

static void test_not_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4650u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_ai executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ai): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "not_w_ai publishes 12(2/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ai)");
}

static void test_not_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4679u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_al executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(al): 20(4/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "not_w_al publishes 20(4/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(al)");
}

static void test_not_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4678u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_aw executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(aw): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "not_w_aw publishes 16(3/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(aw)");
}

static void test_not_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4668u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_di executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(di): 16(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "not_w_di publishes 16(3/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(di)");
}

static void test_not_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4670u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_ix executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ix): 18(3/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "not_w_ix publishes 18(3/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(ix)");
}

static void test_not_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4660u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_pd executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pd): 14(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "not_w_pd publishes 14(2/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pd)");
}

static void test_not_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4658u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_pi executes");
    /* Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pi): 12(2/1) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "not_w_pi publishes 12(2/1) - Table 8-6 NOT Memory base (8, 1, 1) + Table 8-1 EA(pi)");
}

static void test_not_w_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_w_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NOT operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4640u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_reg executes");
    /* Table 8-6 NOT Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "not_w_reg publishes 4(1/0) - Table 8-6 NOT Register, standalone complete value");
}

static void test_not_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4690u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_ai executes");
    /* Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(ai): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "not_l_ai publishes 20(3/2) - Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(ai)");
}

static void test_not_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x46B9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_al executes");
    /* Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(al): 28(5/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 28u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 2u,
          "not_l_al publishes 28(5/2) - Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(al)");
}

static void test_not_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x46B8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_aw executes");
    /* Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(aw): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "not_l_aw publishes 24(4/2) - Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(aw)");
}

static void test_not_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x46A8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_di executes");
    /* Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(di): 24(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "not_l_di publishes 24(4/2) - Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(di)");
}

static void test_not_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x46B0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_ix executes");
    /* Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(ix): 26(4/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 2u,
          "not_l_ix publishes 26(4/2) - Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(ix)");
}

static void test_not_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x46A0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_pd executes");
    /* Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(pd): 22(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "not_l_pd publishes 22(3/2) - Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(pd)");
}

static void test_not_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u; /* NOT operand EA base */
    opcode = (uint16_t)(0x4698u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_pi executes");
    /* Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(pi): 20(3/2) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 2u,
          "not_l_pi publishes 20(3/2) - Table 8-6 NOT Memory base (12, 1, 2) + Table 8-1 EA(pi)");
}

static void test_not_l_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_not_l_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u; /* NOT operand Dn - value irrelevant to timing */
    opcode = (uint16_t)(0x4680u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_reg executes");
    /* Table 8-6 NOT Register, standalone complete value: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "not_l_reg publishes 6(1/0) - Table 8-6 NOT Register, standalone complete value");
}

int main(void)
{
    printf("=== Aminds R0338 Machine Timing - Batch B8 first slice (CLR/NEG/NEGX/NOT) verification ===\n\n");

    test_clr_b_ai_timing();
    test_clr_b_al_timing();
    test_clr_b_aw_timing();
    test_clr_b_di_timing();
    test_clr_b_ix_timing();
    test_clr_b_pd_timing();
    test_clr_b_pi_timing();
    test_clr_b_reg_timing();
    test_clr_w_ai_timing();
    test_clr_w_al_timing();
    test_clr_w_aw_timing();
    test_clr_w_di_timing();
    test_clr_w_ix_timing();
    test_clr_w_pd_timing();
    test_clr_w_pi_timing();
    test_clr_w_reg_timing();
    test_clr_l_ai_timing();
    test_clr_l_al_timing();
    test_clr_l_aw_timing();
    test_clr_l_di_timing();
    test_clr_l_ix_timing();
    test_clr_l_pd_timing();
    test_clr_l_pi_timing();
    test_clr_l_reg_timing();
    test_neg_b_ai_timing();
    test_neg_b_al_timing();
    test_neg_b_aw_timing();
    test_neg_b_di_timing();
    test_neg_b_ix_timing();
    test_neg_b_pd_timing();
    test_neg_b_pi_timing();
    test_neg_b_reg_timing();
    test_neg_w_ai_timing();
    test_neg_w_al_timing();
    test_neg_w_aw_timing();
    test_neg_w_di_timing();
    test_neg_w_ix_timing();
    test_neg_w_pd_timing();
    test_neg_w_pi_timing();
    test_neg_w_reg_timing();
    test_neg_l_ai_timing();
    test_neg_l_al_timing();
    test_neg_l_aw_timing();
    test_neg_l_di_timing();
    test_neg_l_ix_timing();
    test_neg_l_pd_timing();
    test_neg_l_pi_timing();
    test_neg_l_reg_timing();
    test_negx_b_ai_timing();
    test_negx_b_al_timing();
    test_negx_b_aw_timing();
    test_negx_b_di_timing();
    test_negx_b_ix_timing();
    test_negx_b_pd_timing();
    test_negx_b_pi_timing();
    test_negx_b_reg_timing();
    test_negx_w_ai_timing();
    test_negx_w_al_timing();
    test_negx_w_aw_timing();
    test_negx_w_di_timing();
    test_negx_w_ix_timing();
    test_negx_w_pd_timing();
    test_negx_w_pi_timing();
    test_negx_w_reg_timing();
    test_negx_l_ai_timing();
    test_negx_l_al_timing();
    test_negx_l_aw_timing();
    test_negx_l_di_timing();
    test_negx_l_ix_timing();
    test_negx_l_pd_timing();
    test_negx_l_pi_timing();
    test_negx_l_reg_timing();
    test_not_b_ai_timing();
    test_not_b_al_timing();
    test_not_b_aw_timing();
    test_not_b_di_timing();
    test_not_b_ix_timing();
    test_not_b_pd_timing();
    test_not_b_pi_timing();
    test_not_b_reg_timing();
    test_not_w_ai_timing();
    test_not_w_al_timing();
    test_not_w_aw_timing();
    test_not_w_di_timing();
    test_not_w_ix_timing();
    test_not_w_pd_timing();
    test_not_w_pi_timing();
    test_not_w_reg_timing();
    test_not_l_ai_timing();
    test_not_l_al_timing();
    test_not_l_aw_timing();
    test_not_l_di_timing();
    test_not_l_ix_timing();
    test_not_l_pd_timing();
    test_not_l_pi_timing();
    test_not_l_reg_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
