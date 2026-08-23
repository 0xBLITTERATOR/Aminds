/*
 * test_cpu_timing_cmp.c
 *
 * Host-Side Automated Validation for R0332 (Machine Timing milestone,
 * data-rollout batch B6): the 57 CMP.B/W/L and CMPA.W/L dispatch rows
 * of Table 8-4's "CMP/CMPA" row (transcribed in R0325's Research
 * record, finding F-10).
 *
 * Unlike every prior batch in this campaign (ADD/ADDA, SUB/SUBA,
 * AND/OR, EOR), Table 8-4's own CMP/CMPA row carries NO ** bump marker
 * at all on its Long line - the base value (6 clocks for op<ea>,An;
 * 4 for op<ea>,Dn at Byte/Word, 6 at Long) is the same whether the
 * effective address is register-direct/immediate or a real memory
 * access. This batch's own Gate 0 verified that reading directly:
 * neither handle_cmp_l_dn_dn nor handle_cmpa_l_an nor handle_cmpa_l_dn
 * contains any conditional branch on addressing mode at all - they
 * simply read the two operands (zero memory access for register/
 * address-register-direct forms) and compute the flags, with no
 * register-direct-specific cost adjustment anywhere in the code. The
 * "no bump" reading was therefore not an inference from the absence of
 * a footnote; it was confirmed against the actual handler bodies
 * before a single constant was written.
 *
 * CMP has a pre-existing addressing-mode gap, unaffected by this
 * batch: there is no "An" (address register direct) source form for
 * CMP at any size - only CMPA covers that case (CMPA <ea>,An includes
 * An,An). This is a pre-existing dispatch-table gap, not a timing-data
 * gap - the same treatment R0330 gave AND's own pre-existing B/W pcdi
 * gap.
 *
 * CMP/CMPA's own register field convention (the destination register -
 * Dn for CMP, An for CMPA - always at bits 11-9; the effective
 * address's own register, when one exists, always at bits 2-0) matches
 * ADD/SUB/AND/OR's own convention, confirmed directly against
 * handle_cmp_b_ai_dn and handle_cmpa_w_dn before this file was written
 * (not assumed from the previous batch, per this campaign's own
 * standing discipline since R0328/B2's opcode-encoding bug).
 *
 * NULL/uninitialized-argument handling, opcode value correctness and
 * PC advancement are already fully covered by test_cpu_cmp.c - not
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

static void test_cmp_b_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB010u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_ai_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_ai_dn publishes 8(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai)");
}

static void test_cmp_b_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB039u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_al_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_al_dn publishes 16(4/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(al)");
}

static void test_cmp_b_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB038u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_aw_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_aw_dn publishes 12(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw)");
}

static void test_cmp_b_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB028u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_di_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_di_dn publishes 12(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(di)");
}

static void test_cmp_b_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    /* source IS the destination register (CMP Dn,Dn) - no separate register needed */
    opcode = (uint16_t)(0xB000u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_dn_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + ***-marked (CMP Dn,Dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_dn_dn publishes 4(1/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + ***-marked (CMP Dn,Dn)");
}

static void test_cmp_b_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB03Cu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_imm_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_imm_dn publishes 8(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm)");
}

static void test_cmp_b_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB030u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_ix_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_ix_dn publishes 14(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix)");
}

static void test_cmp_b_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB03Au | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_pcdi_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_pcdi_dn publishes 12(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi)");
}

static void test_cmp_b_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB03Bu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_pcix_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_pcix_dn publishes 14(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix)");
}

static void test_cmp_b_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB020u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_pd_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_pd_dn publishes 10(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd)");
}

static void test_cmp_b_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_b_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB018u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_pi_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_b_pi_dn publishes 8(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi)");
}

static void test_cmp_w_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB050u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_ai_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_ai_dn publishes 8(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ai)");
}

static void test_cmp_w_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB079u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_al_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(al): 16(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_al_dn publishes 16(4/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(al)");
}

static void test_cmp_w_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB078u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_aw_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_aw_dn publishes 12(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(aw)");
}

static void test_cmp_w_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB068u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_di_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(di): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_di_dn publishes 12(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(di)");
}

static void test_cmp_w_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    /* source IS the destination register (CMP Dn,Dn) - no separate register needed */
    opcode = (uint16_t)(0xB040u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_dn_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + ***-marked (CMP Dn,Dn): 4(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 4u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_dn_dn publishes 4(1/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + ***-marked (CMP Dn,Dn)");
}

static void test_cmp_w_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB07Cu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_imm_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_imm_dn publishes 8(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(imm)");
}

static void test_cmp_w_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB070u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_ix_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_ix_dn publishes 14(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(ix)");
}

static void test_cmp_w_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB07Au | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_pcdi_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi): 12(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_pcdi_dn publishes 12(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcdi)");
}

static void test_cmp_w_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB07Bu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_pcix_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_pcix_dn publishes 14(3/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pcix)");
}

static void test_cmp_w_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB060u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_pd_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_pd_dn publishes 10(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pd)");
}

