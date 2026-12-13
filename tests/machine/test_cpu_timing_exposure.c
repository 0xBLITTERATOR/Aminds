/*
 * test_cpu_timing_exposure.c
 *
 * Host-Side Automated Validation for R0326 - CPU Instruction Timing
 * Exposure (ADR-0014). Same tiny, dependency-free [PASS]/[FAIL] style
 * as every other test file in this project.
 *
 * What is under test: am_cpu_t's new execution-state field,
 * last_instruction_timing - the documented cost n(r/w) of the most
 * recent SUCCESSFUL execution, published by the code that completed it
 * (the handler, or centrally inside am_cpu_raise_exception /
 * am_cpu_raise_address_error), classified by `kind` as NONE /
 * UNAVAILABLE / EXACT / MAXIMUM / CONVENTION, and kept structurally
 * fresh by the dispatch row's own publishes_timing gate plus the
 * dispatcher's UNAVAILABLE backstop.
 *
 * TRANSCRIPTION PROVENANCE (Manifest Sec 6.4). Every expected figure
 * below was transcribed HERE, independently, from the M68000 User's
 * Manual Section 8 tables as recorded in R0325's Research record,
 * finding F-10
 * (releases/R0325_Machine_Timing_Master_Clock/docs/research_machine_timing_ground_truth.md),
 * NOT copied from the implementation's own constants - the double-entry
 * defence specs/validation_strategy.md requires. The table and row of
 * each figure is named in its own comment or CHECK message. The two
 * numbered conventions (X-C1 STOP, X-C2/H-8 Address Error) and the
 * MAXIMUM classification of DIVU are the disclosed deviations, each
 * named where it is asserted.
 *
 * WHAT IS DELIBERATELY NOT HERE, and who owns it: any charging, wiring
 * or clock interaction (the bus-wiring Release / ADR-0015 - nothing in
 * R0326 changes the machine's observable execution timeline);
 * interrupt-entry cost, vectors 24-31 (H-6 - repaid at R0451 by
 * ADR-0024 A1; the last test below asserts the entry's publication,
 * since R0353 and EXACT since R0451, and the cost is the machine
 * suites'); the reset SEQUENCE's own
 * cost, Table 8-14 RESET 40(6/0) (ADR-0013 obligation C(i)); Trace
 * (vector 9) and A-line/F-line (10/11 - Table 8-14 has no row for
 * them, so publishing one would fabricate); the ACTUAL access counts
 * (test_cpu_timing_access_count.c owns those, at the link level);
 * every form outside the Sec 5 proof set (the batched campaign - until
 * its batch lands, a form reads UNAVAILABLE, asserted here as the
 * rollout posture, not as an omission).
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0326_CPU_Instruction_Timing_Exposure/specs/validation_strategy.md.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include "memfault.h" /* R0355 (ADR-0016 D8): injected accessor failures */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

/*
 * All four published fields at once - the contract is the whole tuple
 * (kind, n, r, w), never one field of it.
 */
static int timing_is(const am_cpu_t *cpu, uint16_t kind, uint16_t n, uint16_t r, uint16_t w)
{
    return cpu->last_instruction_timing.kind == kind
        && cpu->last_instruction_timing.n == n
        && cpu->last_instruction_timing.r == r
        && cpu->last_instruction_timing.w == w;
}

/*
 * Seeds one opcode word at `address` and points pc at it. Every
 * proof-set stanza below starts from this shape, so the only thing
 * that varies between them is the opcode and the register state the
 * form reads.
 */
static void seed_instruction(am_cpu_t *cpu, am_memory_t *memory,
                             uint32_t address, uint16_t opcode)
{
    am_cpu_init(cpu);
    am_memory_init(memory);
    am_memory_write16(memory, address, opcode);
    cpu->pc = address;
}

/* ---------------------------------------------------------------- */
/* Lifecycle and contract                                            */
/* ---------------------------------------------------------------- */

static void test_timing_struct_has_no_padding(void)
{
    printf("test_timing_struct_has_no_padding\n");

    CHECK(sizeof(am_cpu_instruction_timing_t) == 8u,
          "*** sizeof(am_cpu_instruction_timing_t) is exactly 8 - four uint16_t with no padding "
          "bytes, so the frozen whole-struct memcmp determinism comparisons stay exact");
    CHECK((uint16_t)AM_CPU_TIMING_KIND_NONE == 0u,
          "AM_CPU_TIMING_KIND_NONE is 0, so am_cpu_init's own memset yields \"no successful "
          "execution yet\" for free");
}

