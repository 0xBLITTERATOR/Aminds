/*
 * test_cpu_interrupt.c
 *
 * Host-Side Automated Validation for R0324 - CPU Autovectored
 * Interrupt Entry: am_cpu_request_autovector_interrupt (the new
 * primitive, ADR-0012). Same tiny dependency-free [PASS]/[FAIL] style
 * as every other test file in this project.
 *
 * The primitive performs the MC68000's OWN interrupt-recognition
 * decision (M68000 8-/16-/32-Bit Microprocessors User's Manual,
 * Sec 6.3.2: level 7 "cannot be inhibited by the interrupt priority
 * mask"; every other level is inhibited "for all priority levels less
 * than or equal to the current priority"; "all lines negated" - level
 * 0 - "indicates no interrupt request"), then, when the interrupt is
 * taken, COMPOSES am_cpu_raise_exception verbatim for the frame push
 * and vector fetch (vector number = 24 + level, Table 6-2 / Sec 5),
 * and finally updates the interrupt priority mask to the acknowledged
 * level - the one genuinely new SR manipulation this Release adds.
 *
 * These tests are written against ADR-0012's own bound "Required
 * validation coverage" list and R0324's own specs/validation_
 * strategy.md, and were written BEFORE the implementation existed
 * (Manifest Sec 5.1/5.5).
 *
 * NOT covered here, deliberately and by ADR-0012's own explicit scope
 * boundary: level 7 edge/transition detection, pending-request
 * persistence, instruction-boundary polling, STOP-state exit,
 * exception priority arbitration, the interrupt-acknowledge cycle,
 * spurious/uninitialized interrupt vectors, and device-vectored
 * interrupts. Each requires machinery this Release deliberately does
 * not build; testing them now would mean inventing it. (R0451, ADR-0024
 * A1: the interrupt-acknowledge cycle is performed since, at the start
 * of every autovectored entry. At this file's bench posture - no bus
 * attached - it is a no-op, so nothing here observes it; its tests are
 * test_iack_esync.c's.)
 */
#include "aminds/am_cpu.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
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

/*
 * The seven autovector table addresses, taken from Table 6-2 of the
 * M68000 User's Manual as LITERALS (level 1 = $064 ... level 7 =
 * $07C), deliberately NOT recomputed from the implementation's own
 * `24 + level` formula - so that the formula is validated against the
 * manual's own table rather than against itself.
 */
static const uint32_t k_autovector_addresses[7] = {
    0x00000064u, 0x00000068u, 0x0000006Cu, 0x00000070u,
    0x00000074u, 0x00000078u, 0x0000007Cu
};

/* A distinct, recognizable handler address per level, so that landing
 * on the WRONG vector is always visible. */
static uint32_t handler_address(uint8_t level)
{
    return 0x00000200u + ((uint32_t)level * 0x10u);
}

#define TEST_PC   0x0000012Au  /* deliberately not a round number: any */
                               /* adjustment to the pushed pc shows up */
#define TEST_SSP  0x00000300u
#define FRAME_SSP 0x000002FAu  /* TEST_SSP - 6, the simple frame's size */

static void setup_cpu_and_vectors(am_cpu_t *cpu, am_memory_t *memory, uint8_t prior_mask)
{
    uint8_t level;

    am_cpu_init(cpu);
    am_memory_init(memory);
    for (level = 1u; level <= 7u; level++) {
        am_memory_write32(memory, k_autovector_addresses[level - 1u], handler_address(level));
    }
    cpu->pc = TEST_PC;
    cpu->ssp = TEST_SSP;
    /* Supervisor deliberately CLEAR: an interrupt taken from user mode
     * still targets ssp explicitly, the same behavior R0279's own frozen
     * tests already established for am_cpu_raise_exception. */
    cpu->sr = (uint16_t)((uint16_t)prior_mask << AM_CPU_SR_IPL_SHIFT);
}

/* Runs one (prior mask, requested level) recognition-matrix row on a
 * freshly initialized cpu/memory pair and reports whether the
 * interrupt was taken. Returns -1 if the call did not return AM_OK, so
 * a status regression can never be silently read as "not taken". */