static void test_cmp_w_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_w_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB058u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_pi_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi): 8(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_w_pi_dn publishes 8(2/0) - Table 8-4 CMP op<ea>,Dn base (4, 1, 0) + Table 8-1 EA(pi)");
}

static void test_cmp_l_ai_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_ai_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB090u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_ai_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_ai_dn publishes 14(3/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(ai)");
}

static void test_cmp_l_al_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_al_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB0B9u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_al_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_al_dn publishes 22(5/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(al)");
}

static void test_cmp_l_aw_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_aw_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB0B8u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_aw_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_aw_dn publishes 18(4/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(aw)");
}

static void test_cmp_l_di_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_di_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB0A8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_di_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_di_dn publishes 18(4/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(di)");
}

static void test_cmp_l_dn_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_dn_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    /* source IS the destination register (CMP Dn,Dn) - no separate register needed */
    opcode = (uint16_t)(0xB080u | (1u << 9) | 1u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_dn_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + ***-marked (CMP Dn,Dn): 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_dn_dn publishes 6(1/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + ***-marked (CMP Dn,Dn)");
}

static void test_cmp_l_imm_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_imm_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB0BCu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_imm_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(imm): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_imm_dn publishes 14(3/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(imm)");
}

static void test_cmp_l_ix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_ix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB0B0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_ix_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_ix_dn publishes 20(4/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(ix)");
}

static void test_cmp_l_pcdi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_pcdi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB0BAu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_pcdi_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_pcdi_dn publishes 18(4/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcdi)");
}

static void test_cmp_l_pcix_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_pcix_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB0BBu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_pcix_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_pcix_dn publishes 20(4/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pcix)");
}

static void test_cmp_l_pd_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_pd_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB0A0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_pd_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_pd_dn publishes 16(3/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pd)");
}