static void test_init_publishes_nothing(void)
{
    am_cpu_t cpu = {0};

    printf("test_init_publishes_nothing\n");
    am_cpu_init(&cpu);

    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_NONE, 0u, 0u, 0u),
          "after am_cpu_init the field reads NONE 0(0/0) - no successful execution has happened");
}

static void test_reset_clears_the_field_to_none(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_reset_clears_the_field_to_none\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_NOP);
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u),
          "a NOP first puts real data in the field, so the reset below has something to clear");

    am_memory_write32(&memory, 0x00000000u, 0x00000300u); /* initial ssp */
    am_memory_write32(&memory, 0x00000004u, 0x00000200u); /* initial pc  */
    CHECK(am_cpu_reset(&cpu, &memory) == AM_OK, "am_cpu_reset succeeds");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_NONE, 0u, 0u, 0u),
          "*** am_cpu_reset clears the field back to NONE 0(0/0); the RESET SEQUENCE's own "
          "documented cost - Table 8-14, RESET 40(6/0) - is deliberately NOT published here: "
          "reset-sequence timing is ADR-0013 obligation C(i), owned by ADR-0015");
}

/* ---------------------------------------------------------------- */
/* The proof set (specs/instruction_timing_semantics.md Sec 5)       */
/* ---------------------------------------------------------------- */

static void test_nop_publishes_the_table_8_12_cell(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_nop_publishes_the_table_8_12_cell\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_NOP);

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "NOP executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u),
          "*** NOP publishes EXACT 4(1/0) - Table 8-12, row NOP, Register column");

    /* Executed a second time from its new pc: the field is rewritten,
     * never accumulated. */
    am_memory_write16(&memory, cpu.pc, AM_CPU_OPCODE_NOP);
    /* R0586: was no queue reset here, CC-51 - the test rewrites the word at
     * the pc the prefetch queue already holds (harness contamination, spec
     * section 8, Gate 2 change 20); the queue is emptied test-side. */
    cpu.pq_valid = 0u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "a second NOP executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u),
          "a second NOP publishes 4(1/0) again - the field describes ONE execution, it does not "
          "accumulate");
}

static void test_move_l_dn_ai_publishes_the_table_8_3_cell(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_l_dn_ai_publishes_the_table_8_3_cell\n");
    /* MOVE.L D1,(A0): destination An in bits 11-9, source Dn in bits 2-0. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0xDEADBEEFu;
    cpu.a[0] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.L D1,(A0) executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 1u, 2u),
          "*** MOVE.L Dn,(An) publishes EXACT 12(1/2) - Table 8-3 (Move Long), row Dn, column "
          "(An): the single 32-bit store is TWO documented word write cycles, ADR-0013 3(a)");
}

static void test_move_w_ai_dn_publishes_the_table_8_2_cell(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_ai_dn_publishes_the_table_8_2_cell\n");
    /* MOVE.W (A0),D1: destination Dn in bits 11-9, source An in bits 2-0. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000200u, 0x1234u);
    cpu.a[0] = 0x00000200u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MOVE.W (A0),D1 executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 8u, 2u, 0u),
          "*** MOVE.W (An),Dn publishes EXACT 8(2/0) - Table 8-2 (Move Byte and Word), row (An), "
          "column Dn");
}

static void test_move_w_ai_dn_trapped_publishes_the_address_error_convention(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_w_ai_dn_trapped_publishes_the_address_error_convention\n");
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 3u * 4u, 0x00000280u); /* vector 3: Address Error handler */
    cpu.a[0] = 0x00000201u;                            /* ODD data address: ADR-0011 traps */
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "MOVE.W (An),Dn with an odd An returns AM_OK - ADR-0011's trapped-success contract");
    CHECK(cpu.pc == 0x00000280u, "pc is the Address Error handler's address: the trap really fired");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 50u, 4u, 7u),
          "*** an execution consumed by an Address Error publishes CONVENTION 50(4/7) - Table "
          "8-14, row Address Error - NOT the instruction's own 8(2/0) cell: convention X-C2 "
          "under hypothesis H-8, the entry cost alone, since no source documents the aborted "
          "instruction's pre-fault clocks");
}

static void test_odd_pc_publishes_the_address_error_convention(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_odd_pc_publishes_the_address_error_convention\n");
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000280u); /* vector 3: Address Error handler */
    cpu.pc = 0x00000101u;                              /* ODD instruction-fetch address */
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK,
          "an odd pc returns AM_OK - the Address Error entry itself succeeded");
    CHECK(cpu.pc == 0x00000280u, "pc is the Address Error handler's address");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 50u, 4u, 7u),
          "*** the instruction-FETCH Address Error path publishes the same CONVENTION 50(4/7) - "
          "Table 8-14, row Address Error - through the single publication point inside "
          "am_cpu_raise_address_error, with no wrapper or call-site edit");
}

