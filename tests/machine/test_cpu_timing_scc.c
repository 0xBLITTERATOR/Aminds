/*
 * test_cpu_timing_scc.c
 *
 * Host-Side Automated Validation for R0341 (Machine Timing milestone,
 * data-rollout batch B8, fourth slice): the 16 Scc dispatch rows of
 * Table 8-6's own Scc row (transcribed in R0325's Research record,
 * finding F-10) - the campaign's first outcome-dependent EXACT
 * publication, resolved via Gate 0 as an ORDINARY application of the
 * mechanism Bcc/STOP/DIVU already use, requiring no new mechanism, no
 * new CPU state, and no escalation.
 *
 * Gate 0 finding (recorded in full in this Release's own
 * specs/instruction_timing_scc_semantics.md): Table 8-6's own Scc row
 * prints TWO Register-column values - Byte,False=4(1/0) and
 * Byte,True=6(1/0) - with an IDENTICAL Memory column (8(1/1)+) for
 * both outcomes. Direct inspection of all 16 condition handlers
 * (handle_st through handle_sle) found every one delegates to a
 * SINGLE shared function, resolve_scc, which performs ZERO memory
 * access regardless of outcome (a pure register write) and contains
 * NO addressing-mode dispatch of any kind - only the register-direct
 * (Dn) form is implemented anywhere in this codebase for Scc. The
 * timing question therefore reduces to: does `condition_true` affect
 * bus access? No - real access is always r=1 (opcode fetch only),
 * w=0, for BOTH outcomes; only the documented `n` differs (4 vs 6).
 * This is published by selecting the correct one of two pre-computed
 * constants inside resolve_scc itself, based on the REAL evaluated
 * condition - the exact mechanism already proven for Bcc's own
 * taken/not-taken distinction and STOP's own supervisor/user-mode
 * distinction. No ADR-0014 Class (M/P/C) needed at all: there is no
 * divergence between documented and real behaviour to disclose, once
 * the correct one of the table's own two values is selected.
 *
 * IMPORTANT SCOPE BOUNDARY, disclosed explicitly: Table 8-6's own Scc
 * row ALSO prints a Memory column (8(1/1)+, identical for both
 * outcomes) - but no memory-form Scc handler exists anywhere in
 * k_opcode_table for ANY of the 16 conditions (confirmed by
 * exhaustive enumeration: MASK=0xFFF8 with MATCH's own mode field
 * fixed at Dn-direct for all 16 dispatch rows). This is a
 * pre-existing CPU-implementation gap (Scc's own memory-destination
 * addressing modes are simply not decoded), not a timing-data gap -
 * out of scope for a data-rollout batch to fill (Smallest Correct
 * Change, Manifest Sec 6.5). This batch's own scope is therefore the
 * complete Register column (all 16 conditions), not the full Table
 * 8-6 row.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_scc.c - not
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

static void test_st_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_st_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SST TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x50C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "st_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "st_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_sf_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sf_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSF FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x51C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sf_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sf_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_shi_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_shi_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSHI TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x52C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "shi_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "shi_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_shi_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_shi_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C); /* force SSHI FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x52C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "shi_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "shi_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_sls_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sls_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C); /* force SSLS TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x53C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sls_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sls_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_sls_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sls_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSLS FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x53C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sls_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sls_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_scc_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_scc_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSCC TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x54C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scc_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "scc_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_scc_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_scc_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C); /* force SSCC FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x54C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scc_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "scc_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_scs_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_scs_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C); /* force SSCS TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x55C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scs_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "scs_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_scs_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_scs_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSCS FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x55C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scs_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "scs_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_sne_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sne_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSNE TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x56C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sne_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sne_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_sne_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sne_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z); /* force SSNE FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x56C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sne_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sne_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_seq_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_seq_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z); /* force SSEQ TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x57C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "seq_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "seq_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_seq_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_seq_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSEQ FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x57C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "seq_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "seq_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_svc_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_svc_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSVC TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x58C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svc_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "svc_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_svc_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_svc_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V); /* force SSVC FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x58C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svc_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "svc_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_svs_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_svs_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V); /* force SSVS TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x59C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svs_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "svs_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_svs_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_svs_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSVS FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x59C0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svs_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "svs_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_spl_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_spl_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSPL TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5AC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "spl_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "spl_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_spl_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_spl_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N); /* force SSPL FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5AC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "spl_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "spl_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_smi_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_smi_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N); /* force SSMI TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5BC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "smi_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "smi_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_smi_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_smi_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSMI FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5BC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "smi_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "smi_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_sge_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sge_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSGE TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5CC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sge_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sge_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_sge_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sge_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N); /* force SSGE FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5CC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sge_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sge_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_slt_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_slt_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N); /* force SSLT TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5DC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "slt_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "slt_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_slt_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_slt_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSLT FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5DC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "slt_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "slt_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_sgt_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sgt_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSGT TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5EC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sgt_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sgt_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_sgt_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sgt_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z); /* force SSGT FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5EC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sgt_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sgt_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}

static void test_sle_true_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sle_true_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z); /* force SSLE TRUE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5FC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sle_true executes");
    /* Table 8-6 Scc, Byte True, Register: 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sle_true publishes 6(1/0) - Table 8-6 Scc, Byte True, Register");
}

static void test_sle_false_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_sle_false_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.sr = (uint16_t)(0u); /* force SSLE FALSE */
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x5FC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sle_false executes");
    /* Table 8-6 Scc, Byte False, Register: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "sle_false publishes 4(1/0) - Table 8-6 Scc, Byte False, Register");
}


/* ---------------------------------------------------------------- */
/* R0368: Scc with a MEMORY destination.                             */
/* Table 8-6 gives 8(1/1)+ for Byte/False AND Byte/True alike - the  */
/* memory form has NO true/false split, because it writes its byte   */
/* either way. Each test below therefore runs with the condition     */
/* FALSE, where a mistakenly outcome-dependent implementation would  */
/* publish the register form's 4 rather than the memory form's base. */
/* Every cell here is independently corroborated by the R0367        */
/* reference-vector track (Scc: 2500/2500 including cycles).         */
/* ---------------------------------------------------------------- */

