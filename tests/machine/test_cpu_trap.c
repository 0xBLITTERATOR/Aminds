/*
 * test_cpu_trap.c
 *
 * Host-Side Automated Validation for R0280 - CPU Exception TRAP,
 * extending R0279's own am_cpu_raise_exception. Same tiny
 * dependency-free [PASS]/[FAIL] style as test_cpu_exception.c.
 *
 * TRAP #<vector> (0x4E40-0x4E4F) calls am_cpu_raise_exception with
 * vector_number = 32 + (opcode & 0xF). Unlike ILLEGAL, TRAP always
 * completes normally, so the pushed pc is the address of the NEXT
 * instruction (pc+2), not TRAP's own address.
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

static uint16_t trap_opcode(uint8_t vector_low_nibble)
{
    return (uint16_t)(AM_CPU_OPCODE_TRAP_MATCH | (vector_low_nibble & 0x0Fu));
}

static void test_trap_0_raises_vector_32(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_trap_0_raises_vector_32\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, trap_opcode(0u));
    am_memory_write32(&memory, 32u * 4u, 0x00000200u); /* vector 32's own handler address */
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TRAP #0 returns AM_OK");
    CHECK(cpu.pc == 0x00000200u, "pc jumps to vector 32's own handler address");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor is set");
}

static void test_trap_15_raises_vector_47(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_trap_15_raises_vector_47\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, trap_opcode(15u));
    am_memory_write32(&memory, 47u * 4u, 0x00000210u); /* vector 47's own handler address */
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TRAP #15 returns AM_OK");
    CHECK(cpu.pc == 0x00000210u,
          "*** TRAP #15 (low nibble 0xF) correctly maps to vector 47 (32+15), the upper bound "
          "of the sixteen-vector TRAP range");
}

static void test_trap_pushes_the_address_of_the_next_instruction(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;

    printf("test_trap_pushes_the_address_of_the_next_instruction\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, trap_opcode(3u));
    am_memory_write32(&memory, 35u * 4u, 0x00000200u); /* vector 35 (32+3) */
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_pc == 0x00000102u,
          "*** the pushed pc is TRAP's own address PLUS 2 (the address of the NEXT instruction), "
          "NOT TRAP's own address - the opposite of ILLEGAL, since TRAP always completes normally "
          "rather than faulting");
}

static void test_trap_preserves_ccr_and_ipl_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t preserved_bits = (uint16_t)(AM_CPU_SR_IPL_MASK | AM_CPU_SR_X | AM_CPU_SR_N |
                                          AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C);

    printf("test_trap_preserves_ccr_and_ipl_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, trap_opcode(0u));
    am_memory_write32(&memory, 32u * 4u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.sr = preserved_bits;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK((cpu.sr & preserved_bits) == preserved_bits,
          "the interrupt priority mask and every CCR bit (X/N/Z/V/C) are all unchanged");
}

static void test_trap_vector_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0}; /* deliberately NOT am_memory_init'd */

    printf("test_trap_vector_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;
    before = cpu;

    CHECK(am_cpu_raise_exception(&cpu, &memory, 32u) == AM_ERROR_NOT_INITIALIZED,
          "the underlying raise_exception call fails when memory itself is not initialized");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged");
}

static void test_trap_via_dispatch_leaves_cpu_completely_unchanged_on_failure(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_trap_via_dispatch_leaves_cpu_completely_unchanged_on_failure\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, trap_opcode(0u));
    /* vector 32's own table entry is never written: mem is initialized but the read itself
     * still succeeds (reads zero) - instead force failure via an ssp too small for the push */
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000003u; /* new_ssp underflows; the pc push fails */
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "TRAP fails when the underlying push fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "*** cpu is completely unchanged, INCLUDING pc - the temporary pc+2 advance "
          "handle_trap applies before calling am_cpu_raise_exception is correctly rolled back "
          "on failure");
    memfault_reset();
}

static void test_trap_does_not_misdecode_adjacent_opcodes(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_trap_does_not_misdecode_adjacent_opcodes\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);

    /* RTE (0x4E73) just outside the TRAP range (0x4E40-0x4E4F) - must still decode as RTE */
    am_memory_write16(&memory, 0x00000100u, 0x4E73u);
    am_memory_write16(&memory, 0x000002FAu, 0x0000u);
    am_memory_write32(&memory, 0x000002FCu, 0x00000050u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x000002FAu;
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* R0281: RTE now requires Supervisor set */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK && cpu.pc == 0x00000050u,
          "*** RTE (0x4E73), just outside the TRAP range, still decodes through its OWN handler, "
          "unaffected by this Release's own new 0xFFF0-masked row");

    /* ILLEGAL (0x4AFC) - a completely different top nibble - must still decode as ILLEGAL */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, 0x4AFCu);
    am_memory_write32(&memory, 16u, 0x00000060u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK && cpu.pc == 0x00000060u,
          "ILLEGAL (0x4AFC) still decodes through its OWN handler (vector 4), unaffected by "
          "this Release's own new TRAP row");
}

static void test_trap_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_trap_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, trap_opcode(7u));
    am_memory_write16(&memory_b, 0x00000100u, trap_opcode(7u));
    am_memory_write32(&memory_a, 39u * 4u, 0x00000200u);
    am_memory_write32(&memory_b, 39u * 4u, 0x00000200u);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.ssp = 0x00000300u;
    cpu_b.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed TRAP #7 with identical starting state are byte-for-byte "
          "identical");
}

static void test_trap_then_rte_round_trip_returns_to_the_next_instruction(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t original_sr = 0x0011u;

    printf("test_trap_then_rte_round_trip_returns_to_the_next_instruction\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, trap_opcode(0u));
    am_memory_write32(&memory, 32u * 4u, 0x00000200u); /* vector 32's own handler */
    am_memory_write16(&memory, 0x00000200u, 0x4E73u); /* the handler is itself just RTE */
    cpu.pc = 0x00000100u;
    cpu.sr = original_sr;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TRAP #0 returns AM_OK");
    CHECK(cpu.pc == 0x00000200u, "pc is now at the handler (RTE itself)");

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTE returns AM_OK");
    CHECK(cpu.pc == 0x00000102u,
          "*** pc is restored to TRAP's own address PLUS 2 - the NEXT instruction after TRAP, "
          "confirming TRAP behaves like a real subroutine call (normal completion), not a fault");
    CHECK(cpu.sr == original_sr, "sr is restored to its ORIGINAL pre-trap value");
    CHECK(cpu.ssp == 0x00000300u, "ssp is restored to its original value - the frame is fully unwound");
}

int main(void)
{
    printf("=== Aminds CPU Exception TRAP verification (R0280: TRAP #0-#15) ===\n\n");

    test_trap_0_raises_vector_32();
    test_trap_15_raises_vector_47();
    test_trap_pushes_the_address_of_the_next_instruction();
    test_trap_preserves_ccr_and_ipl_bits();
    test_trap_vector_read_failure_leaves_cpu_completely_unchanged();
    test_trap_via_dispatch_leaves_cpu_completely_unchanged_on_failure();
    test_trap_does_not_misdecode_adjacent_opcodes();
    test_trap_is_deterministic_across_instances();
    test_trap_then_rte_round_trip_returns_to_the_next_instruction();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