static void test_bcc_publishes_the_four_table_8_9_cells(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t beq_byte;
    uint16_t beq_word;

    printf("test_bcc_publishes_the_four_table_8_9_cells\n");
    beq_byte = (uint16_t)(AM_CPU_OPCODE_BEQ_MATCH | 0x02u); /* nonzero low byte: byte form */
    beq_word = AM_CPU_OPCODE_BEQ_MATCH;                      /* low byte 0x00: word form   */

    /* Byte displacement, branch TAKEN. */
    seed_instruction(&cpu, &memory, 0x00000100u, beq_byte);
    cpu.sr = AM_CPU_SR_Z;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BEQ.B with Z set executes");
    CHECK(cpu.pc == 0x00000104u, "the byte branch was really taken");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 2u, 0u),
          "*** Bcc byte displacement, branch taken publishes EXACT 10(2/0) - Table 8-9, row Bcc "
          "Byte, column Branch Taken");

    /* Byte displacement, branch NOT taken. */
    seed_instruction(&cpu, &memory, 0x00000100u, beq_byte);
    cpu.sr = 0u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BEQ.B with Z clear executes");
    CHECK(cpu.pc == 0x00000102u, "the byte branch really fell through");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 8u, 1u, 0u),
          "*** Bcc byte displacement, branch NOT taken publishes EXACT 8(1/0) - Table 8-9, row "
          "Bcc Byte, column Branch Not Taken: an outcome only the resolver knows");

    /* Word displacement, branch TAKEN. */
    seed_instruction(&cpu, &memory, 0x00000100u, beq_word);
    am_memory_write16(&memory, 0x00000102u, 0x0004u);
    cpu.sr = AM_CPU_SR_Z;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BEQ.W with Z set executes");
    CHECK(cpu.pc == 0x00000106u, "the word branch was really taken");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 2u, 0u),
          "*** Bcc word displacement, branch taken publishes EXACT 10(2/0) - Table 8-9, row Bcc "
          "Word, column Branch Taken");

    /* Word displacement, branch NOT taken - the one cell that is LARGER
     * than its taken sibling. */
    seed_instruction(&cpu, &memory, 0x00000100u, beq_word);
    am_memory_write16(&memory, 0x00000102u, 0x0004u);
    cpu.sr = 0u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BEQ.W with Z clear executes");
    CHECK(cpu.pc == 0x00000104u, "the word branch really fell through, past the extension word");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 12u, 2u, 0u),
          "*** Bcc word displacement, branch NOT taken publishes EXACT 12(2/0) - Table 8-9, row "
          "Bcc Word, column Branch Not Taken - larger than its own taken cell, which is exactly "
          "why a static per-row number could not describe this family");
}

static void test_bcc_publication_covers_the_whole_family(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t bne_byte;

    printf("test_bcc_publication_covers_the_whole_family\n");
    bne_byte = (uint16_t)(AM_CPU_OPCODE_BNE_MATCH | 0x02u);

    seed_instruction(&cpu, &memory, 0x00000100u, bne_byte);
    cpu.sr = 0u; /* Z clear: BNE's condition is TRUE */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BNE.B with Z clear executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 2u, 0u),
          "*** a second condition, BNE, publishes the same Table 8-9 taken cell 10(2/0) - one "
          "edit in the shared resolver covers all fourteen conditions");

    seed_instruction(&cpu, &memory, 0x00000100u, bne_byte);
    cpu.sr = AM_CPU_SR_Z; /* Z set: BNE's condition is FALSE */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BNE.B with Z set executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 8u, 1u, 0u),
          "BNE not taken publishes the Table 8-9 byte not-taken cell 8(1/0)");
}

static void test_bra_publishes_its_own_row_not_the_resolver_s(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_bra_publishes_its_own_row_not_the_resolver_s\n");
    /* Verified in the source at Gate 3, as Gate 2 Rec4 asked: handle_bra
     * does NOT call resolve_conditional_branch - R0021 deliberately
     * duplicated the computation rather than modify R0020's own frozen
     * handler.
     *
     * R0345 UPDATE (batch B11, the flow-control batch this test's own
     * original comment named as its expiry condition). Until B11, BRA's
     * rows stayed gated 0 and this test asserted UNAVAILABLE. B11
     * attached Table 8-9's own BRA row, so the assertion is now the
     * positive one: BRA publishes through its OWN constant
     * (k_timing_bra), reached from handle_bra's own body, never through
     * the Bcc resolver. The architectural fact this test was written to
     * pin down - that the two paths are separate - is unchanged and is
     * still what is being asserted; only its observable consequence
     * moved from "no data" to "its own data". */
    seed_instruction(&cpu, &memory, 0x00000100u, (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x02u));
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BRA.B executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 2u, 0u),
          "*** BRA.B publishes Table 8-9's own BRA cell 10(2/0) from handle_bra's own body - not "
          "via resolve_conditional_branch, which it has never called");

    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_BRA_MATCH);
    am_memory_write16(&memory, 0x00000102u, 0x0004u);
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BRA.W executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 10u, 2u, 0u),
          "BRA.W publishes the same 10(2/0): Table 8-9 prints one cell for both displacement "
          "forms, and BRA - unlike Bcc - has no not-taken case at all");
}

