/*
 * test_cpu_timing_miscellaneous.c
 *
 * Host-Side Automated Validation for R0349 (Machine Timing milestone,
 * data-rollout batch B15): Table 8-12's 64 rows plus ILLEGAL, whose own
 * cost is Table 8-14's Illegal Instruction entry published centrally.
 * The campaign's largest remaining table, and the one that settles its
 * LAST quarantined cell.
 *
 * X-C5 - RTR. R0326's frozen Sec 8.3 judged the printed 20(2/0)
 * SEMANTICALLY IMPOSSIBLE: RTR must read at least four words (opcode,
 * CCR word, PC high, PC low), so r = 2 cannot be right. Unlike MOVEM's
 * two quarantined cells, which were flagged on column-pattern grounds,
 * this one was flagged on meaning - and the model settles it directly:
 * handle_rtr performs exactly 4 word-equivalent reads. The registered
 * 20(5/0) puts RTR on the same -1 footing as RTS 16(4/0) and RTE
 * 20(5/0). It publishes kind CONVENTION.
 *
 * THE MOVE TO CCR / MOVE TO SR ASYMMETRY, EXPLAINED. R0326 noticed that
 * Table 8-12 prints MOVE to CCR as 12(1/0) beside MOVE to SR 12(2/0),
 * called it odd, and declined to quarantine it. Measurement now
 * explains it: MOVE to CCR's documented r matches this model exactly at
 * every addressing mode, while MOVE to SR's is one higher at every
 * mode. MOVE to SR can change the S and T bits, so real hardware
 * refills the prefetch queue after it; MOVE to CCR touches only
 * condition codes and does not. The asymmetry records a real
 * behavioural difference, not a transcription slip.
 *
 * CHK publishes before its tail call to the shared chk_check_bounds.
 * In bounds the value stands - Table 8-12's row is "CHK (No Trap)". Out
 * of bounds the helper raises vector 6 and the central publisher
 * overwrites it with Table 8-14's CHK entry. Both outcomes are correct
 * from one publication site. These tests keep CHK in bounds.
 *
 * NULL/argument handling, privilege checks, stack frames and PC
 * advancement are covered by this project's own per-mnemonic suites.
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
    const char *kn = (kind == (uint16_t)AM_CPU_TIMING_KIND_CONVENTION) ? "CONVENTION" : "EXACT";
    snprintf(msg, sizeof(msg), "%s publishes %s %u(%u/%u)", what, kn, n, r, w);
    CHECK(cpu->last_instruction_timing.kind == kind
          && cpu->last_instruction_timing.n == (uint16_t)n
          && cpu->last_instruction_timing.r == (uint16_t)r
          && cpu->last_instruction_timing.w == (uint16_t)w, msg);
}

static void test_single_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_single_timing\n");

    /* andi_b_ccr: Table 8-12 20(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ANDI_B_CCR_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_ccr executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "andi_b_ccr");

    /* andi_w_sr: Table 8-12 20(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ANDI_W_SR_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_sr executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "andi_w_sr");

    /* eori_b_ccr: Table 8-12 20(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_EORI_B_CCR_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_ccr executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "eori_b_ccr");

    /* eori_w_sr: Table 8-12 20(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_EORI_W_SR_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_sr executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "eori_w_sr");

    /* exg_aa: Table 8-12 6(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXG_AA_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "exg_aa executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 6u, 1u, 0u, "exg_aa");

    /* exg_da: Table 8-12 6(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXG_DA_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "exg_da executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 6u, 1u, 0u, "exg_da");

    /* exg_dd: Table 8-12 6(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXG_DD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "exg_dd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 6u, 1u, 0u, "exg_dd");

    /* ext_l: Table 8-12 4(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXT_L_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ext_l executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u, "ext_l");

    /* ext_w: Table 8-12 4(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXT_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ext_w executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u, "ext_w");

    /* link: Table 8-12 16(2/2), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_LINK_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "link executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 2u, 2u, "link");

    /* move_an_usp: Table 8-12 4(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_AN_USP_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_an_usp executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u, "move_an_usp");

    /* move_usp_an: Table 8-12 4(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_USP_AN_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_usp_an executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u, "move_usp_an");

    /* ori_b_ccr: Table 8-12 20(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ORI_B_CCR_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_ccr executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "ori_b_ccr");

    /* ori_w_sr: Table 8-12 20(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ORI_W_SR_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_sr executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "ori_w_sr");

    /* reset: Table 8-12 132(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_RESET_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "reset executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 132u, 1u, 0u, "reset");

    /* rte: Table 8-12 20(5/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_RTE_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rte executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 5u, 0u, "rte");

    /* rtr: Table 8-12 20(5/0), kind CONVENTION - X-C5 */
    opcode = (uint16_t)(AM_CPU_OPCODE_RTR_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rtr executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 20u, 5u, 0u, "rtr");

    /* rts: Table 8-12 16(4/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_RTS_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    am_memory_write32(&memory, 0x00000300u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rts executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 4u, 0u, "rts");

    /* swap: Table 8-12 4(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_SWAP_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "swap executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u, "swap");

    /* trapv: Table 8-12 4(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_TRAPV_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "trapv executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u, "trapv");

    /* unlk: Table 8-12 12(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_UNLK_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "unlk executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 3u, 0u, "unlk");

}

static void test_chk_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_chk_timing\n");

    /* chk_w: Table 8-12 10(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 1u, 0u, "chk_w");

    /* chk_w_ai: Table 8-12 14(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 2u, 0u, "chk_w_ai");

    /* chk_w_al: Table 8-12 22(4/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 4u, 0u, "chk_w_al");

    /* chk_w_aw: Table 8-12 18(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 0u, "chk_w_aw");

    /* chk_w_di: Table 8-12 18(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 0u, "chk_w_di");

    /* chk_w_imm: Table 8-12 14(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_IMM_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_imm executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 2u, 0u, "chk_w_imm");

    /* chk_w_ix: Table 8-12 20(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "chk_w_ix");

    /* chk_w_pcdi: Table 8-12 18(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pcdi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 0u, "chk_w_pcdi");

    /* chk_w_pcix: Table 8-12 20(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pcix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "chk_w_pcix");

    /* chk_w_pd: Table 8-12 16(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 2u, 0u, "chk_w_pd");

    /* chk_w_pi: Table 8-12 14(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 2u, 0u, "chk_w_pi");

    /*
     * R0388 - THE TRAPPING PATH, which had no timing coverage at all
     * until this Release. Everything above is Table 8-12's "CHK (No
     * Trap) 10(1/0)+" row; a CHK that actually traps is Table 8-14's
     * "CHK Instruction 40(4/3)+" row, and BOTH carry the "+".
     *
     * That absence is why the defect survived: every CHK trap
     * published a flat 40(4/3) regardless of addressing mode, and no
     * test looked. Note that a Dn-form test alone would NOT have
     * caught it either - Dn's EA cost is zero, so 40 + 0 is 40 and
     * the broken and correct implementations agree. The three forms
     * below are chosen to span the addend: zero, small, largest.
     */

    /* chk_w TRAP: 8-14 40(4/3) + 8-1 Dn 0(0/0) = 40(4/3) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000018u, 0x00000400u); /* vector 6 */
    cpu.d[0] = 0x0000FFFFu;                               /* -1 as a word: Dn < 0, so it traps */
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w traps");
    CHECK(cpu.pc == 0x00000400u, "chk_w really entered the vector-6 handler");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 40u, 4u, 3u, "chk_w trap");

    /* chk_w_ai TRAP: 40(4/3) + 8-1 (An) 4(1/0) = 44(5/3) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000018u, 0x00000400u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.a[0] = 0x00000200u;
    cpu.d[0] = 0x0000FFFFu;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_ai traps");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 44u, 5u, 3u, "chk_w_ai trap");

    /* chk_w_al TRAP: 40(4/3) + 8-1 (xxx).L 12(3/0) = 52(7/3) - the
     * largest addend any CHK form takes, so the widest gap between a
     * flat 40 and the manual's figure. */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    am_memory_write32(&memory, 0x00000018u, 0x00000400u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.d[0] = 0x0000FFFFu;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_al traps");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 52u, 7u, 3u, "chk_w_al trap");
}