static int recognition_row_taken(uint8_t prior_mask, uint8_t level)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int taken = -1;

    setup_cpu_and_vectors(&cpu, &memory, prior_mask);
    if (am_cpu_request_autovector_interrupt(&cpu, &memory, level, &taken) != AM_OK) {
        return -1;
    }
    return taken;
}

/* ===================== the recognition matrix ===================== */

static void test_recognition_matrix_at_every_boundary(void)
{
    printf("test_recognition_matrix_at_every_boundary\n");

    CHECK(recognition_row_taken(0u, 1u) == 1, "mask 0 / level 1: TAKEN - level is strictly above "
          "the current priority");
    CHECK(recognition_row_taken(1u, 1u) == 0, "mask 1 / level 1: REJECTED - interrupts are "
          "inhibited at levels less than OR EQUAL to the current priority");
    CHECK(recognition_row_taken(1u, 2u) == 1, "mask 1 / level 2: TAKEN");
    CHECK(recognition_row_taken(5u, 6u) == 1, "mask 5 / level 6: TAKEN");
    CHECK(recognition_row_taken(6u, 6u) == 0, "mask 6 / level 6: REJECTED - equal is inhibited");
    CHECK(recognition_row_taken(6u, 7u) == 1, "mask 6 / level 7: TAKEN - satisfied by the ordinary "
          "level-above-mask comparison alone");
    CHECK(recognition_row_taken(7u, 7u) == 1, "*** mask 7 / level 7: TAKEN - the ONLY row that "
          "exercises the NONMASKABLE clause, since 7 is not strictly above 7; never redundant "
          "with mask 6 / level 7");
    CHECK(recognition_row_taken(7u, 1u) == 0, "mask 7 / level 1: REJECTED - the highest mask "
          "inhibits every maskable level");
}

static void test_level_zero_is_a_valid_no_op(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;
    int taken = -1;

    printf("test_level_zero_is_a_valid_no_op\n");

    /* Level 0 against an all-zero mask - the value a future polling
     * caller presents on the overwhelming majority of calls. */
    setup_cpu_and_vectors(&cpu, &memory, 0u);
    cpu_before = cpu;
    memory_before = memory;
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 0u, &taken) == AM_OK,
          "*** level 0 against mask 0 returns AM_OK - all lines negated is the IDLE encoding, "
          "not a caller error");
    CHECK(taken == 0, "level 0 against mask 0 is not taken");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu is byte-for-byte unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is byte-for-byte unchanged");

    /* Level 0 against the highest mask - same result, different path
     * through the comparison. */
    setup_cpu_and_vectors(&cpu, &memory, 7u);
    cpu_before = cpu;
    memory_before = memory;
    taken = -1;
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 0u, &taken) == AM_OK,
          "level 0 against mask 7 returns AM_OK");
    CHECK(taken == 0, "level 0 against mask 7 is not taken");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu is byte-for-byte unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is byte-for-byte unchanged");
}

static void test_rejected_request_leaves_cpu_and_memory_byte_for_byte_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;
    int taken = -1;

    printf("test_rejected_request_leaves_cpu_and_memory_byte_for_byte_unchanged\n");
    setup_cpu_and_vectors(&cpu, &memory, 6u);
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken) == AM_OK,
          "an inhibited request still returns AM_OK - declining is not an error");
    CHECK(taken == 0, "out_taken reports the request was NOT taken");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "*** cpu is byte-for-byte unchanged - no "
          "frame, no mask update, no pc change: execution continues with the next instruction");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is byte-for-byte unchanged");
}

static void test_out_taken_is_written_on_both_paths(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int taken = -1; /* poison: proves out_taken is WRITTEN, not merely left alone */

    printf("test_out_taken_is_written_on_both_paths\n");

    setup_cpu_and_vectors(&cpu, &memory, 5u);
    am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken);
    CHECK(taken == 1, "out_taken is written to exactly 1 on the taken path");

    setup_cpu_and_vectors(&cpu, &memory, 6u);
    taken = -1;
    am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken);
    CHECK(taken == 0, "out_taken is written to exactly 0 on the not-taken path");
}

/* ===================== entry: vector, frame, sr ===================== */