static void test_lsl_w_dn_publishes_the_table_8_7_formula(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;
    uint16_t q;
    uint16_t count_field;
    char message[256];

    printf("test_lsl_w_dn_publishes_the_table_8_7_formula\n");
    /* Table 8-7, Shift/Rotate, Byte-Word size, Register column:
     * 6+2n(1/0), n the shift count. The immediate count field encodes
     * 8 as 0, so q runs 1..8 over field values 1..7 and 0. */
    for (q = 1u; q <= 8u; q++) {
        count_field = (uint16_t)(q & 0x07u);
        opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_MATCH | (uint16_t)(count_field << 9) | 1u);
        seed_instruction(&cpu, &memory, 0x00000100u, opcode);
        cpu.d[1] = 0x00000001u;

        am_cpu_execute_instruction(&cpu, &memory);
        snprintf(message, sizeof(message),
                 "LSL.W #%u,D1 publishes EXACT %u(1/0) - Table 8-7's own 6+2n formula evaluated "
                 "with the handler's own shift count", (unsigned)q, (unsigned)(6u + 2u * q));
        CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, (uint16_t)(6u + 2u * q), 1u, 0u),
              message);
    }
}

static void test_divu_non_zero_divisor_publishes_the_tabulated_maximum(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_divu_non_zero_divisor_publishes_the_tabulated_maximum\n");
    /* DIVU.W D1,D0: destination Dn in bits 11-9, source Dn in bits 2-0. */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_MATCH | (0u << 9) | 1u);

    /* Outcome 1: a normal division. */
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000064u; /* 100 */
    cpu.d[1] = 0x00000005u; /* 5   */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W D1,D0 divides 100 by 5");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 140u, 1u, 0u),
          "*** DIVU's successful division publishes MAXIMUM 140(1/0) - Table 8-4, row DIVU, "
          "column op <ea>,Dn, the STARRED cell (\"maximum basic value\", the source's own \"less "
          "than 10% difference between best- and worst-case\"); charging the maximum is "
          "ADR-0013 3(c)'s recorded convention, and the Dn source form adds 0 effective-address "
          "time");

    /* Outcome 2: quotient overflow - V set, no trap, still AM_OK, and
     * still the same single starred Table 8-4 cell (Gate 2 R2). */
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00100000u;
    cpu.d[1] = 0x00000001u; /* quotient 0x100000 does not fit in 16 bits */
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W D1,D0 overflows");
    CHECK((cpu.sr & AM_CPU_SR_V) != 0u, "the overflow outcome really happened - V is set");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_MAXIMUM, 140u, 1u, 0u),
          "*** DIVU's overflow-with-V-set outcome publishes the same MAXIMUM 140(1/0): Table 8-4 "
          "prints ONE cell for the division, and inventing a smaller figure for the early-out "
          "would fabricate");
}

static void test_divu_zero_divisor_publishes_the_divide_by_zero_entry(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_divu_zero_divisor_publishes_the_divide_by_zero_entry\n");
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_MATCH | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 5u * 4u, 0x00000280u); /* vector 5: Zero Divide handler */
    cpu.d[0] = 0x00000064u;
    cpu.d[1] = 0x00000000u; /* divisor 0 */
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "DIVU.W with a zero divisor traps");
    CHECK(cpu.pc == 0x00000280u, "pc is the Zero Divide handler's address");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 38u, 4u, 3u),
          "*** the zero-divisor outcome publishes EXACT 38(4/3) - Table 8-14, row Divide by "
          "Zero, published centrally by am_cpu_raise_exception; the printed cell's own \"+\" "
          "word-effective-address term is 0 for this Dn-source form");
}

