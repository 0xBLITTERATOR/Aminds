/*
 * test_cpu_exception.c
 *
 * Host-Side Automated Validation for R0279 - CPU Exception Entry:
 * am_cpu_raise_exception (the new primitive, ADR-0009), ILLEGAL
 * (opcode 0x4AFC, the one real trigger this Release wires), and RTE
 * (opcode 0x4E73, the matching return mechanism) - the project's
 * first real MC68000 exception. Same tiny dependency-free
 * [PASS]/[FAIL] style as every prior test_cpu_*.c file.
 *
 * am_cpu_raise_exception pushes a 6-byte frame (pc, then sr - the
 * real hardware push order) onto ssp EXPLICITLY, sets Supervisor,
 * clears Trace, and jumps through the vector table entry at
 * `vector_number * 4`. RTE reverses this exactly. ILLEGAL simply
 * calls the primitive with vector_number=4.
 *
 * NULL/uninitialized-argument handling is opcode-independent and
 * already fully covered by test_cpu_instruction_cycle.c - not
 * duplicated here.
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

static void poison_registers(am_cpu_t *cpu)
{
    int i;
    for (i = 0; i < 8; i++) {
        cpu->d[i] = 0xDEAD0000u + (uint32_t)i;
    }
    for (i = 0; i < 7; i++) {
        cpu->a[i] = 0xBEEF0000u + (uint32_t)i;
    }
}

/* ===================== am_cpu_raise_exception (direct) ===================== */

static void test_raise_exception_basic(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t after;

    printf("test_raise_exception_basic\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 16u, 0x00000200u); /* vector 4's own handler address */
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0000u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_raise_exception(&cpu, &memory, 4u) == AM_OK, "raise_exception(4) returns AM_OK");
    CHECK(cpu.pc == 0x00000200u, "pc jumps to vector 4's own handler address");
    CHECK(cpu.ssp == 0x000002FAu, "ssp is decremented by exactly 6 (the frame size)");
    am_memory_read32(&memory, cpu.ssp + 2u, &after);
    CHECK(after == 0x00000100u, "*** pc is pushed FIRST, at ssp+2 (the real hardware push order)");
}

static void test_raise_exception_pushes_pc_then_sr_at_correct_offsets(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t pushed_sr;
    uint32_t pushed_pc;

    printf("test_raise_exception_pushes_pc_then_sr_at_correct_offsets\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 16u, 0x00000200u);
    cpu.pc = 0x00000123u;
    cpu.sr = 0x0015u; /* X, Z, C set - the OLD sr, distinguishable from the NEW one */
    cpu.ssp = 0x00000300u;

    am_cpu_raise_exception(&cpu, &memory, 4u);

    am_memory_read16(&memory, cpu.ssp, &pushed_sr);
    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_sr == 0x0015u, "*** sr sits at ssp+0 (the new top of stack) and is the OLD "
          "(pre-exception) value");
    CHECK(pushed_pc == 0x00000123u, "pc sits at ssp+2 and is the OLD (pre-exception) value");
}

static void test_raise_exception_sets_supervisor_and_clears_trace(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_raise_exception_sets_supervisor_and_clears_trace\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 16u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.sr = AM_CPU_SR_TRACE; /* Trace SET, Supervisor CLEAR beforehand */
    cpu.ssp = 0x00000300u;

    am_cpu_raise_exception(&cpu, &memory, 4u);

    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor is SET after exception entry");
    CHECK((cpu.sr & AM_CPU_SR_TRACE) == 0u, "*** Trace is CLEARED after exception entry");
}

static void test_raise_exception_preserves_ipl_and_ccr_bits(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t preserved_bits = (uint16_t)(AM_CPU_SR_IPL_MASK | AM_CPU_SR_X | AM_CPU_SR_N |
                                          AM_CPU_SR_Z | AM_CPU_SR_V | AM_CPU_SR_C);

    printf("test_raise_exception_preserves_ipl_and_ccr_bits\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 16u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.sr = preserved_bits;
    cpu.ssp = 0x00000300u;

    am_cpu_raise_exception(&cpu, &memory, 4u);

    CHECK((cpu.sr & preserved_bits) == preserved_bits, "*** the interrupt priority mask and every "
          "CCR bit (X/N/Z/V/C) are all unchanged - only Supervisor/Trace are touched by exception "
          "entry");
}

static void test_raise_exception_targets_ssp_explicitly_even_from_user_mode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_raise_exception_targets_ssp_explicitly_even_from_user_mode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 16u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR: currently in USER mode */
    cpu.usp = 0x00000200u;
    cpu.ssp = 0x00000300u;

    am_cpu_raise_exception(&cpu, &memory, 4u);

    CHECK(cpu.ssp == 0x000002FAu, "*** ssp (NOT usp) is decremented and used for the push, even "
          "though the CPU was in user mode when the exception was raised");
    CHECK(cpu.usp == 0x00000200u, "usp itself is completely untouched");
}