static void test_cmp_l_pi_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmp_l_pi_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.d[1] = 0x00000000u; /* CMP destination Dn - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMP source EA base */
    opcode = (uint16_t)(0xB098u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_pi_dn executes");
    /* Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmp_l_pi_dn publishes 14(3/0) - Table 8-4 CMP op<ea>,Dn base (6, 1, 0) + Table 8-1 EA(pi)");
}

static void test_cmpa_w_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB0D0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_ai executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ai): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_ai publishes 10(2/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ai)");
}

static void test_cmpa_w_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB0F9u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_al executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(al): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_al publishes 18(4/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(al)");
}

static void test_cmpa_w_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000000u; /* CMPA source An - value irrelevant to timing */
    opcode = (uint16_t)(0xB0C8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_an executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(an): 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_an publishes 6(1/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(an)");
}

static void test_cmpa_w_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB0F8u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_aw executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(aw): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_aw publishes 14(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(aw)");
}

static void test_cmpa_w_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB0E8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_di executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(di): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_di publishes 14(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(di)");
}

static void test_cmpa_w_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.d[0] = 0x00000000u; /* CMPA source Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB0C0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_dn executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(dn): 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_dn publishes 6(1/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(dn)");
}

static void test_cmpa_w_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB0FCu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_imm executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(imm): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_imm publishes 10(2/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(imm)");
}

static void test_cmpa_w_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB0F0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_ix executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ix): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_ix publishes 16(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ix)");
}

static void test_cmpa_w_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB0FAu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_pcdi executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcdi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_pcdi publishes 14(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcdi)");
}

static void test_cmpa_w_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB0FBu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_pcix executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcix): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_pcix publishes 16(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcix)");
}

static void test_cmpa_w_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB0E0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_pd executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pd): 12(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 12u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_pd publishes 12(2/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pd)");
}

static void test_cmpa_w_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_w_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB0D8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_pi executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pi): 10(2/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 10u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_w_pi publishes 10(2/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pi)");
}

static void test_cmpa_l_ai_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_ai_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB1D0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_ai executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ai): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_ai publishes 14(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ai)");
}

static void test_cmpa_l_al_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_al_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB1F9u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_al executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(al): 22(5/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 22u &&
          cpu.last_instruction_timing.r == 5u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_al publishes 22(5/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(al)");
}

static void test_cmpa_l_an_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_an_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000000u; /* CMPA source An - value irrelevant to timing */
    opcode = (uint16_t)(0xB1C8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_an executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(an): 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_an publishes 6(1/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(an)");
}

static void test_cmpa_l_aw_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_aw_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB1F8u | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0200u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_aw executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(aw): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_aw publishes 18(4/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(aw)");
}

static void test_cmpa_l_di_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_di_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB1E8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_di executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(di): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_di publishes 18(4/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(di)");
}

static void test_cmpa_l_dn_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_dn_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.d[0] = 0x00000000u; /* CMPA source Dn - value irrelevant to timing */
    opcode = (uint16_t)(0xB1C0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_dn executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(dn): 6(1/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 6u &&
          cpu.last_instruction_timing.r == 1u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_dn publishes 6(1/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(dn)");
}

static void test_cmpa_l_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB1FCu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    am_memory_write16(&memory, 0x00000014u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_imm executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(imm): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_imm publishes 14(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(imm)");
}

static void test_cmpa_l_ix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_ix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB1F0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_ix executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_ix publishes 20(4/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(ix)");
}

static void test_cmpa_l_pcdi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_pcdi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB1FAu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0000u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_pcdi executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcdi): 18(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 18u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_pcdi publishes 18(4/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcdi)");
}

static void test_cmpa_l_pcix_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_pcix_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    opcode = (uint16_t)(0xB1FBu | (1u << 9));
    am_memory_write16(&memory, 0x00000010u, opcode);
    am_memory_write16(&memory, 0x00000012u, 0x0800u);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_pcix executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcix): 20(4/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 20u &&
          cpu.last_instruction_timing.r == 4u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_pcix publishes 20(4/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pcix)");
}

static void test_cmpa_l_pd_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_pd_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB1E0u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_pd executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pd): 16(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 16u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_pd publishes 16(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pd)");
}

static void test_cmpa_l_pi_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_cmpa_l_pi_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    cpu.a[1] = 0x00000000u; /* CMPA destination An - value irrelevant to timing */
    cpu.a[0] = 0x00000100u; /* CMPA source EA base */
    opcode = (uint16_t)(0xB1D8u | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000010u, opcode);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_pi executes");
    /* Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pi): 14(3/0) */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 14u &&
          cpu.last_instruction_timing.r == 3u &&
          cpu.last_instruction_timing.w == 0u,
          "cmpa_l_pi publishes 14(3/0) - Table 8-4 CMPA op<ea>,An base (6, 1, 0) + Table 8-1 EA(pi)");
}

int main(void)
{
    printf("=== Aminds R0332 Machine Timing - Batch B6 (CMP/CMPA) verification ===\n\n");

    test_cmp_b_ai_dn_timing();
    test_cmp_b_al_dn_timing();
    test_cmp_b_aw_dn_timing();
    test_cmp_b_di_dn_timing();
    test_cmp_b_dn_dn_timing();
    test_cmp_b_imm_dn_timing();
    test_cmp_b_ix_dn_timing();
    test_cmp_b_pcdi_dn_timing();
    test_cmp_b_pcix_dn_timing();
    test_cmp_b_pd_dn_timing();
    test_cmp_b_pi_dn_timing();
    test_cmp_w_ai_dn_timing();
    test_cmp_w_al_dn_timing();
    test_cmp_w_aw_dn_timing();
    test_cmp_w_di_dn_timing();
    test_cmp_w_dn_dn_timing();
    test_cmp_w_imm_dn_timing();
    test_cmp_w_ix_dn_timing();
    test_cmp_w_pcdi_dn_timing();
    test_cmp_w_pcix_dn_timing();
    test_cmp_w_pd_dn_timing();
    test_cmp_w_pi_dn_timing();
    test_cmp_l_ai_dn_timing();
    test_cmp_l_al_dn_timing();
    test_cmp_l_aw_dn_timing();
    test_cmp_l_di_dn_timing();
    test_cmp_l_dn_dn_timing();
    test_cmp_l_imm_dn_timing();
    test_cmp_l_ix_dn_timing();
    test_cmp_l_pcdi_dn_timing();
    test_cmp_l_pcix_dn_timing();
    test_cmp_l_pd_dn_timing();
    test_cmp_l_pi_dn_timing();
    test_cmpa_w_ai_timing();
    test_cmpa_w_al_timing();
    test_cmpa_w_an_timing();
    test_cmpa_w_aw_timing();
    test_cmpa_w_di_timing();
    test_cmpa_w_dn_timing();
    test_cmpa_w_imm_timing();
    test_cmpa_w_ix_timing();
    test_cmpa_w_pcdi_timing();
    test_cmpa_w_pcix_timing();
    test_cmpa_w_pd_timing();
    test_cmpa_w_pi_timing();
    test_cmpa_l_ai_timing();
    test_cmpa_l_al_timing();
    test_cmpa_l_an_timing();
    test_cmpa_l_aw_timing();
    test_cmpa_l_di_timing();
    test_cmpa_l_dn_timing();
    test_cmpa_l_imm_timing();
    test_cmpa_l_ix_timing();
    test_cmpa_l_pcdi_timing();
    test_cmpa_l_pcix_timing();
    test_cmpa_l_pd_timing();
    test_cmpa_l_pi_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
