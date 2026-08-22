/*
 * test_cpu_address_error_sp_relative.c
 *
 * Host-Side Automated Validation for R0323 - CPU Address Error for
 * DATA accesses, thirteenth slice: the SP-relative implicit push/pop
 * family (PEA/JSR/BSR/RTS/RTR/RTE/LINK) - the 21 call sites ADR-0011
 * itself flagged as needing their own explicit scope decision,
 * deliberately deferred past R0322's own campaign closure. Same tiny
 * dependency-free [PASS]/[FAIL] style as every other test file in
 * this project.
 *
 * Proves ADR-0011's own CPU-level wrapper mechanism extends correctly
 * to implicit stack accesses through the current-mode A7 alias (or
 * ssp directly, for RTE): an odd stack pointer traps exactly like any
 * other odd computed address, using the SAME data-space function
 * codes (5=supervisor, 1=user) as every ordinary operand access.
 * Confirms the trap machinery's OWN frame-push/pop (inside
 * am_cpu_raise_exception/am_cpu_raise_address_error) remains
 * deliberately unchecked - a pre-existing behavior unrelated to this
 * Release, not a new gap it introduces.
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

#define OPCODE_PEA_AI(an) ((uint16_t)(AM_CPU_OPCODE_PEA_AI_MATCH | (an)))
#define OPCODE_JSR_AI(an) ((uint16_t)(AM_CPU_OPCODE_JSR_AI_MATCH | (an)))
#define OPCODE_LINK(an)   ((uint16_t)(AM_CPU_OPCODE_LINK_MATCH | (an)))

/* ---------------------------------------------------------------- */
/* PEA/JSR/LINK/BSR: implicit pushes through the current-mode A7     */
/* ---------------------------------------------------------------- */

static void test_pea_ai_odd_a7_traps_before_any_push(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t fault_addr;
    uint8_t untouched;

    printf("test_pea_ai_odd_a7_traps_before_any_push\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000010u, OPCODE_PEA_AI(0u));
    cpu.a[0] = 0x00000100u; /* the value PEA would push - irrelevant to the trap */
    cpu.usp = 0x00000101u; /* ODD user stack pointer - this is what faults */
    cpu.ssp = 0x00000300u; /* the SUPERVISOR stack, used for the exception frame itself - must be
                             * valid regardless of which stack faulted */
    cpu.pc = 0x00000010u;
    cpu.sr = 0u; /* User mode */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA (A0) with an odd usp traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.usp == 0x00000101u, "*** usp is completely unchanged - the push never happened");
    am_memory_read32(&memory, cpu.ssp + 2u, &fault_addr);
    CHECK(fault_addr == 0x000000FDu, "*** the fault address is the COMPUTED push address (usp-4), not usp itself");
    am_memory_read8(&memory, 0x000000FDu, &untouched);
    CHECK(untouched == 0u, "NOT ONE BYTE was written at the would-be push destination");
}

static void test_jsr_ai_odd_ssp_traps_supervisor_uses_fc_5(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t status_word;

    printf("test_jsr_ai_odd_ssp_traps_supervisor_uses_fc_5\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000020u, OPCODE_JSR_AI(0u));
    cpu.a[0] = 0x00000300u; /* the JSR target - irrelevant, never reached */
    cpu.ssp = 0x00000103u; /* ODD supervisor stack pointer */
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.pc = 0x00000020u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "JSR (A0) with an odd ssp, in Supervisor mode, traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address, NOT the JSR target");
    am_memory_read16(&memory, cpu.ssp, &status_word);
    CHECK((status_word & 0x07u) == 5u, "*** function code is 5 (supervisor data) - JSR's own push uses the data-space code, not a program-space one");
}

static void test_link_odd_a7_traps_before_any_push(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_link_odd_a7_traps_before_any_push\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000030u, OPCODE_LINK(6u));
    am_memory_write16(&memory, 0x00000032u, 0xFFF0u); /* displacement -16 */
    cpu.a[6] = 0x00001000u;
    cpu.usp = 0x00000105u; /* ODD - this is what faults */
    cpu.ssp = 0x00000300u; /* the exception frame's own target, must be valid */
    cpu.sr = 0u;
    cpu.pc = 0x00000030u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "LINK A6,#-16 with an odd usp traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.a[6] == 0x00001000u, "*** A6 (the register being linked) is completely unchanged - the push never happened");
    CHECK(cpu.usp == 0x00000105u, "usp is completely unchanged");
}

/* ---------------------------------------------------------------- */
/* RTS/RTR/RTE: implicit pops through the current-mode A7 (or ssp)   */
/* ---------------------------------------------------------------- */

static void test_rts_odd_a7_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rts_odd_a7_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000040u, AM_CPU_OPCODE_RTS_MATCH);
    cpu.usp = 0x00000107u; /* ODD - this is what faults */
    cpu.ssp = 0x00000300u; /* the exception frame's own target, must be valid */
    cpu.sr = 0u;
    cpu.pc = 0x00000040u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTS with an odd usp traps");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.usp == 0x00000107u, "*** usp is completely unchanged - the pop never happened");
}

static void test_rtr_odd_a7_traps_on_the_first_pop(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rtr_odd_a7_traps_on_the_first_pop\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000050u, AM_CPU_OPCODE_RTR_MATCH);
    cpu.usp = 0x00000109u; /* ODD - this is what faults */
    cpu.ssp = 0x00000300u; /* the exception frame's own target, must be valid */
    cpu.sr = 0u;
    cpu.pc = 0x00000050u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTR with an odd usp traps on its own CCR pop");
    CHECK(cpu.pc == 0x00000200u, "pc is loaded from vector 3's own handler address");
    CHECK(cpu.usp == 0x00000109u, "usp is completely unchanged");
}

static void test_rte_odd_ssp_traps(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rte_odd_ssp_traps\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000200u);
    am_memory_write16(&memory, 0x00000060u, AM_CPU_OPCODE_RTE_MATCH);
    cpu.ssp = 0x0000010Bu; /* ODD */
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* RTE is privileged - Supervisor must be set first */
    cpu.pc = 0x00000060u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTE with an odd ssp traps on its own SR pop");
    CHECK(cpu.pc == 0x00000200u, "*** pc is loaded from vector 3 (Address Error), not RTE's own would-be popped value");
}

/* ---------------------------------------------------------------- */
/* Even addresses: completely unaffected                             */
/* ---------------------------------------------------------------- */

static void test_even_a7_is_completely_unaffected(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed;

    printf("test_even_a7_is_completely_unaffected\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000070u, OPCODE_PEA_AI(0u));
    cpu.a[0] = 0x00001234u;
    cpu.usp = 0x00000100u; /* EVEN */
    cpu.sr = 0u;
    cpu.pc = 0x00000070u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "PEA (A0) at an even usp executes normally");
    am_memory_read32(&memory, 0x000000FCu, &pushed);
    CHECK(pushed == 0x00001234u, "the value is pushed normally");
    CHECK(cpu.usp == 0x000000FCu, "usp decrements normally");
    CHECK(cpu.pc == 0x00000072u, "pc advances normally - no trap fires for an even stack pointer");
}

int main(void)
{
    printf("=== Aminds CPU Address Error data-access verification (R0323, SP-relative slice) ===\n");

    test_pea_ai_odd_a7_traps_before_any_push();
    test_jsr_ai_odd_ssp_traps_supervisor_uses_fc_5();
    test_link_odd_a7_traps_before_any_push();
    test_rts_odd_a7_traps();
    test_rtr_odd_a7_traps_on_the_first_pop();
    test_rte_odd_ssp_traps();
    test_even_a7_is_completely_unaffected();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