static void test_scc_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SF_AI_MATCH | 3u));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF <ai> executes");
    /* Table 8-6 Scc, Byte, Memory 8(1/1) + Table 8-1 EA(ai, Byte) 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "SF <ai> publishes 12(2/1) - Table 8-6 Scc Byte Memory + Table 8-1 EA(ai, Byte) 4(1/0)");
}

static void test_scc_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SF_PI_MATCH | 3u));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF <pi> executes");
    /* Table 8-6 Scc, Byte, Memory 8(1/1) + Table 8-1 EA(pi, Byte) 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "SF <pi> publishes 12(2/1) - Table 8-6 Scc Byte Memory + Table 8-1 EA(pi, Byte) 4(1/0)");
}

static void test_scc_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SF_PD_MATCH | 3u));
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000201u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF <pd> executes");
    /* Table 8-6 Scc, Byte, Memory 8(1/1) + Table 8-1 EA(pd, Byte) 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 1u,
          "SF <pd> publishes 14(2/1) - Table 8-6 Scc Byte Memory + Table 8-1 EA(pd, Byte) 6(1/0)");
}

static void test_scc_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SF_DI_MATCH | 3u));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF <di> executes");
    /* Table 8-6 Scc, Byte, Memory 8(1/1) + Table 8-1 EA(di, Byte) 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "SF <di> publishes 16(3/1) - Table 8-6 Scc Byte Memory + Table 8-1 EA(di, Byte) 8(2/0)");
}

static void test_scc_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, (uint16_t)(AM_CPU_OPCODE_SF_IX_MATCH | 3u));
    am_memory_write16(&memory, 0x00000012u, 0x0010u);
    cpu.pc = 0x00000010u;
    cpu.a[3] = 0x00000200u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF <ix> executes");
    /* Table 8-6 Scc, Byte, Memory 8(1/1) + Table 8-1 EA(ix, Byte) 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "SF <ix> publishes 18(3/1) - Table 8-6 Scc Byte Memory + Table 8-1 EA(ix, Byte) 10(2/0)");
}

static void test_scc_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_SF_AW_MATCH);
    am_memory_write16(&memory, 0x00000012u, 0x0300u);
    cpu.pc = 0x00000010u;
    
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF <aw> executes");
    /* Table 8-6 Scc, Byte, Memory 8(1/1) + Table 8-1 EA(aw, Byte) 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "SF <aw> publishes 16(3/1) - Table 8-6 Scc Byte Memory + Table 8-1 EA(aw, Byte) 8(2/0)");
}

static void test_scc_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_scc_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_SF_AL_MATCH);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0300u);
    cpu.pc = 0x00000010u;
    
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SF <al> executes");
    /* Table 8-6 Scc, Byte, Memory 8(1/1) + Table 8-1 EA(al, Byte) 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "SF <al> publishes 20(4/1) - Table 8-6 Scc Byte Memory + Table 8-1 EA(al, Byte) 12(3/0)");
}

int main(void)
{
    printf("=== Aminds R0341 Machine Timing - Batch B8 fourth slice (Scc) verification ===\n\n");

    test_scc_ai_timing();
    test_scc_pi_timing();
    test_scc_pd_timing();
    test_scc_di_timing();
    test_scc_ix_timing();
    test_scc_aw_timing();
    test_scc_al_timing();
    test_st_timing();
    test_sf_timing();
    test_shi_true_timing();
    test_shi_false_timing();
    test_sls_true_timing();
    test_sls_false_timing();
    test_scc_true_timing();
    test_scc_false_timing();
    test_scs_true_timing();
    test_scs_false_timing();
    test_sne_true_timing();
    test_sne_false_timing();
    test_seq_true_timing();
    test_seq_false_timing();
    test_svc_true_timing();
    test_svc_false_timing();
    test_svs_true_timing();
    test_svs_false_timing();
    test_spl_true_timing();
    test_spl_false_timing();
    test_smi_true_timing();
    test_smi_false_timing();
    test_sge_true_timing();
    test_sge_false_timing();
    test_slt_true_timing();
    test_slt_false_timing();
    test_sgt_true_timing();
    test_sgt_false_timing();
    test_sle_true_timing();
    test_sle_false_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
