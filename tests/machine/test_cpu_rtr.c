/*
 * test_cpu_rtr.c
 *
 * Host-Side Automated Validation for R0296 - CPU RTR. Same tiny
 * dependency-free [PASS]/[FAIL] style as test_cpu_bsr_rts.c.
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
 *
 * RTR pops a word (only its own low byte, the CCR, is meaningful)
 * then a longword (the return pc) from the CURRENT stack (the same
 * am_cpu_get_a7/set_a7 alias RTS already uses, unprivileged - unlike
 * RTE, which explicitly targets ssp). The system byte of sr (Trace/
 * Supervisor/IPL) is left completely untouched.
 */
#include "aminds/am_cpu.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
#include "aminds/am_memory.h"
#include <string.h>
#include <stdio.h>

/* R0565 (ADR-0011 Amendment A1, A1.2 item 6, RATIFIED 2026-11-22): amended where it lives. am_cpu_execute_instruction now writes
 * cur_opcode immediately before dispatch - the stated deviation from the untouched-on-failure contract (the field is a transient
 * description of the instruction now executing, as reset_line is) - so this suite's whole-CPU "untouched" comparisons exclude that one
 * field; every other byte of am_cpu_t is still compared. trace_pending needs no exclusion: it is sampled at the top and cleared again on
 * every failed return (ADR-0087 D1). Was: memcmp over the whole am_cpu_t. */
static int r0565_cpu_cmp(const am_cpu_t *a, const am_cpu_t *b)
{
    am_cpu_t x;
    am_cpu_t y;

    memcpy(&x, a, sizeof(x));
    memcpy(&y, b, sizeof(y));
    x.cur_opcode = 0u;
    y.cur_opcode = 0u;
    return memcmp(&x, &y, sizeof(x));
}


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

static void test_rtr_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rtr_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, AM_CPU_OPCODE_RTR_MATCH);
    am_memory_write16(&memory, 0x00000200u, 0x001Fu); /* popped word: low byte 0x1F -> all five CCR bits */
    am_memory_write32(&memory, 0x00000202u, 0x00000400u); /* popped longword: return pc */
    cpu.pc = 0x00000100u;
    cpu.usp = 0x00000200u;
    cpu.sr = 0u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTR returns AM_OK");
    CHECK(cpu.pc == 0x00000400u, "pc is loaded from the popped longword");
    CHECK((cpu.sr & 0x001Fu) == 0x001Fu, "all five CCR bits (X/N/Z/V/C) are restored from the popped word's own low byte");
    CHECK(cpu.usp == 0x00000206u, "usp advances by exactly 6 (word + longword)");
}

static void test_rtr_leaves_system_byte_completely_untouched(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t system_bits = (uint16_t)(AM_CPU_SR_TRACE | AM_CPU_SR_SUPERVISOR | AM_CPU_SR_IPL_MASK);

    printf("test_rtr_leaves_system_byte_completely_untouched\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000110u, AM_CPU_OPCODE_RTR_MATCH);
    am_memory_write16(&memory, 0x00000210u, 0x0000u); /* popped CCR: all clear */
    am_memory_write32(&memory, 0x00000212u, 0x00000400u);
    cpu.pc = 0x00000110u;
    cpu.usp = 0x00000210u;
    cpu.sr = system_bits; /* Trace + Supervisor + IPL all set beforehand */

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & system_bits) == system_bits,
          "*** the system byte (Trace, Supervisor, IPL) is completely untouched by RTR - unlike "
          "RTE, which restores the full sr including the system byte");
    CHECK((cpu.sr & 0x001Fu) == 0u, "the CCR portion is still correctly restored to all-clear");
}

static void test_rtr_reserved_bits_of_popped_ccr_are_masked_in(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rtr_reserved_bits_of_popped_ccr_are_masked_in\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000120u, AM_CPU_OPCODE_RTR_MATCH);
    am_memory_write16(&memory, 0x00000220u, 0xFF15u); /* high byte 0xFF must be discarded; low byte 0x15 = N,V,C only */
    am_memory_write32(&memory, 0x00000222u, 0x00000400u);
    cpu.pc = 0x00000120u;
    cpu.usp = 0x00000220u;
    cpu.sr = 0u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & 0xFF00u) == 0u,
          "*** the popped word's own HIGH byte (0xFF) is discarded entirely - RTR only ever reads "
          "the low byte, never merges any of the high byte into sr's own system byte");
    CHECK((cpu.sr & 0x00FFu) == 0x15u, "the low byte (0x15) is written verbatim into sr's own low byte");
}

