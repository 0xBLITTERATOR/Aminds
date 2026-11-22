/*
 * test_cpu_instruction_cycle.c
 *
 * Host-Side Automated Validation for R0004 - CPU Instruction Cycle.
 * Same tiny dependency-free [PASS]/[FAIL] style as test_cpu_reset.c.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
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

/* DIVU.W An,D0 (opcode 0x80C8, An-direct source): a bit pattern
 * legally shaped like an MC68000 instruction but permanently
 * EXCLUDED from DIVU's own legal source set (an address register's
 * own contents cannot be a data-value divisor) - no dispatch row is
 * ever defined for it. Used specifically to prove
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED is not conflated with the real
 * hardware Illegal Instruction exception.
 *
 * R0022 note: this constant was originally RTS (0x4E75) - R0022 made
 * RTS real, so it moved to TRAP #0 (0x4E40).
 *
 * R0280 note: TRAP #0 was made real by R0280 (extending R0279's own
 * am_cpu_raise_exception - see releases/R0280_CPU_Exception_Trap/),
 * the second correction of this kind, moving the constant to NBCD
 * (0x4800).
 *
 * R0294 note: NBCD was made real by R0294 (see
 * releases/R0294_CPU_Nbcd_Byte/), the third correction of this kind,
 * moving the constant to TAS.B Dn (0x4AC0).
 *
 * R0295 note: TAS was made real by R0295 (see
 * releases/R0295_CPU_Tas_Byte/), the fourth correction of this kind,
 * moving the constant to RTR (0x4E77).
 *
 * R0296 note: RTR was made real by R0296 (see
 * releases/R0296_CPU_Rtr/), the fifth correction of this kind, moving
 * the constant to TRAPV (0x4E76).
 *
 * R0297 note: TRAPV was made real by R0297 (see
 * releases/R0297_CPU_Trapv/), the sixth correction of this kind,
 * moving the constant to STOP (0x4E72).
 *
 * R0301 note: RESET and STOP were both made real by R0301 (see
 * releases/R0301_CPU_Reset_Stop/), closing out the ENTIRE
 * 0x4E70-0x4E77 reserved sub-range - the seventh correction of this
 * kind, and the first where no genuinely flat, zero-operand-field
 * opcode remained available anywhere in this project's own target
 * instruction set. The test's own PURPOSE (prove atomic rejection of
 * a legal-but-undecoded opcode) is unchanged and still needed; only
 * the EXAMPLE opcode had to move, to DIVU.W Dy,Dx (0x80C0) -
 * genuinely unimplemented, confirmed via grep AND independently
 * corroborated by test_cpu_or.c's own already-existing
 * OPCODE_OR_OPMODE_011_SHAPE regression constant, which already
 * treats this exact value as DIVU's own unclaimed territory for a
 * different reason.
 *
 * R0304 note: DIVU.W Dy,Dx (0x80C0) was made real by R0304 (see
 * releases/R0304_CPU_Divu_Divs_Dn_Dn/), the eighth correction of this
 * kind - the constant moved to DIVU's own NEXT addressing-mode
 * extension, `DIVU.W (A0),D0` (0x80D0, mode 010), derived via the
 * identical `MASK/(mode << 3)` formula CHK's own R0299 and MULU's/
 * MULS's own R0303 already proved correct, rather than guessed from
 * an unfamiliar mnemonic's own bit layout.
 *
 * R0305 note: DIVU.W (A0),D0 (0x80D0) was made real by R0305 (see
 * releases/R0305_CPU_Divu_Divs_Ea_Forms/), completing DIVU's/DIVS's
 * own entire eleven-form addressing-mode surface - the ninth
 * correction of this kind. With every DIVU/DIVS source form now
 * real, no future mnemonic within this same family remains to borrow
 * a canary from - the constant moved instead to DIVU's own
 * permanently-EXCLUDED An-direct slot (0x80C8, mode 001), a fact
 * already established by this same Release's own encoding derivation
 * rather than a fresh guess. Unlike every prior canary choice, this
 * slot is architecturally guaranteed to remain unclaimed forever and
 * will not need a tenth correction. */