static void test_taken_request_jumps_through_the_autovector_for_every_level(void)
{
    uint8_t level;

    printf("test_taken_request_jumps_through_the_autovector_for_every_level\n");

    for (level = 1u; level <= 7u; level++) {
        am_cpu_t cpu = {0};
        am_memory_t memory = {0};
        int taken = -1;
        char message[160];

        setup_cpu_and_vectors(&cpu, &memory, 0u); /* mask 0: every level 1-7 is taken */
        am_cpu_request_autovector_interrupt(&cpu, &memory, level, &taken);

        snprintf(message, sizeof(message),
                 "level %u enters through autovector address 0x%02X and lands on that vector's "
                 "own handler", (unsigned)level, (unsigned)k_autovector_addresses[level - 1u]);
        CHECK(taken == 1 && cpu.pc == handler_address(level), message);
    }
}

static void test_taken_request_pushes_the_pre_interrupt_sr_including_a_non_zero_mask(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t pushed_sr = 0u;
    uint16_t prior_sr;

    printf("test_taken_request_pushes_the_pre_interrupt_sr_including_a_non_zero_mask\n");
    setup_cpu_and_vectors(&cpu, &memory, 5u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_X | AM_CPU_SR_C);
    prior_sr = cpu.sr;

    {
        int taken = -1;
        am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken);
    }

    am_memory_read16(&memory, cpu.ssp, &pushed_sr);
    CHECK(pushed_sr == prior_sr, "*** the sr pushed at ssp+0 is the PRE-interrupt value, "
          "bit-for-bit - exactly what RTE must later restore");
    CHECK(((pushed_sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 5u,
          "*** the PUSHED interrupt mask is the PRIOR mask 5, not the acknowledged level - tested "
          "with a NON-ZERO prior mask, which no pre-existing exception test covers");
    CHECK(((cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 6u,
          "the LIVE interrupt mask is the acknowledged level 6 - the push happened before the "
          "mask update");
}

static void test_taken_request_pushes_pc_with_no_adjustment(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc = 0u;
    int taken = -1;

    printf("test_taken_request_pushes_pc_with_no_adjustment\n");
    setup_cpu_and_vectors(&cpu, &memory, 0u);

    am_cpu_request_autovector_interrupt(&cpu, &memory, 4u, &taken);

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_pc == TEST_PC, "*** the pushed pc is cpu->pc VERBATIM, with NO adjustment - "
          "unlike handle_trap, there is no instruction length to account for; the caller must "
          "present pc already pointing at the next instruction");
    CHECK(cpu.ssp == FRAME_SSP, "ssp is decremented by exactly 6 - the simple frame, not a "
          "Group-0 frame");
}

static void test_final_sr_field_by_field(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t ccr_bits = (uint16_t)(AM_CPU_SR_X | AM_CPU_SR_N | AM_CPU_SR_Z |
                                    AM_CPU_SR_V | AM_CPU_SR_C);
    int taken = -1;

    printf("test_final_sr_field_by_field\n");
    setup_cpu_and_vectors(&cpu, &memory, 5u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_TRACE | ccr_bits); /* Trace SET, Supervisor CLEAR */

    am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken);

    CHECK(((cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 6u,
          "*** bits 10-8 carry the ACKNOWLEDGED level 6 - the processor priority is raised to the "
          "level being acknowledged");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor (bit 13) is SET by exception entry");
    CHECK((cpu.sr & AM_CPU_SR_TRACE) == 0u, "Trace (bit 15) is CLEARED by exception entry");
    CHECK((cpu.sr & AM_CPU_SR_X) != 0u, "CCR bit X is preserved");
    CHECK((cpu.sr & AM_CPU_SR_N) != 0u, "CCR bit N is preserved");
    CHECK((cpu.sr & AM_CPU_SR_Z) != 0u, "CCR bit Z is preserved");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "CCR bit V is preserved");
    CHECK((cpu.sr & AM_CPU_SR_C) != 0u, "CCR bit C is preserved");
    CHECK(cpu.sr == (uint16_t)(AM_CPU_SR_SUPERVISOR | 0x0600u | ccr_bits),
          "*** the FULL 16-bit sr is exactly Supervisor + mask 6 + the five original CCR bits - "
          "no other bit of sr is touched anywhere in the entry sequence");
}

/* ===================== argument validation ===================== */

static void test_argument_validation(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_cpu_t uninitialized = {0};
    am_memory_t memory = {0};
    int taken = -1;

    printf("test_argument_validation\n");
    setup_cpu_and_vectors(&cpu, &memory, 0u);

    CHECK(am_cpu_request_autovector_interrupt(NULL, &memory, 1u, &taken) ==
          AM_ERROR_INVALID_ARGUMENT, "a NULL cpu is rejected with AM_ERROR_INVALID_ARGUMENT");
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 1u, NULL) ==
          AM_ERROR_INVALID_ARGUMENT, "*** a NULL out_taken is rejected - out_taken is MANDATORY, "
          "since a caller with no way to read the decision cannot act on it");
    CHECK(am_cpu_request_autovector_interrupt(&uninitialized, &memory, 1u, &taken) ==
          AM_ERROR_NOT_INITIALIZED, "an uninitialized cpu is rejected with "
          "AM_ERROR_NOT_INITIALIZED");
    CHECK(am_cpu_request_autovector_interrupt(&uninitialized, &memory, 1u, NULL) ==
          AM_ERROR_INVALID_ARGUMENT, "argument validation precedes the initialization check - the "
          "established two-check preamble order, unchanged");

    cpu_before = cpu;
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 8u, &taken) ==
          AM_ERROR_INVALID_ARGUMENT, "*** level 8 is rejected - three interrupt request lines "
          "cannot encode a level above 7");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0,
          "a rejected out-of-range level leaves cpu completely unchanged");
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 255u, &taken) ==
          AM_ERROR_INVALID_ARGUMENT, "level 255 is rejected for the same reason");
}

