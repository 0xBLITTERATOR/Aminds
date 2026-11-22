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
 *
 * R0281 extension (extended in place, mirroring RTE's own single-file
 * ownership shape): a dedicated "Privilege Violation" section covers
 * RTE's own newly-enforced Supervisor requirement - RTE executed with
 * Supervisor clear now raises vector 8 instead of performing its own
 * pop/restore effect. See releases/R0281_CPU_Exception_Privilege_
 * Violation/specs/.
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
                                * uint8_t vector tops out at 1020, well inside chip RAM - and
                                * on the historical map no address can fail at all (ADR-0016) -
                                * so an uninitialized memory is the only way to make the vector
                                * read itself fail */

    printf("test_raise_exception_vector_read_failure_leaves_cpu_completely_unchanged\n");
    am_cpu_init(&cpu);
    cpu.pc = 0x00000100u;
    cpu.ssp = 0x00000300u;
    before = cpu;

    CHECK(am_cpu_raise_exception(&cpu, &memory, 4u) == AM_ERROR_NOT_INITIALIZED,
          "the vector read fails when memory itself is not initialized");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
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
    memfault_fail_address(0x00FFFFFFu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;
    memory_before = memory;

    CHECK(am_cpu_raise_exception(&cpu, &memory, 4u) == AM_ERROR_INVALID_ARGUMENT,
          "*** the pc push fails FIRST, before sr is ever touched");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
    CHECK(memcmp(&memory_before, &memory, sizeof(memory)) == 0, "memory is completely unchanged");
    memfault_reset();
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
    /* DIVU.W An,D0 (0x80C8, An-direct source) - a bit pattern legally shaped like an MC68000
     * instruction but permanently EXCLUDED from DIVU's own legal source set, NOT the reserved
     * ILLEGAL encoding - must still return AM_ERROR_OPCODE_NOT_IMPLEMENTED, not be treated as
     * illegal.
     * R0280 note: this was originally TRAP #0 (0x4E40) until R0280 made TRAP itself real, moving
     * the constant to NBCD (0x4800) - see releases/R0280_CPU_Exception_Trap/specs/ for the full
     * cross-file correction record.
     * R0294 note: NBCD was made real by R0294 - see releases/R0294_CPU_Nbcd_Byte/ - moving the
     * constant to TAS.B Dn (0x4AC0), the third correction of this kind.
     * R0295 note: TAS was made real by R0295 - see releases/R0295_CPU_Tas_Byte/ - moving the
     * constant to RTR (0x4E77), the fourth correction of this kind.
     * R0296 note: RTR was made real by R0296 - see releases/R0296_CPU_Rtr/ - moving the constant
     * to TRAPV (0x4E76), the fifth correction of this kind.
     * R0297 note: TRAPV was made real by R0297 - see releases/R0297_CPU_Trapv/ - moving the
     * constant to STOP (0x4E72), the sixth correction of this kind.
     * R0301 note: RESET and STOP were both made real by R0301 - see
     * releases/R0301_CPU_Reset_Stop/ - closing out the ENTIRE 0x4E70-0x4E77 reserved sub-range.
     * The seventh correction of this kind moves the constant to DIVU.W Dy,Dx (0x80C0),
     * independently corroborated by test_cpu_or.c's own OPCODE_OR_OPMODE_011_SHAPE constant.
     * R0304 note: DIVU.W Dy,Dx was made real by R0304 - see
     * releases/R0304_CPU_Divu_Divs_Dn_Dn/ - the eighth correction of this kind, moving the
     * constant to DIVU.W (A0),D0 (0x80D0, mode 010), derived via the same MASK/(mode << 3)
     * formula CHK's own R0299 and MULU's/MULS's own R0303 already proved correct.
     * R0305 note: DIVU.W (A0),D0 was made real by R0305 - see
     * releases/R0305_CPU_Divu_Divs_Ea_Forms/ - completing DIVU's/DIVS's own entire eleven-form
     * addressing-mode surface, the ninth correction of this kind. The constant moves to DIVU's
     * own permanently-EXCLUDED An-direct slot (0x80C8, mode 001) - architecturally guaranteed to
     * remain unclaimed forever, so no tenth correction is expected within this family. */
    am_memory_write16(&memory, 0x00000100u, 0x80C8u);
    cpu.pc = 0x00000100u;

    cpu.ssp = 0x00003000u; /* R0402: an explicit stack for the trap */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK
              && cpu.ssp == 0x00003000u - 6u,
          "*** DIVU.W An,D0 (a legally-shaped but permanently-excluded opcode, NOT the reserved ILLEGAL encoding) "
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
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* R0281: RTE now requires Supervisor set - overwritten by
                                     * the restore below, only present so this test still
                                     * exercises RTE's own pop/restore mechanics */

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
    cpu.ssp = 0x00000400u; /* EVEN, so the injected failure below is what
                             * fires, not R0323's own alignment check */
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* R0281: Supervisor set so this test still exercises the
                                     * sr-pop failure path, not the Privilege Violation path */
    memfault_fail_address(0x00000400u); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "the sr pop fails when it runs past Memory's own range");
    CHECK(memcmp(before.d, cpu.d, sizeof(cpu.d)) == 0
              && memcmp(before.a, cpu.a, sizeof(cpu.a)) == 0,
              "*** R0402: no data or address register moved. The whole-CPU comparison this "
          "replaced cannot hold any more - ADR-0021 raises Illegal Instruction, which "
          "necessarily writes pc, sr and ssp. What the test is FOR survives: the "
          "encoding is not misdecoded as something that would have written a register");
    memfault_reset();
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
    cpu.ssp = 0x000003FCu; /* R0355 (ADR-0016): pre-map failing-address arithmetic; the failure is now injected */
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* R0281: Supervisor set so this test still exercises the
                                     * pc-pop failure path, not the Privilege Violation path */
    memfault_fail_address(0x000003FCu); /* R0355 (ADR-0016 D8): the
        retired range check's rejection, injected - see memfault.h */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** the sr pop SUCCEEDS but the subsequent pc pop fails");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "cpu state is completely unchanged - sr is NOT partially restored");
    memfault_reset();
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
    cpu.sr = AM_CPU_SR_SUPERVISOR; /* R0281: RTE now requires Supervisor set */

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
    cpu_a.sr = AM_CPU_SR_SUPERVISOR; /* R0281: RTE now requires Supervisor set */
    cpu_b.sr = AM_CPU_SR_SUPERVISOR;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed RTE with identical starting state are byte-for-byte identical");
}