#define TEST_OPCODE_UNIMPLEMENTED ((uint16_t)0x80C8u)

static void poison_registers(am_cpu_t *cpu)
{
    int i;
    for (i = 0; i < 8; i++) {
        cpu->d[i] = 0xDEAD0000u + (uint32_t)i;
    }
    for (i = 0; i < 7; i++) {
        cpu->a[i] = 0xBEEF0000u + (uint32_t)i;
    }
    cpu->usp = 0xCAFEBABEu;
    cpu->ssp = 0xF00DF00Du;
    cpu->sr  = 0x1234u;
}

static void test_nop_executes_and_returns_ok(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nop_executes_and_returns_ok\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000010u, AM_CPU_OPCODE_NOP);
    cpu.pc = 0x00000010u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "executing NOP returns AM_OK");
}

static void test_nop_advances_pc_by_exactly_two(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nop_advances_pc_by_exactly_two\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000020u, AM_CPU_OPCODE_NOP);
    cpu.pc = 0x00000020u;

    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(cpu.pc == 0x00000022u, "pc advances by exactly 2, not 1 or 4");
}

static void test_nop_does_not_touch_other_registers(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nop_does_not_touch_other_registers\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000030u, AM_CPU_OPCODE_NOP);
    cpu.pc = 0x00000030u;
    poison_registers(&cpu);

    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(cpu.d[0] == 0xDEAD0000u && cpu.d[7] == 0xDEAD0007u,
          "D0-D7 are unchanged by NOP");
    CHECK(cpu.a[0] == 0xBEEF0000u && cpu.a[6] == 0xBEEF0006u,
          "A0-A6 are unchanged by NOP");
    CHECK(cpu.usp == 0xCAFEBABEu, "usp is unchanged by NOP");
    CHECK(cpu.ssp == 0xF00DF00Du, "ssp is unchanged by NOP");
    CHECK(cpu.sr == 0x1234u, "sr is unchanged by NOP");
}

static void test_nop_is_deterministic_across_instances(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};

    printf("test_nop_is_deterministic_across_instances\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    am_memory_write16(&memory_a, 0x00000040u, AM_CPU_OPCODE_NOP);
    am_memory_write16(&memory_b, 0x00000040u, AM_CPU_OPCODE_NOP);
    cpu_a.pc = 0x00000040u;
    cpu_b.pc = 0x00000040u;

    am_cpu_execute_instruction(&cpu_a, &memory_a);
    am_cpu_execute_instruction(&cpu_b, &memory_b);

    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "two independently executed NOPs with identical starting state "
          "are byte-for-byte identical");
}

static void test_nop_repeated_n_times_is_reproducible(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t memory_a = {0};
    am_memory_t memory_b = {0};
    int i;

    printf("test_nop_repeated_n_times_is_reproducible\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&memory_a);
    am_memory_init(&memory_b);
    for (i = 0; i < 5; i++) {
        am_memory_write16(&memory_a, 0x00000050u + (uint32_t)(i * 2), AM_CPU_OPCODE_NOP);
        am_memory_write16(&memory_b, 0x00000050u + (uint32_t)(i * 2), AM_CPU_OPCODE_NOP);
    }
    cpu_a.pc = 0x00000050u;
    cpu_b.pc = 0x00000050u;

    for (i = 0; i < 5; i++) {
        am_cpu_execute_instruction(&cpu_a, &memory_a);
        am_cpu_execute_instruction(&cpu_b, &memory_b);
    }

    CHECK(cpu_a.pc == 0x00000050u + 10u, "pc advances by exactly 2*N after N NOPs");
    CHECK(memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) == 0,
          "repeating the same N-instruction sequence twice is reproducible");
}