static void test_stop_in_supervisor_mode_publishes_convention_x_c1(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_stop_in_supervisor_mode_publishes_convention_x_c1\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_STOP_MATCH);
    am_memory_write16(&memory, 0x00000102u, 0x2700u); /* STOP's own immediate sr word */
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "STOP #$2700 executes in supervisor mode");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 0u, 0u),
          "*** STOP publishes EXACT 4(0/0) - X-C1 DISCHARGED (R0425, ADR-0035). The prefetch "
          "model IS the fetch-ahead X-C1 recorded as missing: STOP's opcode comes from the "
          "lookahead and its immediate from the overlay-aware no-bus prefetch read, both "
          "charged to predecessors, and STOP prefetches nothing (it halts) - so it matches the "
          "printed Table 8-12 cell 4(0/0) exactly, and the 8(2/0) convention is retired");
}

static void test_stop_in_user_mode_publishes_the_privilege_violation_entry(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_stop_in_user_mode_publishes_the_privilege_violation_entry\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_STOP_MATCH);
    am_memory_write32(&memory, 8u * 4u, 0x00000280u); /* vector 8: Privilege Violation handler */
    cpu.sr = 0u;            /* user mode */
    cpu.ssp = 0x00000300u;  /* the frame always targets ssp explicitly */

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "STOP in user mode returns AM_OK");
    CHECK(cpu.pc == 0x00000280u, "pc is the Privilege Violation handler's address");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 34u, 4u, 3u),
          "*** STOP's privileged rejection publishes EXACT 34(4/3) - Table 8-14, row Privilege "
          "Violation - not STOP's own cell: one form, two outcomes, two different documented "
          "costs");
}

static void test_trap_publishes_the_table_8_14_entry(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_trap_publishes_the_table_8_14_entry\n");

    seed_instruction(&cpu, &memory, 0x00000100u, (uint16_t)(AM_CPU_OPCODE_TRAP_MATCH | 0u));
    am_memory_write32(&memory, 32u * 4u, 0x00000280u); /* vector 32 */
    cpu.ssp = 0x00000300u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TRAP #0 executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 34u, 4u, 3u),
          "*** TRAP #0 publishes EXACT 34(4/3) - Table 8-14, row TRAP Instruction - with no edit "
          "to handle_trap at all: its only outcome is an entry, so the central publication "
          "covers it and the row needs only its gate");

    seed_instruction(&cpu, &memory, 0x00000100u, (uint16_t)(AM_CPU_OPCODE_TRAP_MATCH | 15u));
    am_memory_write32(&memory, 47u * 4u, 0x00000290u); /* vector 47 */
    cpu.ssp = 0x00000300u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "TRAP #15 executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 34u, 4u, 3u),
          "TRAP #15 publishes the same 34(4/3): both ends of the 32-47 vector range map to the "
          "one TRAP Instruction row");
}

static void test_add_w_ai_dn_publishes_base_plus_effective_address(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_add_w_ai_dn_publishes_base_plus_effective_address\n");
    /* ADD.W (A0),D1: destination Dn in bits 11-9, source An in bits 2-0. */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADD_W_AI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000200u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0x00000002u;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ADD.W (A0),D1 executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 8u, 2u, 0u),
          "*** ADD.W (An),Dn publishes EXACT 8(2/0) - the \"+\" composition: Table 8-4, row "
          "ADD/ADDA, size Byte-Word, column op <ea>,Dn is 4(1/0)+, and Table 8-1 (Effective "
          "Address Calculation Times), row (An), column Byte-Word is 4(1/0); neither printed "
          "cell is stored pre-added, the sum is formed at publication");
}

/* ---------------------------------------------------------------- */
/* Freshness and the rollout posture                                 */
/* ---------------------------------------------------------------- */

static void test_the_rollout_posture_has_ended(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_the_rollout_posture_has_ended\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_NOP);
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "a proof-set NOP executes first");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u),
          "the field holds real data, 4(1/0), before the un-attached form runs");

    /* R0351 REWRITE - this test's premise has expired, deliberately.
     *
     * From R0326 to R0350 this file always kept one deliberately
     * un-attached opcode as a worked example that the row gate really
     * masks missing data: MOVE.L (An),Dn, then CLR.W, TST.W,
     * ASL.W (An), CMPM.W and finally MULU.W (A0). R0351 attached Table
     * 8-4's starred residue, and with it the LAST gated-0 row in the
     * dispatch table - 1164 of 1164 now publish. There is no seventh
     * placeholder to move to, because there is nothing left un-attached.
     *
     * The masking mechanism itself is unchanged and still enforced: the
     * dispatcher still backstops any row whose publishes_timing is 0.
     * What has ended is the rollout POSTURE - the campaign-long state in
     * which some decoded forms honestly had no data. So the assertion is
     * inverted rather than retargeted: the form that was un-attached
     * longest now publishes its own real figure. */
    am_memory_write16(&memory, cpu.pc, (uint16_t)(AM_CPU_OPCODE_MULU_W_AI_MATCH | 0u));
    /* R0586: was no queue reset here, CC-51 - the test rewrites the word at
     * the pc the prefetch queue already holds (harness contamination, spec
     * section 8, Gate 2 change 20); the queue is emptied test-side. */
    cpu.pq_valid = 0u;
    cpu.a[0] = 0x00000200u;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (A0),D0 executes");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 42u, 2u, 0u),
          "*** the campaign's last placeholder now publishes EXACT 42(2/0) - Table 8-4's own "
          "documented MULU formula 38+2n evaluated at n=0 for a zero source, composed with "
          "Table 8-1's (An) word EA time. No dispatch row reads UNAVAILABLE any more");
}