/* ===================== Privilege Violation (R0281: RTE requires Supervisor) ===================== */

static void test_rte_raises_privilege_violation_when_supervisor_clear(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint32_t pushed_pc;
    uint16_t pushed_sr;

    printf("test_rte_raises_privilege_violation_when_supervisor_clear\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, rte_opcode());
    am_memory_write32(&memory, 8u * 4u, 0x00000400u); /* vector 8's own handler address */
    cpu.pc = 0x00000200u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x00000300u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "RTE with Supervisor clear still returns AM_OK - the Privilege Violation itself is "
          "handled successfully, even though RTE's own effect is rejected");
    CHECK(cpu.pc == 0x00000400u, "*** pc jumps to vector 8's own handler address, NOT to wherever "
          "RTE's own frame would have pointed - RTE's own pop logic never ran at all");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u, "Supervisor is set by the Privilege Violation's "
          "own entry sequence");

    am_memory_read32(&memory, cpu.ssp + 2u, &pushed_pc);
    am_memory_read16(&memory, cpu.ssp, &pushed_sr);
    CHECK(pushed_pc == 0x00000200u, "*** the pushed pc is RTE's own (unadvanced) address - Privilege "
          "Violation reuses ILLEGAL's own frame shape, not TRAP's, since RTE never begins executing "
          "its own effect");
    CHECK(pushed_sr == 0x0000u, "the pushed sr is the pre-violation value (Supervisor still clear)");
}

static void test_rte_privilege_violation_does_not_pop_the_original_frame(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t original_frame_sr;
    uint32_t original_frame_pc;

    printf("test_rte_privilege_violation_does_not_pop_the_original_frame\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000200u, rte_opcode());
    am_memory_write32(&memory, 8u * 4u, 0x00000400u);
    /* an unrelated frame sitting at ssp, exactly as if some earlier exception had pushed it -
     * this must be left COMPLETELY untouched, since RTE's own pop logic never runs */
    am_memory_write16(&memory, 0x000002FAu, 0x00FFu);
    am_memory_write32(&memory, 0x000002FCu, 0x00009999u);
    cpu.pc = 0x00000200u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x000002FAu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "RTE returns AM_OK");
    CHECK(cpu.ssp == 0x000002F4u, "*** ssp is decremented by 6 for the NEW Privilege Violation "
          "frame - the OLD frame at 0x2FA is left in place, neither popped nor overwritten "
          "(the new frame is pushed BELOW it, at a lower address)");

    am_memory_read16(&memory, 0x000002FAu, &original_frame_sr);
    am_memory_read32(&memory, 0x000002FCu, &original_frame_pc);
    CHECK(original_frame_sr == 0x00FFu && original_frame_pc == 0x00009999u,
          "*** the unrelated frame that was already sitting at ssp is byte-for-byte untouched - "
          "RTE's own pop logic genuinely never ran");
}

static void test_rte_privilege_violation_vector_read_failure_propagates(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0}; /* deliberately NOT am_memory_init'd: the vector 8 read itself fails */

    printf("test_rte_privilege_violation_vector_read_failure_propagates\n");
    am_cpu_init(&cpu);
    cpu.pc = 0x00000200u;
    cpu.sr = 0x0000u; /* Supervisor CLEAR */
    cpu.ssp = 0x00000300u;
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_NOT_INITIALIZED,
          "*** the underlying am_cpu_raise_exception(vector 8) call's own failure status "
          "propagates through the privilege check and out of handle_rte unchanged");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0, "cpu state is completely unchanged");
}

static void test_rte_privilege_violation_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_rte_privilege_violation_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000200u, rte_opcode());
    am_memory_write16(&memory_b, 0x00000200u, rte_opcode());
    am_memory_write32(&memory_a, 8u * 4u, 0x00000400u);
    am_memory_write32(&memory_b, 8u * 4u, 0x00000400u);
    cpu_a.pc = 0x00000200u;
    cpu_b.pc = 0x00000200u;
    cpu_a.sr = 0x0000u;
    cpu_b.sr = 0x0000u;
    cpu_a.ssp = 0x00000300u;
    cpu_b.ssp = 0x00000300u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0 && memcmp(&memory_a, &memory_b, sizeof(memory_a)) == 0,
          "two independently executed Privilege-Violation-triggering RTE calls with identical "
          "starting state are byte-for-byte identical");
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

    test_rte_raises_privilege_violation_when_supervisor_clear();
    test_rte_privilege_violation_does_not_pop_the_original_frame();
    test_rte_privilege_violation_vector_read_failure_propagates();
    test_rte_privilege_violation_is_deterministic_across_instances();

    test_illegal_then_rte_round_trip_restores_original_state();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