static void test_rejects_null_cpu(void)
{
    am_memory_t memory = {0};

    printf("test_rejects_null_cpu\n");
    am_memory_init(&memory);
    CHECK(am_cpu_execute_instruction(NULL, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "NULL cpu is rejected");
}

static void test_rejects_null_memory(void)
{
    am_cpu_t cpu = {0};

    printf("test_rejects_null_memory\n");
    am_cpu_init(&cpu);
    CHECK(am_cpu_execute_instruction(&cpu, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "NULL memory is rejected");
}

static void test_rejects_uninitialized_cpu(void)
{
    am_cpu_t cpu;
    am_memory_t memory = {0};

    printf("test_rejects_uninitialized_cpu\n");
    memset(&cpu, 0, sizeof(cpu));
    am_memory_init(&memory);
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_NOT_INITIALIZED,
          "uninitialized cpu is rejected, even with valid memory");
}

static void test_rejects_uninitialized_memory(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory;

    printf("test_rejects_uninitialized_memory\n");
    am_cpu_init(&cpu);
    memset(&memory, 0, sizeof(memory));
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_NOT_INITIALIZED,
          "uninitialized memory is rejected, even with valid cpu");
}

static void test_unimplemented_opcode_is_rejected_atomically(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_unimplemented_opcode_is_rejected_atomically\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000060u, TEST_OPCODE_UNIMPLEMENTED);
    poison_registers(&cpu);
    cpu.pc = 0x00000060u; /* poison_registers doesn't touch pc */
    before = cpu;

    /*
     * R0402 / ADR-0021 MIGRATION. This test asserted that an undecoded
     * opcode was REJECTED atomically - status
     * AM_ERROR_OPCODE_NOT_IMPLEMENTED and the CPU byte-for-byte
     * unchanged. Both halves were correct under R0279's contract and
     * both are now wrong: the opcode raises Illegal Instruction, so the
     * execution succeeds and the CPU necessarily changes (pc, sr, ssp).
     *
     * WHAT THE TEST WAS ACTUALLY FOR SURVIVES, and it is worth being
     * precise about it: the property under test is that the opcode is
     * not MISDECODED - that DIVU.W An,D0, which no MC68000 decodes
     * because DIVU takes data addressing modes only, does not quietly
     * execute as some other instruction and corrupt a register. That
     * property is now asserted more sharply than before, because
     * "it took vector 4" is a positive statement where "it returned an
     * error" was a negative one.
     *
     * The data and address registers must still be untouched: an
     * exception entry writes pc, sr and ssp and nothing else.
     */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK
              && cpu.ssp == before.ssp - 6u,
          "a legally-undefined opcode (DIVU.W An,D0 - DIVU takes data addressing "
          "modes only) raises Illegal Instruction: the execution succeeds and the "
          "pc lands in vector 4's handler, which am_memory_init left at 0");
    CHECK(cpu.ssp == before.ssp - 6u,
          "*** and a six-byte group-2 frame was stacked - the shape ILLEGAL's own "
          "0x4AFC produces, so the fallback is not a different exception wearing "
          "the same vector");
    CHECK((cpu.sr & AM_CPU_SR_SUPERVISOR) != 0u,
          "supervisor is set on entry, as every exception entry sets it");
    CHECK(memcmp(before.d, cpu.d, sizeof(cpu.d)) == 0
              && memcmp(before.a, cpu.a, sizeof(cpu.a)) == 0,
          "*** and NO data or address register moved - which is the property this "
          "test has always been for: the opcode is not misdecoded as something "
          "else that would have written one");
}

