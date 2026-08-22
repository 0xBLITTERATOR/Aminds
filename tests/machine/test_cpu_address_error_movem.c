/*
 * test_cpu_address_error_movem.c
 *
 * Host-Side Automated Validation for R0322 - CPU Address Error for
 * DATA accesses, twelfth and FINAL slice of the campaign's own
 * disclosed 871-call-site scope: MOVEM's own 6 shared transfer-loop
 * helpers (movem_w_er_transfer, movem_w_re_transfer,
 * movem_w_re_pd_transfer, movem_l_er_transfer, movem_l_re_transfer,
 * movem_l_re_pd_transfer), which transitively fix all 28 MOVEM opcode
 * handlers. Same tiny dependency-free [PASS]/[FAIL] style as every
 * other test file in this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism correctly
 * propagates a trap out of a SHARED HELPER, through its own calling
 * handler, without the caller's own pc-advance statement ever
 * executing - a genuinely different shape from every prior slice,
 * where the trap and the pc-advance always lived in the same
 * function.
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

#define OPCODE_MOVEM_W_ER_AI(an) ((uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH | (an)))
#define OPCODE_MOVEM_W_RE_PD(an) ((uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH | (an)))
#define OPCODE_MOVEM_L_ER_AI(an) ((uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH | (an)))

/* ---------------------------------------------------------------- */
/* MOVEM.W <ea>,register-list: the read-direction ascending loop,    */
/* a trap mid-transfer must leave later registers untouched AND      */
/* must NOT let the caller advance pc past the trap's own redirect   */
/* ---------------------------------------------------------------- */

static void test_movem_w_er_ai_odd_start_address_traps_before_any_register_write(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;

    printf("test_movem_w_er_ai_odd_start_address_traps_before_any_register_write\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_MOVEM_W_ER_AI(0u));
    am_memory_write16(&memory, 0x00000012u, 0x0003u); /* register list: D0, D1 */
    cpu.a[0] = 0x00000101u; /* ODD starting address */
    cpu.d[0] = 0xAAAAAAAAu;
    cpu.d[1] = 0xBBBBBBBBu;
    cpu.pc = 0x00000010u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "*** the trap propagates correctly through the shared helper AND the calling handler");
    CHECK(cpu.pc == 0x00000200u, "*** pc is loaded from vector 3's own handler address - the caller's own pc+=4 never executed after the helper's trap");
    CHECK(cpu.d[0] == 0xAAAAAAAAu, "D0 is completely unchanged - not even the first register transferred");
    CHECK(cpu.d[1] == 0xBBBBBBBBu, "D1 is completely unchanged");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x00000101u, "the fault address matches the odd starting address");
}

static void test_movem_w_er_ai_even_address_executes_normally(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movem_w_er_ai_even_address_executes_normally\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_MOVEM_W_ER_AI(0u));
    am_memory_write16(&memory, 0x00000022u, 0x0001u); /* register list: D0 only */
    am_memory_write16(&memory, 0x00000100u, 0x5678u);
    cpu.a[0] = 0x00000100u; /* EVEN start */
    cpu.d[0] = 0xAAAAAAAAu;
    cpu.pc = 0x00000020u;
    cpu.ssp = 0x00000300u;

    /* The positive control for the trap tests above: an all-even layout transfers normally and
     * pc DOES advance - no trap fires when the wrapper's own exclusion check passes. */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W (A0),D0 at an even address executes normally");
    CHECK((cpu.d[0] & 0x0000FFFFu) == 0x00005678u, "D0 is transferred normally");
    CHECK(cpu.pc == 0x00000024u, "*** pc DOES advance when the entire transfer succeeds - the positive control");
}

/* ---------------------------------------------------------------- */
/* MOVEM.W register-list,-(An): the write-direction predecrement     */
/* loop - a trap must not let the caller advance pc either            */
/* ---------------------------------------------------------------- */

static void test_movem_w_re_pd_odd_address_traps_and_caller_does_not_advance_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint8_t untouched;

    printf("test_movem_w_re_pd_odd_address_traps_and_caller_does_not_advance_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_MOVEM_W_RE_PD(0u));
    am_memory_write16(&memory, 0x00000032u, 0x0001u); /* register list bit 0 = A7 in PD's own reversed order */
    cpu.a[0] = 0x00000103u; /* predecrement lands at 0x101, ODD */
    cpu.pc = 0x00000030u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.W D7,-(A0) at an odd predecremented address traps");
    CHECK(cpu.pc == 0x00000200u, "*** pc is loaded from vector 3 - the caller's own pc+=4 never executed");
    am_memory_read8(&memory, 0x00000101u, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the odd address");
}

/* ---------------------------------------------------------------- */
/* MOVEM.L <ea>,register-list: the long-size read-direction loop     */
/* ---------------------------------------------------------------- */

static void test_movem_l_er_ai_odd_address_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_movem_l_er_ai_odd_address_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, OPCODE_MOVEM_L_ER_AI(0u));
    am_memory_write16(&memory, 0x00000042u, 0x0001u); /* register list: D0 only */
    cpu.a[0] = 0x00000105u;
    cpu.d[0] = 0x11111111u;
    cpu.pc = 0x00000040u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVEM.L (A0),D0 at an odd address traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.d[0] == 0x11111111u, "D0 is completely unchanged");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0322, MOVEM slice - FINAL) ===\n");

    test_movem_w_er_ai_odd_start_address_traps_before_any_register_write();
    test_movem_w_er_ai_even_address_executes_normally();
    test_movem_w_re_pd_odd_address_traps_and_caller_does_not_advance_pc();
    test_movem_l_er_ai_odd_address_traps();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