static void test_raise_exception_vector_read_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0}; /* deliberately NOT am_memory_init'd - every vector_number*4 for a
                                * uint8_t vector tops out at 1020, always within Memory's own
                                * 1024-byte range, so an uninitialized memory is the only way to
                                * make the vector read itself fail */

    printf("test_raise_exception_vector_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;
    before = cpu;

    CHECK(am_cpu_raise_exception(&cpu, &memory, 4u) == AM_ERROR_NOT_INITIALIZED,
          "the vector read fails when memory itself is not initialized");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_raise_exception_pc_push_failure_leaves_cpu_and_memory_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    am_memory_t memory_before;

    printf("test_raise_exception_pc_push_failure_leaves_cpu_and_memory_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 16u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000003u; /* new_ssp = -3 wraps huge; pc push (at new_ssp+2) fails */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_raise_exception(&cpu, &memory, 4u) == AM_ERROR_INVALID_ARGUMENT,
          "*** the pc push fails FIRST, before sr is ever touched");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
}

static void test_raise_exception_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_raise_exception_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write32(&memory_a, 16u, 0x00000200u);
    am_memory_write32(&memory_b, 16u, 0x00000200u);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.ssp = 0x00000300u;
    cpu_b.ssp = 0x00000300u;

    am_cpu_raise_exception(&cpu_a, &memory_a, 4u);
    am_cpu_raise_exception(&cpu_b, &memory_b, 4u);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed raise_exception(4) calls with identical starting state are "
          "byte-for-byte identical");
}

/* ===================== ILLEGAL (opcode 0x4AFC) ===================== */

static uint16_t illegal_opcode(void) { return (uint16_t)AM_CPU_OPCODE_ILLEGAL_MATCH; }

static void test_illegal_raises_vector_4(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_illegal_raises_vector_4\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, illegal_opcode());
    am_memory_write32(&memory, 16u, 0x00000200u); /* vector 4's own handler address */
    cpu.pc = 0x00000100u;
    cpu.sr = 0x0000u;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ILLEGAL returns AM_OK");
    CHECK(cpu.pc == 0x00000200u, "*** pc jumps to vector 4's own handler - ILLEGAL genuinely raises "
          "Illegal Instruction, not a plain host-level error");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor is set");
}

static void test_illegal_pushes_the_address_of_the_illegal_opcode_itself(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;

    printf("test_illegal_pushes_the_address_of_the_illegal_opcode_itself\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, illegal_opcode());
    am_memory_write32(&memory, 16u, 0x00000200u);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu, &memory);

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    CHECK(pushed_pc == 0x00000100u, "*** the pushed pc is the address of the ILLEGAL opcode ITSELF "
          "(pc was never advanced past it before the exception was raised) - matching real hardware, "
          "where ILLEGAL never completes normally");
}

static void test_illegal_does_not_misdecode_unimplemented_opcode(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_illegal_does_not_misdecode_unimplemented_opcode\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    /* NBCD Dn (0x4800) - a legally-defined but still-undecoded opcode, NOT the reserved ILLEGAL
     * encoding - must still return AM_ERROR_OPCODE_NOT_IMPLEMENTED, not be treated as illegal.
     * R0280 note: this was originally TRAP #0 (0x4E40) until R0280 made TRAP itself real - see
     * releases/R0280_CPU_Exception_Trap/specs/ for the full cross-file correction record. */
    am_memory_write16(&memory, 0x00000100u, 0x4800u);
    cpu.pc = 0x00000100u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_OPCODE_NOT_IMPLEMENTED,
          "*** NBCD Dn (a legally-defined-but-undecoded opcode, NOT the reserved ILLEGAL encoding) "
          "still returns AM_ERROR_OPCODE_NOT_IMPLEMENTED - AM_ERROR_OPCODE_NOT_IMPLEMENTED's own "
          "\"legal but undecoded\" contract is completely untouched by this Release");
}

static void test_illegal_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_illegal_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000100u, illegal_opcode());
    am_memory_write16(&memory_b, 0x00000100u, illegal_opcode());
    am_memory_write32(&memory_a, 16u, 0x00000200u);
    am_memory_write32(&memory_b, 16u, 0x00000200u);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;
    cpu_a.ssp = 0x00000300u;
    cpu_b.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed ILLEGAL with identical starting state are byte-for-byte "
          "identical");
}

/* ===================== RTE (opcode 0x4E73) ===================== */

static uint16_t rte_opcode(void) { return (uint16_t)AM_CPU_OPCODE_RTE_MATCH; }

static void test_rte_restores_sr_and_pc(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rte_restores_sr_and_pc\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, rte_opcode());
    am_memory_write16(&memory, 0x000002FAu, 0x0015u); /* sr at ssp+0 */
    am_memory_write32(&memory, 0x000002FCu, 0x00000100u); /* pc at ssp+2 */
    cpu.pc = 0x00000200u;
    cpu.ssp = 0x000002FAu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTE returns AM_OK");
    CHECK(cpu.sr == 0x0015u, "sr is restored from ssp+0");
    CHECK(cpu.pc == 0x00000100u, "pc is restored from ssp+2");
    CHECK(cpu.ssp == 0x00000300u, "*** ssp is advanced by exactly 6, undoing the frame");
}