static void test_a_trapped_form_publishes_the_entry_it_reaches(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_a_trapped_form_publishes_the_entry_it_reaches\n");
    /* R0351 REWRITE, the companion to the test above. This assertion
     * used to be that a gated-0 row's centrally-published exception
     * entry stays MASKED. With no gated-0 row left anywhere, the
     * mechanism can no longer be exercised that way - so the assertion
     * becomes its positive form: an execution consumed by an Address
     * Error publishes the ENTRY's cost, not the instruction's.
     *
     * That is X-C2's own convention (R0326) and it is the fact worth
     * protecting long after the rollout ended: the cost of a trapped
     * execution belongs to the entry sequence, and every handler in
     * this codebase leaves its own publish off the trapped path for
     * exactly that reason. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MULU_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 3u * 4u, 0x00000280u);
    cpu.a[0] = 0x00000201u;
    cpu.ssp = 0x00000300u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "the trapped form returns AM_OK");
    CHECK(cpu.pc == 0x00000280u, "the Address Error entry really happened");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_CONVENTION, 50u, 4u, 7u),
          "*** an execution consumed by an Address Error publishes the ENTRY's own cost, "
          "CONVENTION 50(4/7) - convention X-C2, not the instruction's own figure: the "
          "instruction never completed, and every handler leaves its publish off the trapped "
          "path so the central publisher's value is the one that stands");
}

/* ---------------------------------------------------------------- */
/* Failure paths: the field is bit-for-bit untouched                 */
/*
 * R0402 - test_an_undecoded_opcode_leaves_the_cpu_untouched IS DELETED,
 * not repaired, and R0387 wrote the instruction to delete it.
 *
 * It derived its sentinel by asking the dispatcher for a rejection, and
 * carried this assertion for the day none existed: "when this check one
 * day FAILS because the 68000 model decodes all 65,536 opcodes, this
 * test has outlived its subject and should be deleted, not repaired."
 * ADR-0021 is that day - am_cpu_execute_instruction is now total over
 * the opcode space, so the derivation finds nothing.
 *
 * Nothing is lost, and Gate 2 verified that rather than taking it on
 * trust. Two of its four assertions WERE the premise. The other two
 * asserted ADR-0014 Decision 3's invariant - the CPU untouched on a
 * failure path, and the timing field still describing the last success
 * - and the test immediately below asserts exactly that invariant
 * through an injected memory failure, a failure path that survives.
 */
static void test_a_failing_memory_access_leaves_the_cpu_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_a_failing_memory_access_leaves_the_cpu_untouched\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_NOP);
    am_cpu_execute_instruction(&cpu, &memory);

    /* MOVE.W (A0),D1 with the operand read injected to fail (R0355,
     * ADR-0016 D8 - the range check is retired): an EVEN address, so
     * no trap - a genuine mid-instruction Memory failure. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH | (1u << 9) | 0u);
    am_memory_write16(&memory, cpu.pc, opcode);
    /* R0586: was no queue reset here, CC-51 - the test rewrites the word at
     * the pc the prefetch queue already holds (harness contamination, spec
     * section 8, Gate 2 change 20); the queue is emptied test-side. */
    cpu.pq_valid = 0u;
    cpu.a[0] = 0x00000400u;
    memfault_fail_address(0x00000400u);
    before = cpu;
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_INVALID_ARGUMENT,
          "an injected operand-read failure (R0355) returns AM_ERROR_INVALID_ARGUMENT");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "*** the whole am_cpu_t is byte-for-byte unchanged after a mid-instruction Memory "
          "failure - the publication sits after the handler's last fallible operation, so a "
          "half-executed instruction publishes nothing");
    memfault_reset();
}