static void test_rtr_uses_current_mode_a7_not_ssp_directly(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rtr_uses_current_mode_a7_not_ssp_directly\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000130u, AM_CPU_OPCODE_RTR_MATCH);
    am_memory_write16(&memory, 0x00000230u, 0x0000u);
    am_memory_write32(&memory, 0x00000232u, 0x00000400u);
    cpu.pc = 0x00000130u;
    cpu.sr = 0u; /* User mode: Supervisor bit clear */
    cpu.usp = 0x00000230u; /* the CURRENT stack pointer in User mode */
    cpu.ssp = 0xDEADBEEFu; /* deliberately poisoned - must NOT be touched or read from */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "*** RTR succeeds using usp (the current-mode stack), even though ssp holds garbage - "
          "confirming RTR is unprivileged and uses the current-mode a7 alias, not ssp directly");
    CHECK(cpu.pc == 0x00000400u, "pc is correctly loaded from the popped longword via usp");
    CHECK(cpu.ssp == 0xDEADBEEFu, "ssp itself is completely untouched");
    CHECK(cpu.usp == 0x00000236u, "usp advances by exactly 6");
}

static void test_rtr_ccr_pop_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_rtr_ccr_pop_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000140u, AM_CPU_OPCODE_RTR_MATCH);
    cpu.pc = 0x00000140u;
    cpu.usp = 0x00000400u; /* EVEN, so the injected failure below is what
                             * fires, not R0323's own alignment check */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the ccr pop fails before any state change");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    memfault_reset();
}

static void test_rtr_pc_pop_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_rtr_pc_pop_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000150u, AM_CPU_OPCODE_RTR_MATCH);
    am_memory_write16(&memory, 0x000003FCu, 0x0000u); /* the ccr pop itself succeeds */
    cpu.pc = 0x00000150u;
    cpu.usp = 0x000003FCu; /* +2 = 0x3FE, then the 32-bit pc pop needs 0x3FE..0x401, exceeding range */
    memfault_fail_address(0x000003FCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the pc pop fails after a successful ccr pop");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "*** cpu state is completely unchanged even though the ccr pop already succeeded - "
          "no partial commit of sr or usp before the pc pop's own possible failure");
    memfault_reset();
}

static void test_rtr_is_deterministic_across_instances(void)
{
    am_cpu_t cpu1 = {0};
    am_cpu_t cpu2 = {0};
    am_memory_t memory1 = {0};
    am_memory_t memory2 = {0};

    printf("test_rtr_is_deterministic_across_instances\n");
    am_cpu_init(&cpu1);
    am_cpu_init(&cpu2);
    am_memory_init(&memory1);
    am_memory_init(&memory2);
    am_memory_write16(&memory1, 0x00000160u, AM_CPU_OPCODE_RTR_MATCH);
    am_memory_write16(&memory2, 0x00000160u, AM_CPU_OPCODE_RTR_MATCH);
    am_memory_write16(&memory1, 0x00000260u, 0x000Fu);
    am_memory_write16(&memory2, 0x00000260u, 0x000Fu);
    am_memory_write32(&memory1, 0x00000262u, 0x00000500u);
    am_memory_write32(&memory2, 0x00000262u, 0x00000500u);
    cpu1.pc = cpu2.pc = 0x00000160u;
    cpu1.usp = cpu2.usp = 0x00000260u;

    am_cpu_execute_instruction(&cpu1, &memory1);
    am_cpu_execute_instruction(&cpu2, &memory2);

    CHECK(memcmp(&cpu1, &cpu2, sizeof(cpu1)) == 0, "two identical instances produce identical results");
}


static void test_rtr_restores_only_the_five_real_ccr_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rtr_restores_only_the_five_real_ccr_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* R0373: the CCR is five bits wide, not eight. A stacked word of
     * $00FF restores $1F, and the reserved bits 5-7 stay clear. */
    am_memory_write16(&memory, 0x00002000u, 0x00FFu);      /* stacked CCR */
    am_memory_write32(&memory, 0x00002002u, 0x00000400u);  /* stacked pc */
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_RTR_MATCH);
    cpu.pc = 0x00000010u;
    cpu.sr = 0x2700u;
    cpu.ssp = 0x00002000u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTR executes");
    CHECK((cpu.sr & 0x00FFu) == 0x001Fu,
          "the stacked $FF restored $1F - bits 5, 6 and 7 of the CCR are not storage");
    CHECK((cpu.sr & 0xFF00u) == 0x2700u, "the system byte is untouched, as RTR requires");
}

int main(void)
{
    printf("=== Aminds CPU RTR verification (R0296) ===\n");

    test_rtr_restores_only_the_five_real_ccr_bits();
    test_rtr_basic();
    test_rtr_leaves_system_byte_completely_untouched();
    test_rtr_reserved_bits_of_popped_ccr_are_masked_in();
    test_rtr_uses_current_mode_a7_not_ssp_directly();
    test_rtr_ccr_pop_failure_leaves_cpu_completely_unchanged();
    test_rtr_pc_pop_failure_leaves_cpu_completely_unchanged();
    test_rtr_is_deterministic_across_instances();

    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
