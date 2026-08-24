/*
 * test_cpu_timing_bit_manipulation.c
 *
 * Host-Side Automated Validation for R0344 (Machine Timing milestone,
 * data-rollout batch B10): all 68 BCHG/BCLR/BSET/BTST dispatch rows of
 * Table 8-8 (transcribed in R0325's Research record, finding F-10).
 *
 * Table 8-8 crosses four printed columns (Dynamic/Static x
 * Register/Memory) with two sizes, and its asymmetry is real in this
 * codebase, confirmed against all 68 handlers before any constant was
 * written: the Long forms are REGISTER-only, the Byte forms are
 * MEMORY-only. BTST alone carries PC-relative modes, because BTST
 * alone never writes its destination.
 *
 * WHAT MAKES THIS BATCH DIFFERENT. It is the first since R0326 to
 * publish two different `kind` values, and the first ever to mix them
 * within one mnemonic family. The footnote "* Indicates maximum value"
 * covers the Long REGISTER forms of BCHG/BCLR/BSET only - six cells -
 * which ADR-0014's Class M names explicitly ("the starred Table 8-8
 * long forms") and which are therefore published as MAXIMUM. BTST's
 * own Long forms carry NO star and are EXACT: BTST never writes, so
 * its cost cannot depend on the bit's prior value. Asserting the kind,
 * not only the numbers, is the point of this file - a MAXIMUM
 * published as EXACT would be a silent accuracy overclaim.
 *
 * r/w are NOT maxima even on the starred rows: only `n` is. The
 * instrumented cross-check (test_match_rows_b10) confirms real bus
 * access equals the published r/w at every one of the 68 forms.
 *
 * NULL/uninitialized-argument handling, opcode correctness, CCR
 * semantics and PC advancement are already covered by this project's
 * own BCHG/BCLR/BSET/BTST suites - not duplicated here.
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

static void expect(const am_cpu_t *cpu, uint16_t kind,
                   unsigned n, unsigned r, unsigned w, const char *what)
{
    char msg[240];
    const char *kn = (kind == (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM) ? "MAXIMUM" : "EXACT";
    snprintf(msg, sizeof(msg), "%s publishes %s %u(%u/%u)", what, kn, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == kind
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}

static void test_bchg_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_bchg_timing\n");

    /* BCHG dn_dn: 8(1/0) MAXIMUM - STARRED maximum (ADR-0014 Class M) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_DN_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg dn_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 8u, 1u, 0u, "bchg dn_dn");

    /* BCHG imm_dn: 12(2/0) MAXIMUM - STARRED maximum (ADR-0014 Class M) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_DN_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 12u, 2u, 0u, "bchg imm_dn");

    /* BCHG ai: 12(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_AI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "bchg ai");

    /* BCHG pi: 12(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_PI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "bchg pi");

    /* BCHG pd: 14(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_PD_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 2u, 1u, "bchg pd");

    /* BCHG di: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_DI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bchg di");

    /* BCHG ix: 18(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IX_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "bchg ix");

    /* BCHG aw: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_AW_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bchg aw");

    /* BCHG al: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_AL_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bchg al");

    /* BCHG imm_ai: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bchg imm_ai");

    /* BCHG imm_pi: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bchg imm_pi");

    /* BCHG imm_pd: 18(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "bchg imm_pd");

    /* BCHG imm_di: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bchg imm_di");

    /* BCHG imm_ix: 22(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 4u, 1u, "bchg imm_ix");

    /* BCHG imm_aw: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_AW_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bchg imm_aw");

    /* BCHG imm_al: 24(5/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_AL_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 5u, 1u, "bchg imm_al");

}

static void test_bclr_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_bclr_timing\n");

    /* BCLR dn_dn: 10(1/0) MAXIMUM - STARRED maximum (ADR-0014 Class M) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_DN_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr dn_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 10u, 1u, 0u, "bclr dn_dn");

    /* BCLR imm_dn: 14(2/0) MAXIMUM - STARRED maximum (ADR-0014 Class M) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_DN_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 14u, 2u, 0u, "bclr imm_dn");

    /* BCLR ai: 12(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_AI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "bclr ai");

    /* BCLR pi: 12(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_PI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "bclr pi");

    /* BCLR pd: 14(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_PD_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 2u, 1u, "bclr pd");

    /* BCLR di: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_DI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bclr di");

    /* BCLR ix: 18(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IX_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "bclr ix");

    /* BCLR aw: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_AW_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bclr aw");

    /* BCLR al: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_AL_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bclr al");

    /* BCLR imm_ai: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bclr imm_ai");

    /* BCLR imm_pi: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bclr imm_pi");

    /* BCLR imm_pd: 18(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "bclr imm_pd");

    /* BCLR imm_di: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bclr imm_di");

    /* BCLR imm_ix: 22(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 4u, 1u, "bclr imm_ix");

    /* BCLR imm_aw: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_AW_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bclr imm_aw");

    /* BCLR imm_al: 24(5/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_AL_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 5u, 1u, "bclr imm_al");

}

static void test_bset_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_bset_timing\n");

    /* BSET dn_dn: 8(1/0) MAXIMUM - STARRED maximum (ADR-0014 Class M) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_DN_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset dn_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 8u, 1u, 0u, "bset dn_dn");

    /* BSET imm_dn: 12(2/0) MAXIMUM - STARRED maximum (ADR-0014 Class M) */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_DN_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 12u, 2u, 0u, "bset imm_dn");

    /* BSET ai: 12(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_AI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "bset ai");

    /* BSET pi: 12(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_PI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "bset pi");

    /* BSET pd: 14(2/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_PD_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 2u, 1u, "bset pd");

    /* BSET di: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_DI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bset di");

    /* BSET ix: 18(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IX_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "bset ix");

    /* BSET aw: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_AW_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bset aw");

    /* BSET al: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_AL_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bset al");

    /* BSET imm_ai: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bset imm_ai");

    /* BSET imm_pi: 16(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "bset imm_pi");

    /* BSET imm_pd: 18(3/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "bset imm_pd");

    /* BSET imm_di: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bset imm_di");

    /* BSET imm_ix: 22(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 4u, 1u, "bset imm_ix");

    /* BSET imm_aw: 20(4/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_AW_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "bset imm_aw");

    /* BSET imm_al: 24(5/1) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_AL_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 5u, 1u, "bset imm_al");

}

static void test_btst_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_btst_timing\n");

    /* BTST dn_dn: 6(1/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_DN_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst dn_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 6u, 1u, 0u, "btst dn_dn");

    /* BTST imm_dn: 10(2/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_DN_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 2u, 0u, "btst imm_dn");

    /* BTST ai: 8(2/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_AI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 8u, 2u, 0u, "btst ai");

    /* BTST pi: 8(2/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 8u, 2u, 0u, "btst pi");

    /* BTST pd: 10(2/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PD_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 2u, 0u, "btst pd");

    /* BTST di: 12(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_DI_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 3u, 0u, "btst di");

    /* BTST ix: 14(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IX_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 3u, 0u, "btst ix");

    /* BTST aw: 12(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_AW_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 3u, 0u, "btst aw");

    /* BTST al: 16(4/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_AL_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 4u, 0u, "btst al");

    /* BTST pcdi: 12(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PCDI_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement 0 */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pcdi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 3u, 0u, "btst pcdi");

    /* BTST pcix: 14(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PCIX_MATCH | (1u << 9));
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pcix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 3u, 0u, "btst pcix");

    /* BTST imm_ai: 12(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_AI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 3u, 0u, "btst imm_ai");

    /* BTST imm_pi: 12(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 3u, 0u, "btst imm_pi");

    /* BTST imm_pd: 14(3/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PD_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 3u, 0u, "btst imm_pd");

    /* BTST imm_di: 16(4/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_DI_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 4u, 0u, "btst imm_di");

    /* BTST imm_ix: 18(4/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_IX_MATCH | 0u);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 4u, 0u, "btst imm_ix");

    /* BTST imm_aw: 16(4/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_AW_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 4u, 0u, "btst imm_aw");

    /* BTST imm_al: 20(5/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_AL_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 5u, 0u, "btst imm_al");

    /* BTST imm_pcdi: 16(4/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PCDI_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0000u); /* displacement 0 */
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pcdi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 4u, 0u, "btst imm_pcdi");

    /* BTST imm_pcix: 18(4/0) EXACT */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PCIX_MATCH);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* bit-number ext word */
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pcix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 4u, 0u, "btst imm_pcix");

}