static void test_an_uninitialized_cpu_leaves_the_field_untouched(void)
{
    am_cpu_t cpu = {0};
    am_cpu_t before;
    am_memory_t memory = {0};

    printf("test_an_uninitialized_cpu_leaves_the_field_untouched\n");
    am_memory_init(&memory);
    am_memory_write16(&memory, 0x00000100u, AM_CPU_OPCODE_NOP);
    cpu.pc = 0x00000100u; /* deliberately NOT am_cpu_init'ed */
    before = cpu;

    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_ERROR_NOT_INITIALIZED,
          "an uninitialized CPU is rejected with AM_ERROR_NOT_INITIALIZED");
    CHECK(r0565_cpu_cmp(&before, &cpu) == 0,
          "the whole am_cpu_t, the timing field included, is byte-for-byte unchanged");
}

/* ---------------------------------------------------------------- */
/* Determinism and primitive isolation                               */
/* ---------------------------------------------------------------- */

static void test_publication_is_deterministic(void)
{
    am_cpu_t cpu_a = {0};
    am_cpu_t cpu_b = {0};
    am_memory_t mem_a = {0};
    am_memory_t mem_b = {0};
    int identical = 1;
    int i;
    /* A mixed sequence: a proof-set form, an un-attached form, a
     * proof-set form with a different kind, and one failing execution.
     * MULU.W (A0),D0 - R0351 UPDATE: this sequence used to need an
     * UN-ATTACHED form, and no such form exists any more (1164 of 1164
     * dispatch rows publish). The opcode stays because determinism is
     * what this test asserts and a mixed sequence still exercises it;
     * only the reason for choosing this particular member has expired. This particular test's own outcome does
     * not depend on which un-attached form is used (only that one is),
     * so this swap does not change PASS/FAIL - it is corrected purely
     * so the comment and opcode stay factually accurate. */
    static const uint16_t k_sequence[] = {
        AM_CPU_OPCODE_NOP,
        (uint16_t)(AM_CPU_OPCODE_MULU_W_AI_MATCH | 0u),
        AM_CPU_OPCODE_NOP,
        0xA000u,
        AM_CPU_OPCODE_NOP
    };

    printf("test_publication_is_deterministic\n");
    am_cpu_init(&cpu_a);
    am_cpu_init(&cpu_b);
    am_memory_init(&mem_a);
    am_memory_init(&mem_b);
    cpu_a.pc = 0x00000100u;
    cpu_b.pc = 0x00000100u;

    for (i = 0; i < (int)(sizeof(k_sequence) / sizeof(k_sequence[0])); i++) {
        am_memory_write16(&mem_a, cpu_a.pc, k_sequence[i]);
        am_memory_write16(&mem_b, cpu_b.pc, k_sequence[i]);
        if (am_cpu_execute_instruction(&cpu_a, &mem_a)
            != am_cpu_execute_instruction(&cpu_b, &mem_b)) {
            identical = 0;
        }
        if (memcmp(&cpu_a, &cpu_b, sizeof(cpu_a)) != 0) {
            identical = 0;
        }
        if (memcmp(&mem_a, &mem_b, sizeof(mem_a)) != 0) {
            identical = 0;
        }
        if (k_sequence[i] == 0xA000u) {
            cpu_a.pc += 2u; /* the rejected opcode does not advance pc; step past it by hand */
            cpu_b.pc += 2u;
        }
    }

    CHECK(identical,
          "*** two CPUs AND their memories, driven through an identical mixed sequence - "
          "published forms, an UNAVAILABLE form and a failing execution - stay byte-for-byte "
          "identical at every step, returning identical statuses: publication is a pure "
          "function of the same inputs");
}

/*
 * REVISED AT R0353, and the revision is recorded rather than silently
 * applied (the same discipline R0345 and R0352 applied to their own
 * frozen-suite revisions).
 *
 * This test was written at R0326 as
 * test_the_interrupt_primitive_publishes_nothing, and it asserted the
 * ABSENCE of a publication: vectors 24-31 were deliberately unmapped
 * "until H-6, the autovectored interrupt-acknowledge duration and
 * E-clock phase, is resolved at the bus-wiring Release". R0353 IS that
 * Release, and ADR-0015 Decision 10 resolved the question the opposite
 * way from what R0326 anticipated: H-6 stays OPEN - the E-clock model
 * is deferred to the milestone that must build one for the CIAs anyway
 * - and the entry publishes Table 8-14's printed Interrupt row as a
 * NUMBERED CONVENTION, X-C7, with the four-clock-acknowledge footnote
 * disclosed through kind == CONVENTION rather than silently corrected.
 *
 * The test is REWRITTEN rather than deleted, under a name that says
 * what it now asserts: the fact it fixed - that this primitive's
 * publication behaviour is deliberate and asserted, never incidental -
 * survives in its new form. R0326's own zero-diff-on-am_cpu.h posture
 * ended with R0352; this is the first Release to change the primitive.
 *
 * REVISED AGAIN AT R0451, recorded the same way (ADR-0024 Amendment A1,
 * ratified by Francesco 2026-09-11; A1.2.6 names this check among the
 * fourteen). The entry now PERFORMS the interrupt acknowledge, as one
 * E-synchronized CPU-space word cycle at its start, so the printed
 * cell's footnote - "the interrupt acknowledge cycle is assumed to take
 * four clock periods" - is no longer a condition this machine fails to
 * satisfy: the acknowledge's real length composes on top of the cell,
 * as a CIA access's E wait composes on top of an instruction's (ADR-0024
 * D4). X-C7 is DISCHARGED and H-6 repaid, and the same cell, 44(5/3),
 * is published EXACT (A1.2.3; R0425's X-C1 -> EXACT is the precedent).
 * The test was named ..._publishes_convention_x_c7 until R0451; it is
 * renamed for what it now asserts, and its fixed fact - a taken entry
 * publishes the Interrupt cell, a not-taken request nothing - is
 * unchanged. At this bench posture (no bus attached) the acknowledge is
 * a no-op, like every accessor, so the publication is all there is to
 * observe here; the timed behaviour is test_iack_esync.c's.
 */