static void test_move_ccr_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_ccr_timing\n");

    /* move_ccr_ai: Table 8-12 16(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 2u, 0u, "move_ccr_ai");

    /* move_ccr_al: Table 8-12 24(4/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 4u, 0u, "move_ccr_al");

    /* move_ccr_an: Table 8-12 12(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AN_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_an executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 1u, 0u, "move_ccr_an");

    /* move_ccr_aw: Table 8-12 20(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "move_ccr_aw");

    /* move_ccr_di: Table 8-12 20(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "move_ccr_di");

    /* move_ccr_dn: Table 8-12 12(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_DN_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 1u, 0u, "move_ccr_dn");

    /* move_ccr_imm: Table 8-12 16(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_IMM_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_imm executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 2u, 0u, "move_ccr_imm");

    /* move_ccr_ix: Table 8-12 22(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 3u, 0u, "move_ccr_ix");

    /* move_ccr_pcdi: Table 8-12 20(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pcdi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 3u, 0u, "move_ccr_pcdi");

    /* move_ccr_pcix: Table 8-12 22(3/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pcix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 3u, 0u, "move_ccr_pcix");

    /* move_ccr_pd: Table 8-12 18(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 2u, 0u, "move_ccr_pd");

    /* move_ccr_pi: Table 8-12 16(2/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 2u, 0u, "move_ccr_pi");

}

static void test_move_sr_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_sr_timing\n");

    /* move_sr_ai: Table 8-12 16(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 0u, "move_sr_ai");

    /* move_sr_al: Table 8-12 24(5/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 24u, 5u, 0u, "move_sr_al");

    /* move_sr_an: Table 8-12 12(2/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AN_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_an executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 0u, "move_sr_an");

    /* move_sr_aw: Table 8-12 20(4/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 0u, "move_sr_aw");

    /* move_sr_di: Table 8-12 20(4/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 0u, "move_sr_di");

    /* move_sr_dn: Table 8-12 12(2/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DN_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 0u, "move_sr_dn");

    /* move_sr_imm: Table 8-12 16(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_imm executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 0u, "move_sr_imm");

    /* move_sr_ix: Table 8-12 22(4/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 4u, 0u, "move_sr_ix");

    /* move_sr_pcdi: Table 8-12 20(4/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PCDI_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_pcdi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 0u, "move_sr_pcdi");

    /* move_sr_pcix: Table 8-12 22(4/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PCIX_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_pcix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 22u, 4u, 0u, "move_sr_pcix");

    /* move_sr_pd: Table 8-12 18(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 0u, "move_sr_pd");

    /* move_sr_pi: Table 8-12 16(3/0), kind EXACT - X-P13 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 0u, "move_sr_pi");

}

static void test_move_from_sr_timing(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_from_sr_timing\n");

    /* move_sr_dest_ai: Table 8-12 12(2/1), kind EXACT - X-P14 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_ai executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "move_sr_dest_ai");

    /* move_sr_dest_al: Table 8-12 20(4/1), kind EXACT - X-P14 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AL_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_al executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 20u, 4u, 1u, "move_sr_dest_al");

    /* move_sr_dest_aw: Table 8-12 16(3/1), kind EXACT - X-P14 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AW_MATCH);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_aw executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "move_sr_dest_aw");

    /* move_sr_dest_di: Table 8-12 16(3/1), kind EXACT - X-P14 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_DI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_di executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 16u, 3u, 1u, "move_sr_dest_di");

    /* move_sr_dest_dn: Table 8-12 6(1/0), kind EXACT */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_DN_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_dn executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 6u, 1u, 0u, "move_sr_dest_dn");

    /* move_sr_dest_ix: Table 8-12 18(3/1), kind EXACT - X-P14 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_IX_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_ix executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 18u, 3u, 1u, "move_sr_dest_ix");

    /* move_sr_dest_pd: Table 8-12 14(2/1), kind EXACT - X-P14 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_PD_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_pd executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 14u, 2u, 1u, "move_sr_dest_pd");

    /* move_sr_dest_pi: Table 8-12 12(2/1), kind EXACT - X-P14 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_PI_MATCH | 0u);
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    cpu.pc = 0x00000100u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_pi executes");
    expect(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 1u, "move_sr_dest_pi");

}

int main(void)
{
    printf("=== Aminds R0349 Machine Timing - Batch B15 (Table 8-12 Miscellaneous) verification ===\n\n");

    test_single_timing();
    test_chk_timing();
    test_move_ccr_timing();
    test_move_sr_timing();
    test_move_from_sr_timing();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