/* ===================== failure propagation ===================== */

static void test_vector_read_failure_propagates_and_leaves_the_mask_un_updated(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0}; /* deliberately NOT am_memory_init'd - every autovector address
                                * is well inside chip RAM, and on the historical map no address
                                * can fail at all (ADR-0016), so an uninitialized memory is the
                                * only way to make the vector read itself fail */
    int taken = -1;

    printf("test_vector_read_failure_propagates_and_leaves_the_mask_un_updated\n");
    am_cpu_init(&cpu);
    cpu.pc = TEST_PC;
    cpu.ssp = TEST_SSP;
    cpu.sr = (uint16_t)(5u << AM_CPU_SR_IPL_SHIFT);
    cpu_before = cpu;

    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken) ==
          AM_ERROR_NOT_INITIALIZED, "the composed am_cpu_raise_exception's own vector-read failure "
          "is propagated verbatim, not remapped");
    CHECK(taken == 0, "out_taken reports NOT taken on a failed entry");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu is byte-for-byte unchanged");
    CHECK(((cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 5u,
          "*** the interrupt mask is still the PRIOR 5 - the mask update never runs when entry "
          "fails");
}

static void test_frame_write_failure_propagates_and_leaves_the_mask_un_updated(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    am_memory_t memory_before;
    int taken = -1;

    printf("test_frame_write_failure_propagates_and_leaves_the_mask_un_updated\n");
    setup_cpu_and_vectors(&cpu, &memory, 5u);
    cpu.ssp = 0x00000003u; /* new_ssp = ssp-6 wraps huge; the pc push at new_ssp+2 fails first */
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    cpu_before = cpu;
    memory_before = memory;

    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken) ==
          AM_ERROR_INVALID_ARGUMENT, "the pc-push failure is propagated verbatim");
    CHECK(taken == 0, "out_taken reports NOT taken");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu is byte-for-byte unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is byte-for-byte unchanged "
          "- the first frame write failed before anything reached memory");
    CHECK(((cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 5u,
          "*** the interrupt mask is still the PRIOR 5 - un-updated");
    memfault_reset();
}

static void test_sr_write_failure_inherits_the_disclosed_partial_frame_behavior(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t cpu_before;
    am_memory_t memory = {0};
    uint32_t partial_frame_pc = 0u;
    int taken = -1;

    printf("test_sr_write_failure_inherits_the_disclosed_partial_frame_behavior\n");
    setup_cpu_and_vectors(&cpu, &memory, 5u);
    cpu.ssp = 0x00000004u; /* new_ssp = 0xFFFFFFFE: the pc write at new_ssp+2 wraps to address 0
                             * and SUCCEEDS, the sr write at 0xFFFFFFFE itself then fails - the
                             * only way to reach am_cpu_raise_exception's own disclosed
                             * partial-frame-write path */
    memfault_fail_address(0x00FFFFFEu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    cpu_before = cpu;

    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken) ==
          AM_ERROR_INVALID_ARGUMENT, "the sr-push failure is propagated verbatim");
    CHECK(taken == 0, "out_taken reports NOT taken");
    CHECK(memcmp(&cpu_before, &cpu, sizeof(cpu)) == 0, "cpu is byte-for-byte unchanged, mask "
          "included - the mask update never runs when entry fails");
    am_memory_read32(&memory, 0x00000000u, &partial_frame_pc);
    CHECK(partial_frame_pc == TEST_PC, "*** the pc half of the frame IS already in memory - "
          "am_cpu_raise_exception's own DISCLOSED partial-write non-atomicity, inherited here "
          "unchanged and stated rather than hidden");
    memfault_reset();
}

