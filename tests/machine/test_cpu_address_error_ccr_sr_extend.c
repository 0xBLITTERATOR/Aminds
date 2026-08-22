/*
 * test_cpu_address_error_ccr_sr_extend.c
 *
 * Host-Side Automated Validation for R0321 - CPU Address Error for
 * DATA accesses, eleventh slice: MOVE to/from CCR/SR's own entire
 * memory-form family plus ADDX's/SUBX's own -(Ay),-(Ax) memory forms,
 * CMPM's own (Ay)+,(Ax)+ forms, and UNLK's own single Memory pop.
 * Same tiny dependency-free [PASS]/[FAIL] style as every other test
 * file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism generalizes to
 * the last remaining ORDINARY handle_* families in the campaign -
 * MOVEM's own 6 shared transfer-loop helpers (a genuinely different
 * function signature and call-site shape) are deliberately deferred
 * to their own Release, per this file's own header comment and
 * ADR-0011's own disclosed rollout campaign.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include <string.h>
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

#define OPCODE_MOVE_CCR_AI(an)  ((uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AI_MATCH | (an)))
#define OPCODE_MOVE_SR_AI(an)   ((uint16_t)(AM_CPU_OPCODE_MOVE_SR_AI_MATCH | (an)))
#define OPCODE_MOVE_SR_DEST_AI(an) ((uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AI_MATCH | (an)))
#define OPCODE_ADDX_W_PD(dst_an, src_an) ((uint16_t)(AM_CPU_OPCODE_ADDX_W_PD_MATCH | ((dst_an) << 9) | (src_an)))
#define OPCODE_SUBX_W_PD(dst_an, src_an) ((uint16_t)(AM_CPU_OPCODE_SUBX_W_PD_MATCH | ((dst_an) << 9) | (src_an)))
#define OPCODE_CMPM_W(dst_ax, src_ay)    ((uint16_t)(AM_CPU_OPCODE_CMPM_W_MATCH | ((dst_ax) << 9) | (src_ay)))
#define OPCODE_UNLK(an)         ((uint16_t)(AM_CPU_OPCODE_UNLK_MATCH | (an)))

/* ---------------------------------------------------------------- */
/* MOVE to/from CCR/SR: read-only and write-only forms                */
/* ---------------------------------------------------------------- */

static void test_move_ccr_ai_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_ccr_ai_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVE_CCR_AI(0u));
    cpu.a[0] = 0x00000101u;
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0),CCR at an odd source address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_move_sr_ai_odd_source_traps_supervisor(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_move_sr_ai_odd_source_traps_supervisor\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_MOVE_SR_AI(0u));
    cpu.a[0] = 0x00000103u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0),SR at an odd source address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_move_sr_dest_ai_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_move_sr_dest_ai_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_MOVE_SR_DEST_AI(0u));
    cpu.a[0] = 0x00000105u;
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE SR,(A0) at an odd destination address traps");
    am_memory_read8(&memory, 0x00000105u, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the odd destination");
}

/* ---------------------------------------------------------------- */
/* ADDX/SUBX: -(Ay),-(Ax) Memory forms - both operands via Memory,   */
/* odd address on EITHER side traps                                  */
/* ---------------------------------------------------------------- */

static void test_addx_w_pd_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_addx_w_pd_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_ADDX_W_PD(1u, 0u));
    cpu.a[0] = 0x00000103u; /* predecrement lands at 0x101, ODD */
    cpu.a[1] = 0x00000200u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADDX.W -(A0),-(A1) traps when the source predecrement lands on an odd address");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

static void test_subx_w_pd_odd_destination_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_subx_w_pd_odd_destination_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, OPCODE_SUBX_W_PD(1u, 0u));
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000103u; /* predecrement lands at 0x101, ODD */
    cpu.pc = 0x00000050u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "SUBX.W -(A0),-(A1) traps when the destination predecrement lands on an odd address");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* CMPM: (Ay)+,(Ax)+ - both operands via Memory                      */
/* ---------------------------------------------------------------- */

static void test_cmpm_w_odd_source_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_cmpm_w_odd_source_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, OPCODE_CMPM_W(1u, 0u));
    cpu.a[0] = 0x00000101u;
    cpu.a[1] = 0x00000200u;
    cpu.pc = 0x00000060u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "CMPM.W (A0)+,(A1)+ at an odd source address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.a[0] == 0x00000101u, "*** A0 was NOT incremented - the trap fires before the postincrement side effect commits");
}

/* ---------------------------------------------------------------- */
/* UNLK: a single Memory pop through the frame pointer                */
/* ---------------------------------------------------------------- */

static void test_unlk_odd_frame_pointer_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_unlk_odd_frame_pointer_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000070u, OPCODE_UNLK(0u));
    cpu.a[0] = 0x00000101u;
    cpu.pc = 0x00000070u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "UNLK A0 at an odd frame-pointer address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected                             */
/* ---------------------------------------------------------------- */

static void test_even_address_is_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_even_address_is_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000080u, OPCODE_MOVE_CCR_AI(0u));
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000100u, 0x0004u); /* Z flag */
    cpu.pc = 0x00000080u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE (A0),CCR at an even address executes normally");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "the CCR value is loaded normally");
    CHECK(cpu.pc == 0x00000082u, "pc advances normally - no trap fires for an even data address");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0321, CCR/SR/extend slice) ===\n");

    test_move_ccr_ai_odd_source_traps();
    test_move_sr_ai_odd_source_traps_supervisor();
    test_move_sr_dest_ai_odd_destination_traps();
    test_addx_w_pd_odd_source_traps();
    test_subx_w_pd_odd_destination_traps();
    test_cmpm_w_odd_source_traps();
    test_unlk_odd_frame_pointer_traps();
    test_even_address_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