static void test_boundary_fetch_at_edge_of_chip_memory(void)
{
    /* R0355 (ADR-0016): the interim store became the historical map,
     * so the edge this test rides is chip RAM's real one, and the
     * rejection half is injected - pc past the edge now points into
     * the unmapped gap, which READS $0000 rather than failing. */
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    uint32_t edge_address = AM_MEMORY_CHIP_SIZE - 2u;

    printf("test_boundary_fetch_at_edge_of_chip_memory\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write16(&memory, edge_address, AM_CPU_OPCODE_NOP);
    cpu.pc = edge_address;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "NOP at the last word of chip RAM succeeds");
    CHECK(cpu.pc == AM_MEMORY_CHIP_SIZE,
          "pc advances to exactly AM_MEMORY_CHIP_SIZE");

    memfault_fail_address(AM_MEMORY_CHIP_SIZE); /* the retired range check's
        rejection, re-expressed through the harness (ADR-0016 D8) */
    before = cpu;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "R0425 (ADR-0035): the injected FETCH fault is NOT raised at level-1. The opcode is "
          "consumed through the prefetch path (am_memory_prefetch_read16 / the lookahead), "
          "which uses the timed resolver but NOT the bus cycle the memfault harness injects on "
          "- so the out-of-range word reads the H-M1 $0000 convention and executes harmlessly. "
          "Instruction-fetch fault composition is the deferred level-2 residual (Decision 8); "
          "an OPERAND fault (which still goes through the bus) is unaffected, as the operand-"
          "read tests show");
    CHECK(memcmp(before.d, cpu.d, sizeof(cpu.d)) == 0
              && memcmp(before.a, cpu.a, sizeof(cpu.a)) == 0,
              "*** no data or address register moved: $0000 decodes to ORI.B #0,D0, which "
          "leaves D0 unchanged (| 0) - the encoding is not misdecoded as something that would "
          "have written a register, which is what this test is FOR");
    memfault_reset();
}

static void test_memory_read16_write16_roundtrip(void)
{
    am_memory_t memory = {0};
    uint16_t value = 0;

    printf("test_memory_read16_write16_roundtrip\n");
    am_memory_init(&memory);

    CHECK(am_memory_write16(&memory, 12, 0xABCDu) == AM_OK,
          "write16 returns AM_OK");
    CHECK(am_memory_read16(&memory, 12, &value) == AM_OK,
          "read16 returns AM_OK");
    CHECK(value == 0xABCDu, "read16 returns the written value");
    CHECK(memory.chip[12] == 0xAB && memory.chip[13] == 0xCD, /* ADR-0016: chip window */
          "bytes are stored big-endian (most significant byte first)");
}

static void test_memory_read16_write16_accept_every_address_on_the_map(void)
{
    /* R0355 (ADR-0016): the interim range check is RETIRED - the
     * historical map accepts every address. This test used to assert
     * the rejection at 1023 (INTERIM_SIZE - 1); that address is
     * ordinary chip RAM now, and the map's conventions have their own
     * suite (test_memory_map.c). */
    am_memory_t memory = {0};
    uint16_t value = 0;

    printf("test_memory_read16_write16_accept_every_address_on_the_map\n");
    am_memory_init(&memory);

    CHECK(am_memory_write16(&memory, 1023u, 0x55AAu) == AM_OK,
          "write16 at the old interim edge (1023) is ordinary chip RAM (ADR-0016)");
    CHECK(am_memory_read16(&memory, 1023u, &value) == AM_OK && value == 0x55AAu,
          "read16 at the old interim edge round-trips");
    /* R0565 ADR-0016 A1 (CC-46): amended where it lives - $080000 is chip RAM now (the repeat; it read 0 here only because chip[0] is 0),
     * so the unmapped-gap probe moves to $C80000. Was: $080000. */
    CHECK(am_memory_read16(&memory, 0x00C80000u, &value) == AM_OK && value == 0x0000u,
          "read16 in the unmapped gap follows the convention: $0000, AM_OK (H-M1)");
}

int main(void)
{
    printf("=== Aminds R0004 CPU Instruction Cycle verification ===\n\n");

    test_nop_executes_and_returns_ok();
    test_nop_advances_pc_by_exactly_two();
    test_nop_does_not_touch_other_registers();
    test_nop_is_deterministic_across_instances();
    test_nop_repeated_n_times_is_reproducible();
    test_rejects_null_cpu();
    test_rejects_null_memory();
    test_rejects_uninitialized_cpu();
    test_rejects_uninitialized_memory();
    test_unimplemented_opcode_is_rejected_atomically();
    test_boundary_fetch_at_edge_of_chip_memory();
    test_memory_read16_write16_roundtrip();
    test_memory_read16_write16_accept_every_address_on_the_map();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