/* ===================== round trip and determinism ===================== */

static void test_rte_round_trip_restores_a_non_zero_prior_mask(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t prior_sr;
    int taken = -1;

    printf("test_rte_round_trip_restores_a_non_zero_prior_mask\n");
    setup_cpu_and_vectors(&cpu, &memory, 5u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_X | AM_CPU_SR_C);
    prior_sr = cpu.sr;
    /* level 6's own handler is itself just an RTE */
    am_memory_write16(&memory, handler_address(6u), (uint16_t)AM_CPU_OPCODE_RTE_MATCH);

    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 6u, &taken) == AM_OK && taken == 1,
          "level 6 against mask 5 is taken");
    CHECK(((cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 6u,
          "inside the handler the mask is the acknowledged 6");
    CHECK(cpu.pc == handler_address(6u), "pc is at the handler");

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTE in the handler returns AM_OK");
    CHECK(cpu.sr == prior_sr, "*** RTE restores the FULL pre-interrupt sr, the NON-ZERO interrupt "
          "mask 5 included - the entry/return round trip is complete with no new RTE work");
    CHECK(cpu.pc == TEST_PC, "pc is restored to the interrupted instruction's own address");
    CHECK(cpu.ssp == TEST_SSP, "ssp is restored - the frame is fully unwound");
}

static void test_request_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int taken_a = -1;
    int taken_b = -1;

    printf("test_request_is_deterministic_across_instances\n");
    setup_cpu_and_vectors(&cpu_a, &memory_a, 5u);
    setup_cpu_and_vectors(&cpu_b, &memory_b, 5u);

    am_cpu_request_autovector_interrupt(&cpu_a, &memory_a, 6u, &taken_a);
    am_cpu_request_autovector_interrupt(&cpu_b, &memory_b, 6u, &taken_b);

    CHECK(taken_a == taken_b, "both instances report the same decision");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0, "both cpu instances end byte-for-byte "
          "identical");
    CHECK(memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0, "both memory instances end "
          "byte-for-byte identical");
}

int main(void)
{
    printf("=== Aminds CPU Autovectored Interrupt Entry verification "
           "(R0324: am_cpu_request_autovector_interrupt) ===\n\n");

    test_recognition_matrix_at_every_boundary();
    test_level_zero_is_a_valid_no_op();
    test_rejected_request_leaves_cpu_and_memory_byte_for_byte_unchanged();
    test_out_taken_is_written_on_both_paths();

    test_taken_request_jumps_through_the_autovector_for_every_level();
    test_taken_request_pushes_the_pre_interrupt_sr_including_a_non_zero_mask();
    test_taken_request_pushes_pc_with_no_adjustment();
    test_final_sr_field_by_field();

    test_argument_validation();

    test_vector_read_failure_propagates_and_leaves_the_mask_un_updated();
    test_frame_write_failure_propagates_and_leaves_the_mask_un_updated();
    test_sr_write_failure_inherits_the_disclosed_partial_frame_behavior();

    test_rte_round_trip_restores_a_non_zero_prior_mask();
    test_request_is_deterministic_across_instances();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