static void test_rte_sr_pop_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_rte_sr_pop_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, rte_opcode());
    cpu.pc = 0x00000200u;
    cpu.ssp = 0x000003FFu; /* > Memory's own 1024-byte range */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the sr pop fails when it runs past Memory's own range");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0, "cpu state is completely unchanged");
}

static void test_rte_pc_pop_failure_leaves_cpu_completely_unchanged(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_rte_pc_pop_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, rte_opcode());
    am_memory_write16(&memory, 0x000003FCu, 0x0000u); /* sr pop SUCCEEDS */
    cpu.pc = 0x00000200u;
    cpu.ssp = 0x000003FCu; /* +2 = 1022; pc pop (4 bytes from 1022) runs past 1024 */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the sr pop SUCCEEDS but the subsequent pc pop fails");
    CHECK(memcmp(&before, &cpu, sizeof(cpu)) == 0,
          "cpu state is completely unchanged - sr is NOT partially restored");
}

static void test_rte_targets_correct_memory_only(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_rte_targets_correct_memory_only\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, rte_opcode());
    am_memory_write16(&memory, 0x000002FAu, 0x0015u);
    am_memory_write32(&memory, 0x000002FCu, 0x00000100u);
    cpu.pc = 0x00000200u;
    cpu.ssp = 0x000002FAu;
    poison_registers(&cpu);
    cpu.usp = 0xCAFEBABEu;

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u, "every D register is unchanged");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u, "every A register is unchanged");
    CHECK(cpu.usp == 0xCAFEBABEu, "usp is unchanged");
}

static void test_rte_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rte_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000200u, rte_opcode());
    am_memory_write16(&memory_b, 0x00000200u, rte_opcode());
    am_memory_write16(&memory_a, 0x000002FAu, 0x0015u);
    am_memory_write16(&memory_b, 0x000002FAu, 0x0015u);
    am_memory_write32(&memory_a, 0x000002FCu, 0x00000100u);
    am_memory_write32(&memory_b, 0x000002FCu, 0x00000100u);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.ssp = 0x000002FAu;
    cpu_b.ssp = 0x000002FAu;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed RTE with identical starting state are byte-for-byte identical");
}

/* ===================== Round-trip: ILLEGAL then RTE ===================== */

static void test_illegal_then_rte_round_trip_restores_original_state(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t original_sr = 0x0011u; /* X, C set */

    printf("test_illegal_then_rte_round_trip_restores_original_state\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, illegal_opcode());
    am_memory_write32(&memory, 16u, 0x00000200u); /* vector 4's own handler */
    am_memory_write16(&memory, 0x00000200u, rte_opcode()); /* the handler is itself just RTE */
    cpu.pc = 0x00000100u;
    cpu.sr = original_sr;
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ILLEGAL returns AM_OK");
    CHECK(cpu.pc == 0x00000200u, "pc is now at the handler (RTE itself)");

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTE returns AM_OK");
    CHECK(cpu.pc == 0x00000100u, "*** pc is restored to the ORIGINAL ILLEGAL opcode's own address - "
          "the round trip is exact");
    CHECK(cpu.sr == original_sr, "*** sr is restored to its ORIGINAL pre-exception value, "
          "Supervisor/Trace included - ILLEGAL's own entry and RTE's own return are exact inverses, "
          "the same pairing precedent BSR/RTS already established (R0022)");
    CHECK(cpu.ssp == 0x00000300u, "ssp is restored to its original value - the frame is fully unwound");
}

int main(void)
{
    printf("=== Aminds CPU Exception Entry verification "
           "(R0279: am_cpu_raise_exception, ILLEGAL, RTE) ===\n\n");

    test_raise_exception_basic();
    test_raise_exception_pushes_pc_then_sr_at_correct_offsets();
    test_raise_exception_sets_supervisor_and_clears_trace();
    test_raise_exception_preserves_ipl_and_ccr_bits();
    test_raise_exception_targets_ssp_explicitly_even_from_user_mode();
    test_raise_exception_vector_read_failure_leaves_cpu_completely_unchanged();
    test_raise_exception_pc_push_failure_leaves_cpu_and_memory_completely_unchanged();
    test_raise_exception_is_deterministic_across_instances();

    test_illegal_raises_vector_4();
    test_illegal_pushes_the_address_of_the_illegal_opcode_itself();
    test_illegal_does_not_misdecode_unimplemented_opcode();
    test_illegal_is_deterministic_across_instances();

    test_rte_restores_sr_and_pc();
    test_rte_sr_pop_failure_leaves_cpu_completely_unchanged();
    test_rte_pc_pop_failure_leaves_cpu_completely_unchanged();
    test_rte_targets_correct_memory_only();
    test_rte_is_deterministic_across_instances();

    test_illegal_then_rte_round_trip_restores_original_state();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
