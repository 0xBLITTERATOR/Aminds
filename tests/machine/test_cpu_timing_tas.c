/*
 * test_cpu_timing_tas.c
 *
 * Host-Side Automated Validation for R0340 (Machine Timing milestone,
 * data-rollout batch B8, third slice): the 8 TAS dispatch rows of
 * Table 8-6's own TAS row (transcribed in R0325's Research record,
 * finding F-10).
 *
 * TAS is Byte-only, sharing R0338/R0339's own bare-register-form
 * naming convention (`handle_tas`, `handle_tas_ai`, ...), but its own
 * printed Memory base (14(2/1)+) is genuinely higher than
 * CLR/NEG/NEGX/NOT/NBCD's own shared 8(1/1)+ - +6 clocks, +1 read.
 * This Release's own Gate 0 confirmed, by direct inspection of every
 * one of the 7 memory-form handlers, that this model's own TAS
 * implementation performs a PLAIN am_memory_read8 followed by a plain
 * am_memory_write8 - structurally identical to CLR/NBCD's own shape,
 * with no extra bus access anywhere. The documented figure's own extra
 * read is therefore NOT reproduced by this model: it reflects the real
 * MC68000's own indivisible (locked) read-modify-write bus cycle for
 * TAS - independently corroborated by the Amiga Hardware Reference
 * Manual, already captured in this milestone's own Gate-reviewed
 * research record (finding F-6): "Avoid the TAS instruction. [...] the
 * indivisible read-modify-write cycle that is used only in this
 * instruction will not fit into a DMA memory access slot." This is a
 * newly-registered disclosed simplification (S-2, alongside S-1's own
 * fetch-ahead gap) and exception-list entry (X-P7, extending R0326's
 * own Class P framework) - see this Release's own
 * specs/instruction_timing_tas_semantics.md for the full resolution
 * and this Release's own docs/README.md for the narrative.
 *
 * Per ADR-0014's own contract, the DOCUMENTED n(r/w) is what this file
 * publishes and asserts (exactly as printed, composed with Table 8-1,
 * the same as every other single-operand mnemonic this campaign has
 * attached) - the model's own real access shortfall is a SEPARATE,
 * independently disclosed and tested fact, not something that changes
 * what gets published here. See test_cpu_timing_access_count.c's own
 * test_exception_list_rows extension for the real-access-count side of
 * this story.
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_tas.c - not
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

static void test_tas_reg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_reg_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[0] = 0x00000000u;
    opcode = (uint16_t)(0x4AC0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_reg executes");
    /* Table 8-6 TAS Register, standalone complete value: 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "tas_reg publishes 4(1/0) - Table 8-6 TAS Register, standalone complete value");
}

static void test_tas_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4AD0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_ai executes");
    /* Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(ai): 18(3/1) - X-P7/S-2 */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "tas_ai publishes 18(3/1) - Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(ai)");
}

static void test_tas_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4AD8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_pi executes");
    /* Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(pi): 18(3/1) - X-P7/S-2 */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "tas_pi publishes 18(3/1) - Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(pi)");
}

static void test_tas_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4AE0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_pd executes");
    /* Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(pd): 20(3/1) - X-P7/S-2 */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 1u,
          "tas_pd publishes 20(3/1) - Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(pd)");
}

static void test_tas_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4AE8u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_di executes");
    /* Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(di): 22(4/1) - X-P7/S-2 */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "tas_di publishes 22(4/1) - Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(di)");
}

static void test_tas_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[0] = 0x00000100u;
    opcode = (uint16_t)(0x4AF0u | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_ix executes");
    /* Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(ix): 24(4/1) - X-P7/S-2 */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 24u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "tas_ix publishes 24(4/1) - Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(ix)");
}

static void test_tas_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x4AF8u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_aw executes");
    /* Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(aw): 22(4/1) - X-P7/S-2 */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 1u,
          "tas_aw publishes 22(4/1) - Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(aw)");
}

static void test_tas_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(0x4AF9u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_al executes");
    /* Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(al): 26(5/1) - X-P7/S-2 */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 26u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 1u,
          "tas_al publishes 26(5/1) - Table 8-6 TAS Memory base (14, 2, 1) + Table 8-1 EA(al)");
}

int main(void)
{
    printf("=== Aminds R0340 Machine Timing - Batch B8 third slice (TAS) verification ===\n\n");

    test_tas_reg_timing();
    test_tas_ai_timing();
    test_tas_pi_timing();
    test_tas_pd_timing();
    test_tas_di_timing();
    test_tas_ix_timing();
    test_tas_aw_timing();
    test_tas_al_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