static void test_the_interrupt_primitive_publishes_the_interrupt_cell_exact(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    int taken = 0;

    printf("test_the_interrupt_primitive_publishes_the_interrupt_cell_exact\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_NOP);
    am_cpu_execute_instruction(&cpu, &memory);
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u),
          "the field holds the NOP's own 4(1/0) before the interrupt is presented");

    /* A NOT-taken request still publishes nothing at all: the field is
     * as untouched as cpu and memory are. */
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 0u, &taken) == AM_OK
          && taken == 0,
          "a level 0 request is declined - the valid idle encoding");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 4u, 1u, 0u),
          "a NOT-taken request publishes NOTHING - the field still reads the NOP's 4(1/0), "
          "exactly as cpu and memory are left completely untouched");

    am_memory_write32(&memory, 31u * 4u, 0x00000280u); /* level 7 -> vector 31 */
    cpu.ssp = 0x00000300u;
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 7u, &taken) == AM_OK,
          "a level 7 interrupt request is accepted");
    CHECK(taken == 1, "the interrupt was really taken - entry completed");
    CHECK(timing_is(&cpu, (uint16_t)AM_CPU_TIMING_KIND_EXACT, 44u, 5u, 3u),
          "*** the taken interrupt publishes Table 8-14's Interrupt row 44(5/3) AS PRINTED, "
          "kind EXACT - R0451 (ADR-0024 A1.2.3): X-C7 (R0353, ADR-0015 Decision 10) is "
          "DISCHARGED, because the entry now performs the autovectored, E-synchronized "
          "acknowledge the footnote's \"four clock periods\" assumed away, and its excess "
          "composes on top of the cell; H-6 is repaid");
    CHECK(cpu.stopped == 0,
          "and the entry cleared the stopped state - already clear here, since this CPU was "
          "running: the exit from STOP is the entry primitive's, never the caller's");
}

int main(void)
{
    printf("=== Aminds R0326 CPU Instruction Timing Exposure verification ===\n\n");

    test_timing_struct_has_no_padding();
    test_init_publishes_nothing();
    test_reset_clears_the_field_to_none();

    test_nop_publishes_the_table_8_12_cell();
    test_move_l_dn_ai_publishes_the_table_8_3_cell();
    test_move_w_ai_dn_publishes_the_table_8_2_cell();
    test_move_w_ai_dn_trapped_publishes_the_address_error_convention();
    test_odd_pc_publishes_the_address_error_convention();
    test_bcc_publishes_the_four_table_8_9_cells();
    test_bcc_publication_covers_the_whole_family();
    test_bra_publishes_its_own_row_not_the_resolver_s();
    test_lsl_w_dn_publishes_the_table_8_7_formula();
    test_divu_non_zero_divisor_publishes_the_tabulated_maximum();
    test_divu_zero_divisor_publishes_the_divide_by_zero_entry();
    test_stop_in_supervisor_mode_publishes_convention_x_c1();
    test_stop_in_user_mode_publishes_the_privilege_violation_entry();
    test_trap_publishes_the_table_8_14_entry();
    test_add_w_ai_dn_publishes_base_plus_effective_address();

    test_the_rollout_posture_has_ended();
    test_a_trapped_form_publishes_the_entry_it_reaches();

    test_a_failing_memory_access_leaves_the_cpu_untouched();
    test_an_uninitialized_cpu_leaves_the_field_untouched();

    test_publication_is_deterministic();
    test_the_interrupt_primitive_publishes_the_interrupt_cell_exact();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