static void test_btst_dn_imm_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_btst_dn_imm_timing\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_BTST_DN_IMM_MATCH);
    am_memory_write16(&memory, 0x00000012u, 0x0088u);
    cpu.pc = 0x00000010u;
    cpu.d[0] = 3u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BTST Dn,#<data> executes");
    /* Table 8-8 BTST Dynamic, Memory (Byte) 4(1/0) + Table 8-1
     * EA(#<data>, Byte) 4(1/0) = 8(2/0).
     *
     * R0368 H-1: the R0367 reference corpus reports 10 here, over all
     * 58 of its cases. The Authorized source admits no composition
     * that produces 10 - its Dynamic/Register row carries no `+`, so
     * no effective-address time may be added to it - and the manual
     * outranks the corpus (Manifest Sec 11.1). This assertion is
     * therefore DELIBERATELY at odds with the corpus, and is the
     * anchor that would have to be revisited if a bus-level hardware
     * trace ever settled the cell the other way. */
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT &&
          cpu.last_instruction_timing.n == 8u &&
          cpu.last_instruction_timing.r == 2u &&
          cpu.last_instruction_timing.w == 0u,
          "BTST Dn,#<data> publishes 8(2/0) - Table 8-8 Dynamic Memory + Table 8-1 EA(imm)");
}

int main(void)
{
    printf("=== Aminds R0344 Machine Timing - Batch B10 (Table 8-8 Bit Manipulation) verification ===\n\n");

    test_btst_dn_imm_timing();
    test_bchg_timing();
    test_bclr_timing();
    test_bset_timing();
    test_btst_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
