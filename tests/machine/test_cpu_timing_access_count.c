/*
 * test_cpu_timing_access_count.c
 *
 * Host-Side Automated Validation for R0326 - CPU Instruction Timing
 * Exposure (ADR-0014): the ACTUAL-versus-DOCUMENTED cross-check.
 *
 * R0327 note (data-rollout batch B1): test_match_rows_b1 extends this
 * same file and this same --wrap instrument with a representative
 * sample of the 76 MOVE.B/W/L and MOVEA.W/L forms B1 attached - one per
 * addressing-mode family - rather than opening a second linked
 * executable that would duplicate the __wrap_ boilerplate above for no
 * architectural reason. The mechanism, the counting rule, and the
 * MATCH-row idiom are all unchanged from R0326's own.
 *
 * R0328 note (data-rollout batch B2): test_match_rows_b2 extends the
 * same file the same way for the 77 ADD.B/W/L and ADDA.W/L forms B2
 * attached, including direct measurement of the two cases Table 8-4's
 * ** footnote (register-direct/immediate bumps the Long-size base from
 * 6 to 8 clocks) bears on - Dn,Dn and #imm,Dn at every size.
 *
 * R0329 note (data-rollout batch B3): test_match_rows_b3 extends the
 * same file the same way for the 78 SUB.B/W/L and SUBA.W/L forms B3
 * attached.
 *
 * R0330 note (data-rollout batch B4): test_match_rows_b4 extends the
 * same file the same way for the 106 AND.B/W/L and OR.B/W/L forms B4
 * attached.
 *
 * R0331 note (data-rollout batch B5): test_match_rows_b5 extends the
 * same file for ALL 24 EOR.B/W/L forms - not a sample, because this
 * batch's own Gate 0 working hypothesis (the *** footnote's own
 * meaning) needed the strongest available confirmation, not a
 * representative one.
 *
 * R0332 note (data-rollout batch B6): test_match_rows_b6 extends the
 * same file with a representative sample of the 57 CMP.B/W/L and
 * CMPA.W/L forms B6 attached, covering every addressing mode at least
 * once for both mnemonics plus every register-direct self case at
 * every applicable size - Table 8-4's own CMP/CMPA row carries no **
 * bump marker at all on its Long line (unlike ADD/SUB/AND/OR), a claim
 * confirmed directly against real bus behaviour here after first being
 * confirmed by code inspection at Gate 0.
 *
 * R0333 note (data-rollout batch B7, first slice): test_match_rows_b7
 * extends the same file with a representative sample of the 48
 * ADDI.B/W/L and SUBI.B/W/L forms B7 attached - the first batch
 * outside Table 8-4, attaching Table 8-5's own ADDI/SUBI rows. Table
 * 8-5's "op #,Dn" column is a standalone value at every size (no "+"),
 * unlike Table 8-4's own composable "op<ea>,Dn" columns.
 *
 * R0334 note (data-rollout batch B7, second slice): test_match_rows_b7b
 * extends the same file with a representative sample of the 72
 * ANDI.B/W/L, EORI.B/W/L, and ORI.B/W/L forms this slice attached,
 * including the one genuine numeric difference found (ANDI's own Long
 * op #,Dn is 14(3/0) where EORI/ORI share 16(3/0)) measured directly.
 *
 * R0335 note (data-rollout batch B7, third slice): test_match_rows_b7c
 * extends the same file with a representative sample of the 24
 * CMPI.B/W/L forms this slice attached, confirming CMPI's own
 * read-only "op #,M" column (w=0 throughout) against real bus
 * behaviour.
 *
 * R0336 note (data-rollout batch B7, fourth slice): test_match_rows_b7d
 * extends the same file with the single MOVEQ form this slice attached
 * - Table 8-5's own smallest row, no addressing-mode surface at all.
 *
 * R0337 note (data-rollout batch B7, fifth and final slice):
 * test_match_rows_b7e extends the same file with a representative
 * sample of the 52 ADDQ.B/W/L and SUBQ.B/W/L forms this slice
 * attached (closing Table 8-5 entirely), including all four op #,An
 * forms exhaustively - the batch's own crux, where ADDQ.W An and
 * SUBQ.W An genuinely diverge (4(1/0) vs 8(1/0)) despite structurally
 * identical handler bodies.
 *
 * R0338 note (data-rollout batch B8, first slice): test_match_rows_b8
 * extends the same file with a representative sample of the 96
 * CLR.B/W/L, NEG.B/W/L, NEGX.B/W/L, and NOT.B/W/L forms this slice
 * attached - the first batch to leave Table 8-5 behind, attaching
 * Table 8-6's own identical-shaped rows.
 *
 * R0339 note (data-rollout batch B8, second slice): test_match_rows_b8b
 * extends the same file with ALL 8 NBCD forms - exhaustive, not a
 * sample, given the small scope (Byte-only, one size).
 *
 * R0340 note (data-rollout batch B8, third slice): test_match_rows_b8c
 * extends the same file with TAS's own Register form (matches exactly),
 * and test_tas_indivisible_lock_exception_list adds a NEW exception-list
 * entry, X-P7, extending R0326's own Class P framework with a
 * newly-registered disclosed simplification (S-2): TAS's own 7 memory
 * forms are each genuinely one read short of their own documented cell,
 * not because of S-1's fetch-ahead, but because this model's plain
 * read-then-write TAS handler does not reproduce the MC68000's own
 * indivisible (locked) read-modify-write bus cycle for TAS - see
 * expect_tas_lock_difference and this batch's own
 * specs/instruction_timing_tas_semantics.md.
 *
 * R0341 note (data-rollout batch B8, fourth slice): test_match_rows_b8d
 * extends the same file with ALL 30 reachable Scc forms (16 conditions
 * x 2 outcomes, less ST/SF's own unreachable third case) - exhaustive,
 * confirming the outcome-dependent Register-column value matches
 * exactly at every form, since resolve_scc performs zero memory access
 * regardless of outcome (no divergence, no exception-list entry
 * needed). Scc's own Memory column has no dispatch row at all in this
 * codebase - a pre-existing CPU-implementation gap, out of scope - see
 * this batch's own specs/instruction_timing_scc_semantics.md.
 *
 * The other R0326 suite (test_cpu_timing_exposure.c) asserts that the
 * CPU publishes the right documented cell. This one asks the harder,
 * independent question the Gate 2 record required: does the handler
 * actually perform the bus cycles the M68000 User's Manual says it
 * does? Section 8 thereby becomes a check on every handler's Memory
 * access discipline, not just a table of numbers the CPU repeats.
 *
 * MECHANISM (specs/instruction_timing_semantics.md Sec 7). This test
 * executable - and only this one - is linked with GNU linker symbol
 * interposition (-Wl,--wrap=) on all six am_memory_* accessors. The
 * __wrap_ functions below count WORD-EQUIVALENT bus cycles - read8,
 * read16, write8 and write16 as one each, read32 and write32 as TWO
 * (ADR-0013 Decision 3(a): the timed unit is the 16-bit word transfer,
 * so a 32-bit access is two separately granted bus cycles) - and then
 * delegate to the __real_ implementation, returning its result
 * unchanged. No machine source file and no call site is touched, and
 * the machine objects linked here are byte-identical to those in every
 * other binary: the instrument is structurally incapable of becoming
 * part of the machine model (Manifest Sec 15.7).
 *
 * TRANSCRIPTION PROVENANCE (Manifest Sec 6.4). The documented figures
 * are not restated here: each stanza compares the counted values
 * against the values the CPU itself published, which
 * test_cpu_timing_exposure.c independently checks against the M68000
 * User's Manual Section 8 tables transcribed in R0325's Research
 * record, finding F-10. The EXPECTED ACTUALS for the exception-list
 * forms were re-traced at test-authoring time from the handler code
 * itself (the dispatcher's opcode fetch, each handler's own accesses,
 * and the exception primitives' vector read plus frame writes), and
 * they agree cell-for-cell with the recorded table in
 * specs/instruction_timing_semantics.md Sec 8.4 - the disagreement
 * that specification requires to be reported as a defect did not
 * arise.
 *
 * WHY THE DIFFERENCES EXIST, in one line: the 68000 fetches ahead
 * (Section 8's totals "include instruction fetch", Table 8-14 counts
 * "the fetch of the first instruction of the handler routine"), and
 * this model deliberately does not reproduce that fetch-ahead -
 * disclosed simplification S-1. Every difference below is therefore a
 * MISSING READ, never an extra access, and each one carries its
 * exception-list identifier.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0326_CPU_Instruction_Timing_Exposure/specs/validation_strategy.md.
 */
#include "aminds/am_cpu.h"
#include "aminds/am_memory.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

/* ---------------------------------------------------------------- */
/* The instrument: word-equivalent counting at the am_memory_*       */
/* boundary, via GNU ld --wrap. Test-local; nothing in the machine   */
/* model knows it exists.                                            */
/* ---------------------------------------------------------------- */

static unsigned g_reads;
static unsigned g_writes;

am_status_t __real_am_memory_read32(const am_memory_t *memory, uint32_t address, uint32_t *out_value);
am_status_t __real_am_memory_write32(am_memory_t *memory, uint32_t address, uint32_t value);
am_status_t __real_am_memory_read16(const am_memory_t *memory, uint32_t address, uint16_t *out_value);
am_status_t __real_am_memory_write16(am_memory_t *memory, uint32_t address, uint16_t value);
am_status_t __real_am_memory_read8(const am_memory_t *memory, uint32_t address, uint8_t *out_value);
am_status_t __real_am_memory_write8(am_memory_t *memory, uint32_t address, uint8_t value);

am_status_t __wrap_am_memory_read32(const am_memory_t *memory, uint32_t address, uint32_t *out_value);
am_status_t __wrap_am_memory_write32(am_memory_t *memory, uint32_t address, uint32_t value);
am_status_t __wrap_am_memory_read16(const am_memory_t *memory, uint32_t address, uint16_t *out_value);
am_status_t __wrap_am_memory_write16(am_memory_t *memory, uint32_t address, uint16_t value);
am_status_t __wrap_am_memory_read8(const am_memory_t *memory, uint32_t address, uint8_t *out_value);
am_status_t __wrap_am_memory_write8(am_memory_t *memory, uint32_t address, uint8_t value);

am_status_t __wrap_am_memory_read32(const am_memory_t *memory, uint32_t address, uint32_t *out_value)
{
    g_reads += 2u; /* ADR-0013 3(a): a 32-bit access is two word bus cycles */
    return __real_am_memory_read32(memory, address, out_value);
}

am_status_t __wrap_am_memory_write32(am_memory_t *memory, uint32_t address, uint32_t value)
{
    g_writes += 2u;
    return __real_am_memory_write32(memory, address, value);
}

am_status_t __wrap_am_memory_read16(const am_memory_t *memory, uint32_t address, uint16_t *out_value)
{
    g_reads += 1u;
    return __real_am_memory_read16(memory, address, out_value);
}

am_status_t __wrap_am_memory_write16(am_memory_t *memory, uint32_t address, uint16_t value)
{
    g_writes += 1u;
    return __real_am_memory_write16(memory, address, value);
}

am_status_t __wrap_am_memory_read8(const am_memory_t *memory, uint32_t address, uint8_t *out_value)
{
    g_reads += 1u; /* a byte access occupies a full bus cycle */
    return __real_am_memory_read8(memory, address, out_value);
}

am_status_t __wrap_am_memory_write8(am_memory_t *memory, uint32_t address, uint8_t value)
{
    g_writes += 1u;
    return __real_am_memory_write8(memory, address, value);
}

static void counters_reset(void)
{
    g_reads = 0u;
    g_writes = 0u;
}

/*
 * Seeds one opcode word and points pc at it, then zeroes the counters -
 * so the seeding writes (which go through the wrapped accessors too)
 * are never mistaken for the instruction's own bus cycles.
 */
static void seed_instruction(am_cpu_t *cpu, am_memory_t *memory,
                             uint32_t address, uint16_t opcode)
{
    am_cpu_init(cpu);
    am_memory_init(memory);
    am_memory_write16(memory, address, opcode);
    cpu->pc = address;
}

/*
 * A MATCH row: the handler performed exactly the word bus cycles the
 * CPU published. Compares against the published values rather than a
 * second copy of the table, so the two suites cannot agree by both
 * repeating one transcription error.
 */
static void expect_match(const char *form, const am_cpu_t *cpu)
{
    char message[256];

    snprintf(message, sizeof(message),
             "%s: actual (%u/%u) equals the published documented (%u/%u)",
             form, g_reads, g_writes,
             (unsigned)cpu->last_instruction_timing.r,
             (unsigned)cpu->last_instruction_timing.w);
    CHECK(g_reads == cpu->last_instruction_timing.r
          && g_writes == cpu->last_instruction_timing.w, message);
}

/*
 * An EXCEPTION-LIST row: the actual stream differs from the documented
 * counts, by exactly the recorded amount and in exactly the recorded
 * direction. Both halves are asserted, so the list is enforced rather
 * than narrated.
 */
static void expect_recorded_difference(const char *form, const char *entry_id,
                                       const am_cpu_t *cpu,
                                       unsigned expected_reads, unsigned expected_writes,
                                       unsigned recorded_missing_reads)
{
    char message[320];

    snprintf(message, sizeof(message),
             "%s: actual (%u/%u) is the expected-actual recorded for %s - %u fewer read cycle(s) "
             "than the documented (%u/%u), the fetch-ahead S-1 does not model, writes identical",
             form, g_reads, g_writes, entry_id, recorded_missing_reads,
             (unsigned)cpu->last_instruction_timing.r,
             (unsigned)cpu->last_instruction_timing.w);
    CHECK(g_reads == expected_reads
          && g_writes == expected_writes
          && (unsigned)cpu->last_instruction_timing.r == g_reads + recorded_missing_reads
          && (unsigned)cpu->last_instruction_timing.w == g_writes, message);
}

/*
 * The S-2 sibling of expect_recorded_difference (R0340/B8 slice 3):
 * the actual stream is short by exactly the recorded amount, but the
 * cause is NOT the fetch-ahead S-1 already covers - it is TAS's own
 * indivisible (locked) read-modify-write bus cycle, which this model's
 * plain read-then-write handler does not reproduce. Same enforcement
 * shape as expect_recorded_difference, distinct wording so the two
 * simplifications are never conflated in a failure message.
 */
static void expect_tas_lock_difference(const char *form, const char *entry_id,
                                       const am_cpu_t *cpu,
                                       unsigned expected_reads, unsigned expected_writes,
                                       unsigned recorded_missing_reads)
{
    char message[320];

    snprintf(message, sizeof(message),
             "%s: actual (%u/%u) is the expected-actual recorded for %s - %u fewer read cycle(s) "
             "than the documented (%u/%u), TAS's own indivisible locked bus cycle (S-2) this model "
             "does not reproduce, writes identical",
             form, g_reads, g_writes, entry_id, recorded_missing_reads,
             (unsigned)cpu->last_instruction_timing.r,
             (unsigned)cpu->last_instruction_timing.w);
    CHECK(g_reads == expected_reads
          && g_writes == expected_writes
          && (unsigned)cpu->last_instruction_timing.r == g_reads + recorded_missing_reads
          && (unsigned)cpu->last_instruction_timing.w == g_writes, message);
}

/* ---------------------------------------------------------------- */
/* The instrument validates itself first                             */
/* ---------------------------------------------------------------- */

static void test_the_harness_counts_word_equivalents(void)
{
    am_memory_t memory = {0};
    uint32_t long_value = 0u;
    uint16_t word_value = 0u;
    uint8_t byte_value = 0u;

    printf("test_the_harness_counts_word_equivalents\n");
    am_memory_init(&memory);

    counters_reset();
    am_memory_read32(&memory, 0x00000100u, &long_value);
    CHECK(g_reads == 2u && g_writes == 0u,
          "*** one am_memory_read32 counts TWO read cycles - the ADR-0013 3(a) unit, proven in "
          "the instrument before it judges any handler");

    counters_reset();
    am_memory_write32(&memory, 0x00000100u, 0u);
    CHECK(g_reads == 0u && g_writes == 2u, "one am_memory_write32 counts two write cycles");

    counters_reset();
    am_memory_read16(&memory, 0x00000100u, &word_value);
    CHECK(g_reads == 1u && g_writes == 0u, "one am_memory_read16 counts one read cycle");

    counters_reset();
    am_memory_write16(&memory, 0x00000100u, 0u);
    CHECK(g_reads == 0u && g_writes == 1u, "one am_memory_write16 counts one write cycle");

    counters_reset();
    am_memory_read8(&memory, 0x00000100u, &byte_value);
    CHECK(g_reads == 1u && g_writes == 0u,
          "one am_memory_read8 counts one read cycle - a byte access occupies a full bus cycle");

    counters_reset();
    am_memory_write8(&memory, 0x00000100u, 0u);
    CHECK(g_reads == 0u && g_writes == 1u, "one am_memory_write8 counts one write cycle");

    counters_reset();
    CHECK(g_reads == 0u && g_writes == 0u, "the counters really do reset between measurements");
}

/* ---------------------------------------------------------------- */
/* Match rows: actual == documented                                  */
/* ---------------------------------------------------------------- */

static void test_match_rows(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows\n");

    /* NOP - only the dispatcher's own opcode fetch. */
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_NOP);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("NOP", &cpu);

    /* MOVE.L D1,(A0) - one 32-bit store, counted as two write cycles. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0xDEADBEEFu;
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L Dn,(An)", &cpu);

    /* MOVE.W (A0),D1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000200u, 0x1234u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.W (An),Dn", &cpu);

    /* ADD.W (A0),D1 - the "+EA" composition form. */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADD_W_AI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000200u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    cpu.d[1] = 0x00000002u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("ADD.W (An),Dn", &cpu);

    /* Bcc byte displacement, NOT taken - no extension word is read. */
    seed_instruction(&cpu, &memory, 0x00000100u,
                     (uint16_t)(AM_CPU_OPCODE_BEQ_MATCH | 0x02u));
    cpu.sr = 0u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("Bcc.B not taken", &cpu);

    /* Bcc word displacement, taken - opcode plus extension word. */
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_BEQ_MATCH);
    am_memory_write16(&memory, 0x00000102u, 0x0004u);
    cpu.sr = AM_CPU_SR_Z;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("Bcc.W taken", &cpu);

    /* Bcc word displacement, not taken - the extension word is read
     * either way, matching hardware's unconditional fetch. */
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_BEQ_MATCH);
    am_memory_write16(&memory, 0x00000102u, 0x0004u);
    cpu.sr = 0u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("Bcc.W not taken", &cpu);

    /* LSL.W #4,D1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_MATCH | (uint16_t)(4u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000001u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("LSL.W #q,Dn", &cpu);

    /* DIVU.W D1,D0, normal division. */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_MATCH | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000064u;
    cpu.d[1] = 0x00000005u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("DIVU.W Dn,Dn, non-zero divisor", &cpu);

    /* DIVU.W D1,D0, quotient overflow - the third outcome. */
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00100000u;
    cpu.d[1] = 0x00000001u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("DIVU.W Dn,Dn, overflow with V set", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0327 (batch B1): a representative sample across the 76 MOVE/MOVEA */
/* forms this batch attached - one instance per addressing-mode      */
/* family (all twelve modes touched at least once, across both       */
/* directions where the family has one, plus MOVEA), proving the     */
/* handlers' real accesses equal the published documented counts.    */
/* Every form here is a MATCH row: MOVE has no prefetch-sensitive     */
/* branching and no STOP-like defect, so none was expected to diverge,*/
/* and none did - the double-entry defence found nothing to report.  */
/* The full 76-form exposure coverage lives in test_cpu_timing_move.c;*/
/* this file's own job is proving actual == documented, not re-       */
/* proving every cell's own value. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b1(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b1\n");

    /* MOVE_B_DN_DN - Table 8-2 row Dn column Dn: 4(1/0) */
    opcode = (uint16_t)(0x1000u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_dn executes");
    expect_match("move_b_dn_dn", &cpu);

    /* MOVE_B_AI_DN - Table 8-2 row (An) column Dn: 8(2/0) */
    opcode = (uint16_t)(0x1010u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_ai_dn executes");
    expect_match("move_b_ai_dn", &cpu);

    /* MOVE_B_DN_AI - Table 8-2 row Dn column (An): 8(1/1) */
    opcode = (uint16_t)(0x1080u | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_dn_ai executes");
    expect_match("move_b_dn_ai", &cpu);

    /* MOVE_W_PI_DN - Table 8-2 row (An)+ column Dn: 8(2/0) */
    opcode = (uint16_t)(0x3018u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_pi_dn executes");
    expect_match("move_w_pi_dn", &cpu);

    /* MOVE_W_DN_PI - Table 8-2 row Dn column (An)+: 8(1/1) */
    opcode = (uint16_t)(0x30C0u | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_pi executes");
    expect_match("move_w_dn_pi", &cpu);

    /* MOVE_W_PD_DN - Table 8-2 row -(An) column Dn: 10(2/0) */
    opcode = (uint16_t)(0x3020u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_pd_dn executes");
    expect_match("move_w_pd_dn", &cpu);

    /* MOVE_W_DN_PD - Table 8-2 row Dn column -(An): 8(1/1) */
    opcode = (uint16_t)(0x3100u | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_dn_pd executes");
    expect_match("move_w_dn_pd", &cpu);

    /* MOVE_L_DI_DN - Table 8-3 row (d16,An) column Dn: 16(4/0) */
    opcode = (uint16_t)(0x2028u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_di_dn executes");
    expect_match("move_l_di_dn", &cpu);

    /* MOVE_L_DN_DI - Table 8-3 row Dn column (d16,An): 16(2/2) */
    opcode = (uint16_t)(0x2140u | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_di executes");
    expect_match("move_l_dn_di", &cpu);

    /* MOVE_L_IX_DN - Table 8-3 row (d8,An,Xn) column Dn: 18(4/0) */
    opcode = (uint16_t)(0x2030u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_ix_dn executes");
    expect_match("move_l_ix_dn", &cpu);

    /* MOVE_L_DN_IX - Table 8-3 row Dn column (d8,An,Xn): 18(2/2) */
    opcode = (uint16_t)(0x2180u | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_dn_ix executes");
    expect_match("move_l_dn_ix", &cpu);

    /* MOVE_B_AW_DN - Table 8-2 row (xxx).W column Dn: 12(3/0) */
    opcode = (uint16_t)(0x1038u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_aw_dn executes");
    expect_match("move_b_aw_dn", &cpu);

    /* MOVE_L_AL_DN - Table 8-3 row (xxx).L column Dn: 20(5/0) */
    opcode = (uint16_t)(0x2039u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_al_dn executes");
    expect_match("move_l_al_dn", &cpu);

    /* MOVE_W_IMM_DN - Table 8-2 row #<data> column Dn: 8(2/0) */
    opcode = (uint16_t)(0x303Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_imm_dn executes");
    expect_match("move_w_imm_dn", &cpu);

    /* MOVE_L_IMM_DN - Table 8-3 row #<data> column Dn: 12(3/0) */
    opcode = (uint16_t)(0x203Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_l_imm_dn executes");
    expect_match("move_l_imm_dn", &cpu);

    /* MOVE_B_PCDI_DN - Table 8-2 row (d16,PC) column Dn: 12(3/0) */
    opcode = (uint16_t)(0x103Au | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_b_pcdi_dn executes");
    expect_match("move_b_pcdi_dn", &cpu);

    /* MOVE_W_PCIX_DN - Table 8-2 row (d8,PC,Xn) column Dn: 14(3/0) */
    opcode = (uint16_t)(0x303Bu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_w_pcix_dn executes");
    expect_match("move_w_pcix_dn", &cpu);

    /* MOVEA_L_AI - Table 8-3 row (An) column An: 12(3/0) */
    opcode = (uint16_t)(0x2050u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_ai executes");
    expect_match("movea_l_ai", &cpu);

    /* MOVEA_W_AN - Table 8-2 row An column An: 4(1/0) */
    opcode = (uint16_t)(0x3048u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_an executes");
    expect_match("movea_w_an", &cpu);

    /* MOVEA_L_AW - Table 8-3 row (xxx).W column An: 16(4/0) */
    opcode = (uint16_t)(0x2078u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_l_aw executes");
    expect_match("movea_l_aw", &cpu);

    /* MOVEA_W_IMM - Table 8-2 row #<data> column An: 8(2/0) */
    opcode = (uint16_t)(0x307Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movea_w_imm executes");
    expect_match("movea_w_imm", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0328 (batch B2): a representative sample across the 77 ADD/ADDA   */
/* forms this batch attached - Dn,Dn and #imm,Dn at all three sizes   */
/* (the ** register-direct/immediate bump's own two trigger cases,    */
/* both directly measured here, not only inferred from the footnote), */
/* both directions of six addressing-mode families, absolute short/   */
/* long, PC-relative, and four ADDA source modes. Every form is a     */
/* MATCH row: like MOVE/MOVEA, ADD/ADDA has no prefetch-sensitive     */
/* branching and no STOP-like defect, so no divergence was expected,  */
/* and none was found. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b2(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b2\n");

    /* ADD_B_DN_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0xD000u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_dn executes");
    expect_match("add_b_dn_dn", &cpu);

    /* ADD_W_DN_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0xD040u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_dn executes");
    expect_match("add_w_dn_dn", &cpu);

    /* ADD_L_DN_DN - Table 8-4 ea_dn base (8, 1, 0) + EA(dn): 8(1/0) */
    opcode = (uint16_t)(0xD080u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_dn executes");
    expect_match("add_l_dn_dn", &cpu);

    /* ADD_B_IMM_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(imm): 8(2/0) */
    opcode = (uint16_t)(0xD03Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_imm_dn executes");
    expect_match("add_b_imm_dn", &cpu);

    /* ADD_W_IMM_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(imm): 8(2/0) */
    opcode = (uint16_t)(0xD07Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_imm_dn executes");
    expect_match("add_w_imm_dn", &cpu);

    /* ADD_L_IMM_DN - Table 8-4 ea_dn base (8, 1, 0) + EA(imm): 16(3/0) */
    opcode = (uint16_t)(0xD0BCu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_imm_dn executes");
    expect_match("add_l_imm_dn", &cpu);

    /* ADD_B_AI_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(ai): 8(2/0) */
    opcode = (uint16_t)(0xD010u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_ai_dn executes");
    expect_match("add_b_ai_dn", &cpu);

    /* ADD_B_DN_AI - Table 8-4 dn_m base (8, 1, 1) + EA(ai): 12(2/1) */
    opcode = (uint16_t)(0xD110u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_ai executes");
    expect_match("add_b_dn_ai", &cpu);

    /* ADD_W_PI_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(pi): 8(2/0) */
    opcode = (uint16_t)(0xD058u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_pi_dn executes");
    expect_match("add_w_pi_dn", &cpu);

    /* ADD_W_DN_PI - Table 8-4 dn_m base (8, 1, 1) + EA(pi): 12(2/1) */
    opcode = (uint16_t)(0xD158u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_pi executes");
    expect_match("add_w_dn_pi", &cpu);

    /* ADD_W_PD_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(pd): 10(2/0) */
    opcode = (uint16_t)(0xD060u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_pd_dn executes");
    expect_match("add_w_pd_dn", &cpu);

    /* ADD_W_DN_PD - Table 8-4 dn_m base (8, 1, 1) + EA(pd): 14(2/1) */
    opcode = (uint16_t)(0xD160u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_dn_pd executes");
    expect_match("add_w_dn_pd", &cpu);

    /* ADD_L_DI_DN - Table 8-4 ea_dn base (6, 1, 0) + EA(di): 18(4/0) */
    opcode = (uint16_t)(0xD0A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_di_dn executes");
    expect_match("add_l_di_dn", &cpu);

    /* ADD_L_DN_DI - Table 8-4 dn_m base (12, 1, 2) + EA(di): 24(4/2) */
    opcode = (uint16_t)(0xD1A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_di executes");
    expect_match("add_l_dn_di", &cpu);

    /* ADD_L_IX_DN - Table 8-4 ea_dn base (6, 1, 0) + EA(ix): 20(4/0) */
    opcode = (uint16_t)(0xD0B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_ix_dn executes");
    expect_match("add_l_ix_dn", &cpu);

    /* ADD_L_DN_IX - Table 8-4 dn_m base (12, 1, 2) + EA(ix): 26(4/2) */
    opcode = (uint16_t)(0xD1B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_ix executes");
    expect_match("add_l_dn_ix", &cpu);

    /* ADD_B_AW_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(aw): 12(3/0) */
    opcode = (uint16_t)(0xD038u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_aw_dn executes");
    expect_match("add_b_aw_dn", &cpu);

    /* ADD_L_AL_DN - Table 8-4 ea_dn base (6, 1, 0) + EA(al): 22(5/0) */
    opcode = (uint16_t)(0xD0B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_al_dn executes");
    expect_match("add_l_al_dn", &cpu);

    /* ADD_B_DN_AW - Table 8-4 dn_m base (8, 1, 1) + EA(aw): 16(3/1) */
    opcode = (uint16_t)(0xD138u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_dn_aw executes");
    expect_match("add_b_dn_aw", &cpu);

    /* ADD_L_DN_AL - Table 8-4 dn_m base (12, 1, 2) + EA(al): 28(5/2) */
    opcode = (uint16_t)(0xD1B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_l_dn_al executes");
    expect_match("add_l_dn_al", &cpu);

    /* ADD_B_PCDI_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(pcdi): 12(3/0) */
    opcode = (uint16_t)(0xD03Au | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_b_pcdi_dn executes");
    expect_match("add_b_pcdi_dn", &cpu);

    /* ADD_W_PCIX_DN - Table 8-4 ea_dn base (4, 1, 0) + EA(pcix): 14(3/0) */
    opcode = (uint16_t)(0xD07Bu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "add_w_pcix_dn executes");
    expect_match("add_w_pcix_dn", &cpu);

    /* ADDA_L_AI - Table 8-4 ea_an base (6, 1, 0) + EA(ai): 14(3/0) */
    opcode = (uint16_t)(0xD1D0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_ai executes");
    expect_match("adda_l_ai", &cpu);

    /* ADDA_W_AN - Table 8-4 ea_an base (8, 1, 0) + EA(an): 8(1/0) */
    opcode = (uint16_t)(0xD0C8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_an executes");
    expect_match("adda_w_an", &cpu);

    /* ADDA_L_DN - Table 8-4 ea_an base (8, 1, 0) + EA(dn): 8(1/0) */
    opcode = (uint16_t)(0xD1C0u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_l_dn executes");
    expect_match("adda_l_dn", &cpu);

    /* ADDA_W_IMM - Table 8-4 ea_an base (8, 1, 0) + EA(imm): 12(2/0) */
    opcode = (uint16_t)(0xD0FCu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "adda_w_imm executes");
    expect_match("adda_w_imm", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0329 (batch B3): a representative sample across the 78 SUB/SUBA   */
/* forms this batch attached, the same shape as B2's own sample - both*/
/* ** bump-trigger cases (Dn,Dn and #imm,Dn) at every size, both       */
/* directions of six addressing-mode families, absolute short/long,   */
/* PC-relative, and four SUBA source modes. No divergence expected or */
/* found, for the same reason as ADD/ADDA and MOVE/MOVEA. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b3(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b3\n");

    /* SUB_B_DN_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0x9000u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_dn executes");
    expect_match("sub_b_dn_dn", &cpu);

    /* SUB_W_DN_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0x9040u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_dn executes");
    expect_match("sub_w_dn_dn", &cpu);

    /* SUB_L_DN_DN - Table 8-4 SUB ea_dn base (8, 1, 0) + EA(dn): 8(1/0) */
    opcode = (uint16_t)(0x9080u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_dn executes");
    expect_match("sub_l_dn_dn", &cpu);

    /* SUB_B_IMM_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(imm): 8(2/0) */
    opcode = (uint16_t)(0x903Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_imm_dn executes");
    expect_match("sub_b_imm_dn", &cpu);

    /* SUB_W_IMM_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(imm): 8(2/0) */
    opcode = (uint16_t)(0x907Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_imm_dn executes");
    expect_match("sub_w_imm_dn", &cpu);

    /* SUB_L_IMM_DN - Table 8-4 SUB ea_dn base (8, 1, 0) + EA(imm): 16(3/0) */
    opcode = (uint16_t)(0x90BCu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_imm_dn executes");
    expect_match("sub_l_imm_dn", &cpu);

    /* SUB_B_AI_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(ai): 8(2/0) */
    opcode = (uint16_t)(0x9010u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_ai_dn executes");
    expect_match("sub_b_ai_dn", &cpu);

    /* SUB_B_DN_AI - Table 8-4 SUB dn_m base (8, 1, 1) + EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x9110u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_ai executes");
    expect_match("sub_b_dn_ai", &cpu);

    /* SUB_W_PI_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(pi): 8(2/0) */
    opcode = (uint16_t)(0x9058u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_pi_dn executes");
    expect_match("sub_w_pi_dn", &cpu);

    /* SUB_W_DN_PI - Table 8-4 SUB dn_m base (8, 1, 1) + EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x9158u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_pi executes");
    expect_match("sub_w_dn_pi", &cpu);

    /* SUB_W_PD_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(pd): 10(2/0) */
    opcode = (uint16_t)(0x9060u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_pd_dn executes");
    expect_match("sub_w_pd_dn", &cpu);

    /* SUB_W_DN_PD - Table 8-4 SUB dn_m base (8, 1, 1) + EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x9160u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_dn_pd executes");
    expect_match("sub_w_dn_pd", &cpu);

    /* SUB_L_DI_DN - Table 8-4 SUB ea_dn base (6, 1, 0) + EA(di): 18(4/0) */
    opcode = (uint16_t)(0x90A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_di_dn executes");
    expect_match("sub_l_di_dn", &cpu);

    /* SUB_L_DN_DI - Table 8-4 SUB dn_m base (12, 1, 2) + EA(di): 24(4/2) */
    opcode = (uint16_t)(0x91A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_di executes");
    expect_match("sub_l_dn_di", &cpu);

    /* SUB_L_IX_DN - Table 8-4 SUB ea_dn base (6, 1, 0) + EA(ix): 20(4/0) */
    opcode = (uint16_t)(0x90B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_ix_dn executes");
    expect_match("sub_l_ix_dn", &cpu);

    /* SUB_L_DN_IX - Table 8-4 SUB dn_m base (12, 1, 2) + EA(ix): 26(4/2) */
    opcode = (uint16_t)(0x91B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_ix executes");
    expect_match("sub_l_dn_ix", &cpu);

    /* SUB_B_AW_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(aw): 12(3/0) */
    opcode = (uint16_t)(0x9038u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_aw_dn executes");
    expect_match("sub_b_aw_dn", &cpu);

    /* SUB_L_AL_DN - Table 8-4 SUB ea_dn base (6, 1, 0) + EA(al): 22(5/0) */
    opcode = (uint16_t)(0x90B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_al_dn executes");
    expect_match("sub_l_al_dn", &cpu);

    /* SUB_B_DN_AW - Table 8-4 SUB dn_m base (8, 1, 1) + EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x9138u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_dn_aw executes");
    expect_match("sub_b_dn_aw", &cpu);

    /* SUB_L_DN_AL - Table 8-4 SUB dn_m base (12, 1, 2) + EA(al): 28(5/2) */
    opcode = (uint16_t)(0x91B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_l_dn_al executes");
    expect_match("sub_l_dn_al", &cpu);

    /* SUB_B_PCDI_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(pcdi): 12(3/0) */
    opcode = (uint16_t)(0x903Au | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_b_pcdi_dn executes");
    expect_match("sub_b_pcdi_dn", &cpu);

    /* SUB_W_PCIX_DN - Table 8-4 SUB ea_dn base (4, 1, 0) + EA(pcix): 14(3/0) */
    opcode = (uint16_t)(0x907Bu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sub_w_pcix_dn executes");
    expect_match("sub_w_pcix_dn", &cpu);

    /* SUBA_L_AI - Table 8-4 SUB ea_an base (6, 1, 0) + EA(ai): 14(3/0) */
    opcode = (uint16_t)(0x91D0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_ai executes");
    expect_match("suba_l_ai", &cpu);

    /* SUBA_W_AN - Table 8-4 SUB ea_an base (8, 1, 0) + EA(an): 8(1/0) */
    opcode = (uint16_t)(0x90C8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_an executes");
    expect_match("suba_w_an", &cpu);

    /* SUBA_L_DN - Table 8-4 SUB ea_an base (8, 1, 0) + EA(dn): 8(1/0) */
    opcode = (uint16_t)(0x91C0u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_l_dn executes");
    expect_match("suba_l_dn", &cpu);

    /* SUBA_W_IMM - Table 8-4 SUB ea_an base (8, 1, 0) + EA(imm): 12(2/0) */
    opcode = (uint16_t)(0x90FCu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "suba_w_imm executes");
    expect_match("suba_w_imm", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0330 (batch B4): a representative sample across the 106 AND/OR    */
/* forms this batch attached - both ** bump-trigger cases at every    */
/* size for AND (imm.W omitted deliberately: AND.W lacks a distinct   */
/* bump-relevant case beyond what Dn,Dn/imm.B/imm.L already exercise) */
/* and both directions of six addressing-mode families, absolute      */
/* short/long, and one PC-relative form, for each mnemonic. No        */
/* divergence expected or found, for the same reason as every prior   */
/* batch. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b4(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b4\n");

    /* AND_B_DN_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0xC000u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_dn executes");
    expect_match("and_b_dn_dn", &cpu);

    /* AND_W_DN_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0xC040u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_dn executes");
    expect_match("and_w_dn_dn", &cpu);

    /* AND_L_DN_DN - Table 8-4 AND ea_dn base (8, 1, 0) + EA(dn): 8(1/0) */
    opcode = (uint16_t)(0xC080u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_dn executes");
    expect_match("and_l_dn_dn", &cpu);

    /* AND_B_IMM_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(imm): 8(2/0) */
    opcode = (uint16_t)(0xC03Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_imm_dn executes");
    expect_match("and_b_imm_dn", &cpu);

    /* AND_W_IMM_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(imm): 8(2/0) */
    opcode = (uint16_t)(0xC07Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_imm_dn executes");
    expect_match("and_w_imm_dn", &cpu);

    /* AND_L_IMM_DN - Table 8-4 AND ea_dn base (8, 1, 0) + EA(imm): 16(3/0) */
    opcode = (uint16_t)(0xC0BCu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_imm_dn executes");
    expect_match("and_l_imm_dn", &cpu);

    /* AND_B_AI_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(ai): 8(2/0) */
    opcode = (uint16_t)(0xC010u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_ai_dn executes");
    expect_match("and_b_ai_dn", &cpu);

    /* AND_B_DN_AI - Table 8-4 AND dn_m base (8, 1, 1) + EA(ai): 12(2/1) */
    opcode = (uint16_t)(0xC110u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_ai executes");
    expect_match("and_b_dn_ai", &cpu);

    /* AND_W_PI_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(pi): 8(2/0) */
    opcode = (uint16_t)(0xC058u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_pi_dn executes");
    expect_match("and_w_pi_dn", &cpu);

    /* AND_W_DN_PI - Table 8-4 AND dn_m base (8, 1, 1) + EA(pi): 12(2/1) */
    opcode = (uint16_t)(0xC158u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_pi executes");
    expect_match("and_w_dn_pi", &cpu);

    /* AND_W_PD_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(pd): 10(2/0) */
    opcode = (uint16_t)(0xC060u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_pd_dn executes");
    expect_match("and_w_pd_dn", &cpu);

    /* AND_W_DN_PD - Table 8-4 AND dn_m base (8, 1, 1) + EA(pd): 14(2/1) */
    opcode = (uint16_t)(0xC160u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_w_dn_pd executes");
    expect_match("and_w_dn_pd", &cpu);

    /* AND_L_DI_DN - Table 8-4 AND ea_dn base (6, 1, 0) + EA(di): 18(4/0) */
    opcode = (uint16_t)(0xC0A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_di_dn executes");
    expect_match("and_l_di_dn", &cpu);

    /* AND_L_DN_DI - Table 8-4 AND dn_m base (12, 1, 2) + EA(di): 24(4/2) */
    opcode = (uint16_t)(0xC1A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_di executes");
    expect_match("and_l_dn_di", &cpu);

    /* AND_L_IX_DN - Table 8-4 AND ea_dn base (6, 1, 0) + EA(ix): 20(4/0) */
    opcode = (uint16_t)(0xC0B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_ix_dn executes");
    expect_match("and_l_ix_dn", &cpu);

    /* AND_L_DN_IX - Table 8-4 AND dn_m base (12, 1, 2) + EA(ix): 26(4/2) */
    opcode = (uint16_t)(0xC1B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_ix executes");
    expect_match("and_l_dn_ix", &cpu);

    /* AND_B_AW_DN - Table 8-4 AND ea_dn base (4, 1, 0) + EA(aw): 12(3/0) */
    opcode = (uint16_t)(0xC038u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_aw_dn executes");
    expect_match("and_b_aw_dn", &cpu);

    /* AND_L_AL_DN - Table 8-4 AND ea_dn base (6, 1, 0) + EA(al): 22(5/0) */
    opcode = (uint16_t)(0xC0B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_al_dn executes");
    expect_match("and_l_al_dn", &cpu);

    /* AND_B_DN_AW - Table 8-4 AND dn_m base (8, 1, 1) + EA(aw): 16(3/1) */
    opcode = (uint16_t)(0xC138u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_b_dn_aw executes");
    expect_match("and_b_dn_aw", &cpu);

    /* AND_L_DN_AL - Table 8-4 AND dn_m base (12, 1, 2) + EA(al): 28(5/2) */
    opcode = (uint16_t)(0xC1B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_dn_al executes");
    expect_match("and_l_dn_al", &cpu);

    /* AND_L_PCDI_DN - Table 8-4 AND ea_dn base (6, 1, 0) + EA(pcdi): 18(4/0) */
    opcode = (uint16_t)(0xC0BAu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "and_l_pcdi_dn executes");
    expect_match("and_l_pcdi_dn", &cpu);

    /* OR_B_DN_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0x8000u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_dn executes");
    expect_match("or_b_dn_dn", &cpu);

    /* OR_W_DN_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(dn): 4(1/0) */
    opcode = (uint16_t)(0x8040u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_dn executes");
    expect_match("or_w_dn_dn", &cpu);

    /* OR_L_DN_DN - Table 8-4 OR ea_dn base (8, 1, 0) + EA(dn): 8(1/0) */
    opcode = (uint16_t)(0x8080u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_dn executes");
    expect_match("or_l_dn_dn", &cpu);

    /* OR_B_IMM_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(imm): 8(2/0) */
    opcode = (uint16_t)(0x803Cu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_imm_dn executes");
    expect_match("or_b_imm_dn", &cpu);

    /* OR_L_IMM_DN - Table 8-4 OR ea_dn base (8, 1, 0) + EA(imm): 16(3/0) */
    opcode = (uint16_t)(0x80BCu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_imm_dn executes");
    expect_match("or_l_imm_dn", &cpu);

    /* OR_B_AI_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(ai): 8(2/0) */
    opcode = (uint16_t)(0x8010u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_ai_dn executes");
    expect_match("or_b_ai_dn", &cpu);

    /* OR_B_DN_AI - Table 8-4 OR dn_m base (8, 1, 1) + EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x8110u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_ai executes");
    expect_match("or_b_dn_ai", &cpu);

    /* OR_W_PI_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(pi): 8(2/0) */
    opcode = (uint16_t)(0x8058u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_pi_dn executes");
    expect_match("or_w_pi_dn", &cpu);

    /* OR_W_DN_PI - Table 8-4 OR dn_m base (8, 1, 1) + EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x8158u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_pi executes");
    expect_match("or_w_dn_pi", &cpu);

    /* OR_W_PD_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(pd): 10(2/0) */
    opcode = (uint16_t)(0x8060u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_pd_dn executes");
    expect_match("or_w_pd_dn", &cpu);

    /* OR_W_DN_PD - Table 8-4 OR dn_m base (8, 1, 1) + EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x8160u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_dn_pd executes");
    expect_match("or_w_dn_pd", &cpu);

    /* OR_L_DI_DN - Table 8-4 OR ea_dn base (6, 1, 0) + EA(di): 18(4/0) */
    opcode = (uint16_t)(0x80A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_di_dn executes");
    expect_match("or_l_di_dn", &cpu);

    /* OR_L_DN_DI - Table 8-4 OR dn_m base (12, 1, 2) + EA(di): 24(4/2) */
    opcode = (uint16_t)(0x81A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_di executes");
    expect_match("or_l_dn_di", &cpu);

    /* OR_L_IX_DN - Table 8-4 OR ea_dn base (6, 1, 0) + EA(ix): 20(4/0) */
    opcode = (uint16_t)(0x80B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_ix_dn executes");
    expect_match("or_l_ix_dn", &cpu);

    /* OR_L_DN_IX - Table 8-4 OR dn_m base (12, 1, 2) + EA(ix): 26(4/2) */
    opcode = (uint16_t)(0x81B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_ix executes");
    expect_match("or_l_dn_ix", &cpu);

    /* OR_B_AW_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(aw): 12(3/0) */
    opcode = (uint16_t)(0x8038u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_aw_dn executes");
    expect_match("or_b_aw_dn", &cpu);

    /* OR_L_AL_DN - Table 8-4 OR ea_dn base (6, 1, 0) + EA(al): 22(5/0) */
    opcode = (uint16_t)(0x80B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_al_dn executes");
    expect_match("or_l_al_dn", &cpu);

    /* OR_B_DN_AW - Table 8-4 OR dn_m base (8, 1, 1) + EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x8138u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_dn_aw executes");
    expect_match("or_b_dn_aw", &cpu);

    /* OR_L_DN_AL - Table 8-4 OR dn_m base (12, 1, 2) + EA(al): 28(5/2) */
    opcode = (uint16_t)(0x81B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_l_dn_al executes");
    expect_match("or_l_dn_al", &cpu);

    /* OR_B_PCDI_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(pcdi): 12(3/0) */
    opcode = (uint16_t)(0x803Au | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_b_pcdi_dn executes");
    expect_match("or_b_pcdi_dn", &cpu);

    /* OR_W_PCIX_DN - Table 8-4 OR ea_dn base (4, 1, 0) + EA(pcix): 14(3/0) */
    opcode = (uint16_t)(0x807Bu | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "or_w_pcix_dn executes");
    expect_match("or_w_pcix_dn", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0331 (batch B5): ALL 24 EOR forms, not a representative sample -  */
/* deliberately more thorough than B2-B4's own 21-42-form samples,    */
/* because this batch carries a genuine interpretive risk (whether    */
/* the ***-marked "op<ea>,Dn" cell is EOR Dn,Dn's own complete cost)  */
/* that the other mnemonics' own well-understood "+EA" composition    */
/* does not. Confirms directly, for every form including the self     */
/* case, that actual bus cycles equal the published values - the      */
/* strongest available evidence for the working hypothesis Gate 0     */
/* adopted. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b5(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b5\n");

    /* EOR_B_DN_AI - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(ai): 12(2/1) */
    opcode = (uint16_t)(0xB110u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_ai executes");
    expect_match("eor_b_dn_ai", &cpu);

    /* EOR_B_DN_AL - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(al): 20(4/1) */
    opcode = (uint16_t)(0xB139u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_al executes");
    expect_match("eor_b_dn_al", &cpu);

    /* EOR_B_DN_AW - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(aw): 16(3/1) */
    opcode = (uint16_t)(0xB138u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_aw executes");
    expect_match("eor_b_dn_aw", &cpu);

    /* EOR_B_DN_DI - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(di): 16(3/1) */
    opcode = (uint16_t)(0xB128u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_di executes");
    expect_match("eor_b_dn_di", &cpu);

    /* EOR_B_DN_DN - EOR Dn,Dn self case: 4(1/0) */
    opcode = (uint16_t)(0xB100u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_dn executes");
    expect_match("eor_b_dn_dn", &cpu);

    /* EOR_B_DN_IX - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(ix): 18(3/1) */
    opcode = (uint16_t)(0xB130u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_ix executes");
    expect_match("eor_b_dn_ix", &cpu);

    /* EOR_B_DN_PD - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(pd): 14(2/1) */
    opcode = (uint16_t)(0xB120u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_pd executes");
    expect_match("eor_b_dn_pd", &cpu);

    /* EOR_B_DN_PI - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(pi): 12(2/1) */
    opcode = (uint16_t)(0xB118u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_b_dn_pi executes");
    expect_match("eor_b_dn_pi", &cpu);

    /* EOR_L_DN_AI - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + EA(ai): 20(3/2) */
    opcode = (uint16_t)(0xB190u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_ai executes");
    expect_match("eor_l_dn_ai", &cpu);

    /* EOR_L_DN_AL - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + EA(al): 28(5/2) */
    opcode = (uint16_t)(0xB1B9u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_al executes");
    expect_match("eor_l_dn_al", &cpu);

    /* EOR_L_DN_AW - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + EA(aw): 24(4/2) */
    opcode = (uint16_t)(0xB1B8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_aw executes");
    expect_match("eor_l_dn_aw", &cpu);

    /* EOR_L_DN_DI - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + EA(di): 24(4/2) */
    opcode = (uint16_t)(0xB1A8u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_di executes");
    expect_match("eor_l_dn_di", &cpu);

    /* EOR_L_DN_DN - EOR Dn,Dn self case: 8(1/0) */
    opcode = (uint16_t)(0xB180u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_dn executes");
    expect_match("eor_l_dn_dn", &cpu);

    /* EOR_L_DN_IX - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + EA(ix): 26(4/2) */
    opcode = (uint16_t)(0xB1B0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_ix executes");
    expect_match("eor_l_dn_ix", &cpu);

    /* EOR_L_DN_PD - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + EA(pd): 22(3/2) */
    opcode = (uint16_t)(0xB1A0u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_pd executes");
    expect_match("eor_l_dn_pd", &cpu);

    /* EOR_L_DN_PI - Table 8-4 EOR op Dn,<M> base (12, 1, 2) + EA(pi): 20(3/2) */
    opcode = (uint16_t)(0xB198u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_l_dn_pi executes");
    expect_match("eor_l_dn_pi", &cpu);

    /* EOR_W_DN_AI - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(ai): 12(2/1) */
    opcode = (uint16_t)(0xB150u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_ai executes");
    expect_match("eor_w_dn_ai", &cpu);

    /* EOR_W_DN_AL - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(al): 20(4/1) */
    opcode = (uint16_t)(0xB179u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_al executes");
    expect_match("eor_w_dn_al", &cpu);

    /* EOR_W_DN_AW - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(aw): 16(3/1) */
    opcode = (uint16_t)(0xB178u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_aw executes");
    expect_match("eor_w_dn_aw", &cpu);

    /* EOR_W_DN_DI - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(di): 16(3/1) */
    opcode = (uint16_t)(0xB168u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_di executes");
    expect_match("eor_w_dn_di", &cpu);

    /* EOR_W_DN_DN - EOR Dn,Dn self case: 4(1/0) */
    opcode = (uint16_t)(0xB140u | (1u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_dn executes");
    expect_match("eor_w_dn_dn", &cpu);

    /* EOR_W_DN_IX - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(ix): 18(3/1) */
    opcode = (uint16_t)(0xB170u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_ix executes");
    expect_match("eor_w_dn_ix", &cpu);

    /* EOR_W_DN_PD - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(pd): 14(2/1) */
    opcode = (uint16_t)(0xB160u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_pd executes");
    expect_match("eor_w_dn_pd", &cpu);

    /* EOR_W_DN_PI - Table 8-4 EOR op Dn,<M> base (8, 1, 1) + EA(pi): 12(2/1) */
    opcode = (uint16_t)(0xB158u | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eor_w_dn_pi executes");
    expect_match("eor_w_dn_pi", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0332 (batch B6): a representative sample of the 57 CMP.B/W/L and  */
/* CMPA.W/L forms B6 attached - every addressing mode at least once   */
/* for both mnemonics, plus every register-direct "no-bump" self case */
/* (CMP Dn,Dn at all three sizes; CMPA Dn,An and An,An at both sizes)  */
/* since Table 8-4's own CMP/CMPA row carries no ** marker at all on  */
/* its Long line - the batch's own crux claim, already confirmed by   */
/* direct code inspection at Gate 0 (handle_cmp_l_dn_dn and           */
/* handle_cmpa_l_an perform zero memory access, with no conditional   */
/* bump logic anywhere in the handler), and confirmed again here      */
/* against real bus behaviour. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b6(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b6\n");

    /* CMP_B_DN_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 4(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_B_DN_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_dn_dn executes");
    expect_match("cmp_b_dn_dn", &cpu);

    /* CMP_W_DN_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 4(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_W_DN_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_dn_dn executes");
    expect_match("cmp_w_dn_dn", &cpu);

    /* CMP_L_DN_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 6(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_L_DN_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_dn_dn executes");
    expect_match("cmp_l_dn_dn", &cpu);

    /* CMP_B_AI_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 8(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_B_AI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_ai_dn executes");
    expect_match("cmp_b_ai_dn", &cpu);

    /* CMP_W_AL_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 16(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_W_AL_DN_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_al_dn executes");
    expect_match("cmp_w_al_dn", &cpu);

    /* CMP_L_AW_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 18(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_L_AW_DN_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_aw_dn executes");
    expect_match("cmp_l_aw_dn", &cpu);

    /* CMP_B_DI_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 12(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_B_DI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_di_dn executes");
    expect_match("cmp_b_di_dn", &cpu);

    /* CMP_W_IX_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 14(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_W_IX_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_ix_dn executes");
    expect_match("cmp_w_ix_dn", &cpu);

    /* CMP_L_PCDI_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 18(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_L_PCDI_DN_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_pcdi_dn executes");
    expect_match("cmp_l_pcdi_dn", &cpu);

    /* CMP_B_PCIX_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 14(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_B_PCIX_DN_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_pcix_dn executes");
    expect_match("cmp_b_pcix_dn", &cpu);

    /* CMP_W_PD_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 10(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_W_PD_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_w_pd_dn executes");
    expect_match("cmp_w_pd_dn", &cpu);

    /* CMP_L_PI_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 14(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_L_PI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_pi_dn executes");
    expect_match("cmp_l_pi_dn", &cpu);

    /* CMP_B_IMM_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 8(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_B_IMM_DN_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_b_imm_dn executes");
    expect_match("cmp_b_imm_dn", &cpu);

    /* CMP_L_IMM_DN - Table 8-4 CMP op<ea>,Dn base + Table 8-1 EA: 14(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_L_IMM_DN_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.d[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmp_l_imm_dn executes");
    expect_match("cmp_l_imm_dn", &cpu);

    /* CMPA_W_DN - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 6(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_W_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_dn executes");
    expect_match("cmpa_w_dn", &cpu);

    /* CMPA_L_DN - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 6(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_L_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_dn executes");
    expect_match("cmpa_l_dn", &cpu);

    /* CMPA_W_AN - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 6(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_W_AN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_an executes");
    expect_match("cmpa_w_an", &cpu);

    /* CMPA_L_AN - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 6(1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_L_AN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_an executes");
    expect_match("cmpa_l_an", &cpu);

    /* CMPA_W_AI - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 10(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_W_AI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_ai executes");
    expect_match("cmpa_w_ai", &cpu);

    /* CMPA_L_AL - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 22(5/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_L_AL_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_al executes");
    expect_match("cmpa_l_al", &cpu);

    /* CMPA_W_AW - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 14(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_W_AW_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_aw executes");
    expect_match("cmpa_w_aw", &cpu);

    /* CMPA_L_DI - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 18(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_L_DI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_di executes");
    expect_match("cmpa_l_di", &cpu);

    /* CMPA_W_IX - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 16(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_W_IX_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_ix executes");
    expect_match("cmpa_w_ix", &cpu);

    /* CMPA_L_PCDI - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 18(4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_L_PCDI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_pcdi executes");
    expect_match("cmpa_l_pcdi", &cpu);

    /* CMPA_W_PCIX - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 16(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_W_PCIX_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_pcix executes");
    expect_match("cmpa_w_pcix", &cpu);

    /* CMPA_L_PD - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 16(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_L_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_pd executes");
    expect_match("cmpa_l_pd", &cpu);

    /* CMPA_W_PI - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 10(2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_W_PI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000000u;
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_w_pi executes");
    expect_match("cmpa_w_pi", &cpu);

    /* CMPA_L_IMM - Table 8-4 CMPA op<ea>,An base + Table 8-1 EA: 14(3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPA_L_IMM_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[1] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpa_l_imm executes");
    expect_match("cmpa_l_imm", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0333 (batch B7, first slice): a representative sample of the 48   */
/* ADDI.B/W/L and SUBI.B/W/L forms B7 attached - the first batch      */
/* outside Table 8-4, attaching Table 8-5's own ADDI/SUBI rows.       */
/* Table 8-5's "op #,Dn" column carries no "+" at any size (a         */
/* standalone value, unlike Table 8-4's own composable "op<ea>,Dn"    */
/* columns), confirmed directly against handle_addi_b_dn (zero memory */
/* access beyond the immediate word). One form per addressing mode is */
/* measured for each mnemonic, spread across sizes, following B2/B3's */
/* own representative-sample practice for a mechanism this campaign   */
/* already has proven, not B5's own exhaustive practice - there is no */
/* genuinely ambiguous footnote at stake here to warrant it. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b7(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b7\n");

    /* ADDI_B_DN - Table 8-5 ADDI op #,Dn standalone: 8(2/0) */
    opcode = (uint16_t)(0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_dn executes");
    expect_match("addi_b_dn", &cpu);

    /* ADDI_W_AI - Table 8-5 ADDI op #,M base + Table 8-1 EA(ai): 16(3/1) */
    opcode = (uint16_t)(0x0650u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_ai executes");
    expect_match("addi_w_ai", &cpu);

    /* ADDI_L_AL - Table 8-5 ADDI op #,M base + Table 8-1 EA(al): 36(7/2) */
    opcode = (uint16_t)(0x06B9u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0000u);
    am_memory_write16(&memory, 0x00000108u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_al executes");
    expect_match("addi_l_al", &cpu);

    /* ADDI_B_AW - Table 8-5 ADDI op #,M base + Table 8-1 EA(aw): 20(4/1) */
    opcode = (uint16_t)(0x0638u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_aw executes");
    expect_match("addi_b_aw", &cpu);

    /* ADDI_W_DI - Table 8-5 ADDI op #,M base + Table 8-1 EA(di): 20(4/1) */
    opcode = (uint16_t)(0x0668u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_di executes");
    expect_match("addi_w_di", &cpu);

    /* ADDI_L_IX - Table 8-5 ADDI op #,M base + Table 8-1 EA(ix): 34(6/2) */
    opcode = (uint16_t)(0x06B0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_l_ix executes");
    expect_match("addi_l_ix", &cpu);

    /* ADDI_B_PD - Table 8-5 ADDI op #,M base + Table 8-1 EA(pd): 18(3/1) */
    opcode = (uint16_t)(0x0620u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_b_pd executes");
    expect_match("addi_b_pd", &cpu);

    /* ADDI_W_PI - Table 8-5 ADDI op #,M base + Table 8-1 EA(pi): 16(3/1) */
    opcode = (uint16_t)(0x0658u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addi_w_pi executes");
    expect_match("addi_w_pi", &cpu);

    /* SUBI_W_DN - Table 8-5 SUBI op #,Dn standalone: 8(2/0) */
    opcode = (uint16_t)(0x0440u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_dn executes");
    expect_match("subi_w_dn", &cpu);

    /* SUBI_L_AI - Table 8-5 SUBI op #,M base + Table 8-1 EA(ai): 28(5/2) */
    opcode = (uint16_t)(0x0490u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_ai executes");
    expect_match("subi_l_ai", &cpu);

    /* SUBI_B_AL - Table 8-5 SUBI op #,M base + Table 8-1 EA(al): 24(5/1) */
    opcode = (uint16_t)(0x0439u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_al executes");
    expect_match("subi_b_al", &cpu);

    /* SUBI_L_AW - Table 8-5 SUBI op #,M base + Table 8-1 EA(aw): 32(6/2) */
    opcode = (uint16_t)(0x04B8u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_aw executes");
    expect_match("subi_l_aw", &cpu);

    /* SUBI_B_DI - Table 8-5 SUBI op #,M base + Table 8-1 EA(di): 20(4/1) */
    opcode = (uint16_t)(0x0428u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_di executes");
    expect_match("subi_b_di", &cpu);

    /* SUBI_W_IX - Table 8-5 SUBI op #,M base + Table 8-1 EA(ix): 22(4/1) */
    opcode = (uint16_t)(0x0470u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_w_ix executes");
    expect_match("subi_w_ix", &cpu);

    /* SUBI_L_PD - Table 8-5 SUBI op #,M base + Table 8-1 EA(pd): 30(5/2) */
    opcode = (uint16_t)(0x04A0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_l_pd executes");
    expect_match("subi_l_pd", &cpu);

    /* SUBI_B_PI - Table 8-5 SUBI op #,M base + Table 8-1 EA(pi): 16(3/1) */
    opcode = (uint16_t)(0x0418u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subi_b_pi executes");
    expect_match("subi_b_pi", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0334 (batch B7, second slice): a representative sample of the 72  */
/* ANDI.B/W/L, EORI.B/W/L, and ORI.B/W/L forms this slice attached.   */
/* Includes andi_l_dn explicitly - the one genuine numeric difference */
/* this slice found (ANDI's own Long op #,Dn is 14(3/0), where        */
/* EORI/ORI share 16(3/0) with ADDI/SUBI) - confirming its own real   */
/* bus-access count (r=3) matches the printed r regardless of the     */
/* differing n, the same "n differs, r/w does not" pattern this       */
/* campaign first documented at Table 8-4's own ** bump cases. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b7b(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b7b\n");

    /* ANDI_L_DN - Table 8-5 ANDI op #,Dn standalone: 14(3/0) */
    opcode = (uint16_t)(0x0280u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_dn executes");
    expect_match("andi_l_dn", &cpu);

    /* ANDI_B_AI - Table 8-5 ANDI op #,M base + Table 8-1 EA(ai): 16(3/1) */
    opcode = (uint16_t)(0x0210u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_ai executes");
    expect_match("andi_b_ai", &cpu);

    /* ANDI_W_AL - Table 8-5 ANDI op #,M base + Table 8-1 EA(al): 24(5/1) */
    opcode = (uint16_t)(0x0279u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_al executes");
    expect_match("andi_w_al", &cpu);

    /* ANDI_L_AW - Table 8-5 ANDI op #,M base + Table 8-1 EA(aw): 32(6/2) */
    opcode = (uint16_t)(0x02B8u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_aw executes");
    expect_match("andi_l_aw", &cpu);

    /* ANDI_B_DI - Table 8-5 ANDI op #,M base + Table 8-1 EA(di): 20(4/1) */
    opcode = (uint16_t)(0x0228u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_di executes");
    expect_match("andi_b_di", &cpu);

    /* ANDI_W_IX - Table 8-5 ANDI op #,M base + Table 8-1 EA(ix): 22(4/1) */
    opcode = (uint16_t)(0x0270u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_w_ix executes");
    expect_match("andi_w_ix", &cpu);

    /* ANDI_L_PD - Table 8-5 ANDI op #,M base + Table 8-1 EA(pd): 30(5/2) */
    opcode = (uint16_t)(0x02A0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_l_pd executes");
    expect_match("andi_l_pd", &cpu);

    /* ANDI_B_PI - Table 8-5 ANDI op #,M base + Table 8-1 EA(pi): 16(3/1) */
    opcode = (uint16_t)(0x0218u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "andi_b_pi executes");
    expect_match("andi_b_pi", &cpu);

    /* EORI_W_DN - Table 8-5 EORI op #,Dn standalone: 8(2/0) */
    opcode = (uint16_t)(0x0A40u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_dn executes");
    expect_match("eori_w_dn", &cpu);

    /* EORI_L_AI - Table 8-5 EORI op #,M base + Table 8-1 EA(ai): 28(5/2) */
    opcode = (uint16_t)(0x0A90u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_ai executes");
    expect_match("eori_l_ai", &cpu);

    /* EORI_B_AL - Table 8-5 EORI op #,M base + Table 8-1 EA(al): 24(5/1) */
    opcode = (uint16_t)(0x0A39u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_al executes");
    expect_match("eori_b_al", &cpu);

    /* EORI_L_AW - Table 8-5 EORI op #,M base + Table 8-1 EA(aw): 32(6/2) */
    opcode = (uint16_t)(0x0AB8u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_aw executes");
    expect_match("eori_l_aw", &cpu);

    /* EORI_W_DI - Table 8-5 EORI op #,M base + Table 8-1 EA(di): 20(4/1) */
    opcode = (uint16_t)(0x0A68u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_di executes");
    expect_match("eori_w_di", &cpu);

    /* EORI_B_IX - Table 8-5 EORI op #,M base + Table 8-1 EA(ix): 22(4/1) */
    opcode = (uint16_t)(0x0A30u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_b_ix executes");
    expect_match("eori_b_ix", &cpu);

    /* EORI_L_PD - Table 8-5 EORI op #,M base + Table 8-1 EA(pd): 30(5/2) */
    opcode = (uint16_t)(0x0AA0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_l_pd executes");
    expect_match("eori_l_pd", &cpu);

    /* EORI_W_PI - Table 8-5 EORI op #,M base + Table 8-1 EA(pi): 16(3/1) */
    opcode = (uint16_t)(0x0A58u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "eori_w_pi executes");
    expect_match("eori_w_pi", &cpu);

    /* ORI_B_DN - Table 8-5 ORI op #,Dn standalone: 8(2/0) */
    opcode = (uint16_t)(0x0000u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_dn executes");
    expect_match("ori_b_dn", &cpu);

    /* ORI_L_AL - Table 8-5 ORI op #,M base + Table 8-1 EA(al): 36(7/2) */
    opcode = (uint16_t)(0x00B9u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0000u);
    am_memory_write16(&memory, 0x00000108u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_al executes");
    expect_match("ori_l_al", &cpu);

    /* ORI_W_AW - Table 8-5 ORI op #,M base + Table 8-1 EA(aw): 20(4/1) */
    opcode = (uint16_t)(0x0078u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_aw executes");
    expect_match("ori_w_aw", &cpu);

    /* ORI_B_DI - Table 8-5 ORI op #,M base + Table 8-1 EA(di): 20(4/1) */
    opcode = (uint16_t)(0x0028u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_b_di executes");
    expect_match("ori_b_di", &cpu);

    /* ORI_L_IX - Table 8-5 ORI op #,M base + Table 8-1 EA(ix): 34(6/2) */
    opcode = (uint16_t)(0x00B0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_ix executes");
    expect_match("ori_l_ix", &cpu);

    /* ORI_W_PD - Table 8-5 ORI op #,M base + Table 8-1 EA(pd): 18(3/1) */
    opcode = (uint16_t)(0x0060u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_w_pd executes");
    expect_match("ori_w_pd", &cpu);

    /* ORI_L_PI - Table 8-5 ORI op #,M base + Table 8-1 EA(pi): 28(5/2) */
    opcode = (uint16_t)(0x0098u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ori_l_pi executes");
    expect_match("ori_l_pi", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0335 (batch B7, third slice): a representative sample of the 24   */
/* CMPI.B/W/L forms this slice attached. CMPI's own "op #,M" column   */
/* is read-only (w=0 throughout) - the same "compare never stores"    */
/* shape CMP itself had at Table 8-4 - measured directly here against */
/* real bus behaviour. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b7c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b7c\n");

    /* CMPI_B_DN - Table 8-5 CMPI op #,Dn standalone: 8(2/0) */
    opcode = (uint16_t)(0x0C00u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_dn executes");
    expect_match("cmpi_b_dn", &cpu);

    /* CMPI_L_DN - Table 8-5 CMPI op #,Dn standalone: 14(3/0) */
    opcode = (uint16_t)(0x0C80u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_dn executes");
    expect_match("cmpi_l_dn", &cpu);

    /* CMPI_B_AI - Table 8-5 CMPI op #,M base + Table 8-1 EA(ai), read-only: 12(3/0) */
    opcode = (uint16_t)(0x0C10u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_ai executes");
    expect_match("cmpi_b_ai", &cpu);

    /* CMPI_W_AL - Table 8-5 CMPI op #,M base + Table 8-1 EA(al), read-only: 20(5/0) */
    opcode = (uint16_t)(0x0C79u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_al executes");
    expect_match("cmpi_w_al", &cpu);

    /* CMPI_L_AW - Table 8-5 CMPI op #,M base + Table 8-1 EA(aw), read-only: 24(6/0) */
    opcode = (uint16_t)(0x0CB8u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_aw executes");
    expect_match("cmpi_l_aw", &cpu);

    /* CMPI_B_DI - Table 8-5 CMPI op #,M base + Table 8-1 EA(di), read-only: 16(4/0) */
    opcode = (uint16_t)(0x0C28u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_di executes");
    expect_match("cmpi_b_di", &cpu);

    /* CMPI_W_IX - Table 8-5 CMPI op #,M base + Table 8-1 EA(ix), read-only: 18(4/0) */
    opcode = (uint16_t)(0x0C70u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_w_ix executes");
    expect_match("cmpi_w_ix", &cpu);

    /* CMPI_L_PD - Table 8-5 CMPI op #,M base + Table 8-1 EA(pd), read-only: 22(5/0) */
    opcode = (uint16_t)(0x0CA0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_l_pd executes");
    expect_match("cmpi_l_pd", &cpu);

    /* CMPI_B_PI - Table 8-5 CMPI op #,M base + Table 8-1 EA(pi), read-only: 12(3/0) */
    opcode = (uint16_t)(0x0C18u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpi_b_pi executes");
    expect_match("cmpi_b_pi", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0336 (batch B7, fourth slice): the single MOVEQ form this slice   */
/* attached - Table 8-5's own smallest possible row, one dispatch     */
/* entry, no addressing-mode surface, no extension word at all.       */
/* ---------------------------------------------------------------- */

static void test_match_rows_b7d(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b7d\n");

    /* MOVEQ - Table 8-5 MOVEQ, single printed value: 4(1/0) */
    opcode = (uint16_t)(0x7000u | (2u << 9) | 0x55u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "moveq executes");
    expect_match("moveq", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0337 (batch B7, fifth and final slice): a representative sample   */
/* of the 52 ADDQ.B/W/L and SUBQ.B/W/L forms this slice attached,     */
/* covering every addressing mode at least once for both mnemonics,   */
/* plus every op #,An form exhaustively (4 forms) - the batch's own   */
/* crux, where ADDQ.W An (4(1/0)) and SUBQ.W An (8(1/0)) genuinely     */
/* diverge despite structurally identical handler bodies. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b7e(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b7e\n");

    /* ADDQ_B_DN - Table 8-5 ADDQ op #,Dn standalone: 4(1/0) */
    opcode = (uint16_t)(0x5000u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_dn executes");
    expect_match("addq_b_dn", &cpu);

    /* ADDQ_W_DN - Table 8-5 ADDQ op #,Dn standalone: 4(1/0) */
    opcode = (uint16_t)(0x5040u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_dn executes");
    expect_match("addq_w_dn", &cpu);

    /* ADDQ_L_DN - Table 8-5 ADDQ op #,Dn standalone: 8(1/0) */
    opcode = (uint16_t)(0x5080u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_dn executes");
    expect_match("addq_l_dn", &cpu);

    /* SUBQ_B_DN - Table 8-5 SUBQ op #,Dn standalone: 4(1/0) */
    opcode = (uint16_t)(0x5100u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_dn executes");
    expect_match("subq_b_dn", &cpu);

    /* SUBQ_W_DN - Table 8-5 SUBQ op #,Dn standalone: 4(1/0) */
    opcode = (uint16_t)(0x5140u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_dn executes");
    expect_match("subq_w_dn", &cpu);

    /* SUBQ_L_DN - Table 8-5 SUBQ op #,Dn standalone: 8(1/0) */
    opcode = (uint16_t)(0x5180u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_dn executes");
    expect_match("subq_l_dn", &cpu);

    /* ADDQ_W_AN - Table 8-5 ADDQ op #,An standalone: 4(1/0) */
    opcode = (uint16_t)(0x5048u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_an executes");
    expect_match("addq_w_an", &cpu);

    /* ADDQ_L_AN - Table 8-5 ADDQ op #,An standalone: 8(1/0) */
    opcode = (uint16_t)(0x5088u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_an executes");
    expect_match("addq_l_an", &cpu);

    /* SUBQ_W_AN - Table 8-5 SUBQ op #,An standalone: 8(1/0) */
    opcode = (uint16_t)(0x5148u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_an executes");
    expect_match("subq_w_an", &cpu);

    /* SUBQ_L_AN - Table 8-5 SUBQ op #,An standalone: 8(1/0) */
    opcode = (uint16_t)(0x5188u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_an executes");
    expect_match("subq_l_an", &cpu);

    /* ADDQ_B_AI - Table 8-5 ADDQ op #,M base + Table 8-1 EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x5010u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_ai executes");
    expect_match("addq_b_ai", &cpu);

    /* ADDQ_W_AL - Table 8-5 ADDQ op #,M base + Table 8-1 EA(al): 20(4/1) */
    opcode = (uint16_t)(0x5079u | 0x0600u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_al executes");
    expect_match("addq_w_al", &cpu);

    /* ADDQ_L_AW - Table 8-5 ADDQ op #,M base + Table 8-1 EA(aw): 24(4/2) */
    opcode = (uint16_t)(0x50B8u | 0x0600u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_aw executes");
    expect_match("addq_l_aw", &cpu);

    /* ADDQ_B_DI - Table 8-5 ADDQ op #,M base + Table 8-1 EA(di): 16(3/1) */
    opcode = (uint16_t)(0x5028u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_di executes");
    expect_match("addq_b_di", &cpu);

    /* ADDQ_W_IX - Table 8-5 ADDQ op #,M base + Table 8-1 EA(ix): 18(3/1) */
    opcode = (uint16_t)(0x5070u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_w_ix executes");
    expect_match("addq_w_ix", &cpu);

    /* ADDQ_L_PD - Table 8-5 ADDQ op #,M base + Table 8-1 EA(pd): 22(3/2) */
    opcode = (uint16_t)(0x50A0u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_l_pd executes");
    expect_match("addq_l_pd", &cpu);

    /* ADDQ_B_PI - Table 8-5 ADDQ op #,M base + Table 8-1 EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x5018u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addq_b_pi executes");
    expect_match("addq_b_pi", &cpu);

    /* SUBQ_W_AI - Table 8-5 SUBQ op #,M base + Table 8-1 EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x5150u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_ai executes");
    expect_match("subq_w_ai", &cpu);

    /* SUBQ_L_AL - Table 8-5 SUBQ op #,M base + Table 8-1 EA(al): 28(5/2) */
    opcode = (uint16_t)(0x51B9u | 0x0600u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_al executes");
    expect_match("subq_l_al", &cpu);

    /* SUBQ_B_AW - Table 8-5 SUBQ op #,M base + Table 8-1 EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x5138u | 0x0600u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_aw executes");
    expect_match("subq_b_aw", &cpu);

    /* SUBQ_W_DI - Table 8-5 SUBQ op #,M base + Table 8-1 EA(di): 16(3/1) */
    opcode = (uint16_t)(0x5168u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_di executes");
    expect_match("subq_w_di", &cpu);

    /* SUBQ_L_IX - Table 8-5 SUBQ op #,M base + Table 8-1 EA(ix): 26(4/2) */
    opcode = (uint16_t)(0x51B0u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_l_ix executes");
    expect_match("subq_l_ix", &cpu);

    /* SUBQ_B_PD - Table 8-5 SUBQ op #,M base + Table 8-1 EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x5120u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_b_pd executes");
    expect_match("subq_b_pd", &cpu);

    /* SUBQ_W_PI - Table 8-5 SUBQ op #,M base + Table 8-1 EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x5158u | 0x0600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subq_w_pi executes");
    expect_match("subq_w_pi", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0338 (batch B8, first slice): a representative sample of the 96   */
/* CLR.B/W/L, NEG.B/W/L, NEGX.B/W/L, and NOT.B/W/L forms this slice   */
/* attached - Table 8-5 is behind, this is the first batch to attach  */
/* Table 8-6 data. Every addressing mode covered at least once for    */
/* each of the four mnemonics, spread across sizes. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b8(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b8\n");

    /* CLR_B_REG - Table 8-6 CLR Register standalone: 4(1/0) */
    opcode = (uint16_t)(0x4200u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_reg executes");
    expect_match("clr_b_reg", &cpu);

    /* CLR_W_AI - Table 8-6 CLR Memory base + Table 8-1 EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x4250u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_ai executes");
    expect_match("clr_w_ai", &cpu);

    /* CLR_L_AL - Table 8-6 CLR Memory base + Table 8-1 EA(al): 28(5/2) */
    opcode = (uint16_t)(0x42B9u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_al executes");
    expect_match("clr_l_al", &cpu);

    /* CLR_B_AW - Table 8-6 CLR Memory base + Table 8-1 EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x4238u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_aw executes");
    expect_match("clr_b_aw", &cpu);

    /* CLR_W_DI - Table 8-6 CLR Memory base + Table 8-1 EA(di): 16(3/1) */
    opcode = (uint16_t)(0x4268u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_di executes");
    expect_match("clr_w_di", &cpu);

    /* CLR_L_IX - Table 8-6 CLR Memory base + Table 8-1 EA(ix): 26(4/2) */
    opcode = (uint16_t)(0x42B0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_l_ix executes");
    expect_match("clr_l_ix", &cpu);

    /* CLR_B_PD - Table 8-6 CLR Memory base + Table 8-1 EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x4220u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_b_pd executes");
    expect_match("clr_b_pd", &cpu);

    /* CLR_W_PI - Table 8-6 CLR Memory base + Table 8-1 EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x4258u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "clr_w_pi executes");
    expect_match("clr_w_pi", &cpu);

    /* NEG_B_REG - Table 8-6 NEG Register standalone: 4(1/0) */
    opcode = (uint16_t)(0x4400u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_reg executes");
    expect_match("neg_b_reg", &cpu);

    /* NEG_W_AI - Table 8-6 NEG Memory base + Table 8-1 EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x4450u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_ai executes");
    expect_match("neg_w_ai", &cpu);

    /* NEG_L_AL - Table 8-6 NEG Memory base + Table 8-1 EA(al): 28(5/2) */
    opcode = (uint16_t)(0x44B9u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_al executes");
    expect_match("neg_l_al", &cpu);

    /* NEG_B_AW - Table 8-6 NEG Memory base + Table 8-1 EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x4438u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_aw executes");
    expect_match("neg_b_aw", &cpu);

    /* NEG_W_DI - Table 8-6 NEG Memory base + Table 8-1 EA(di): 16(3/1) */
    opcode = (uint16_t)(0x4468u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_di executes");
    expect_match("neg_w_di", &cpu);

    /* NEG_L_IX - Table 8-6 NEG Memory base + Table 8-1 EA(ix): 26(4/2) */
    opcode = (uint16_t)(0x44B0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_l_ix executes");
    expect_match("neg_l_ix", &cpu);

    /* NEG_B_PD - Table 8-6 NEG Memory base + Table 8-1 EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x4420u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_b_pd executes");
    expect_match("neg_b_pd", &cpu);

    /* NEG_W_PI - Table 8-6 NEG Memory base + Table 8-1 EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x4458u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "neg_w_pi executes");
    expect_match("neg_w_pi", &cpu);

    /* NEGX_B_REG - Table 8-6 NEGX Register standalone: 4(1/0) */
    opcode = (uint16_t)(0x4000u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_reg executes");
    expect_match("negx_b_reg", &cpu);

    /* NEGX_W_AI - Table 8-6 NEGX Memory base + Table 8-1 EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x4050u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_ai executes");
    expect_match("negx_w_ai", &cpu);

    /* NEGX_L_AL - Table 8-6 NEGX Memory base + Table 8-1 EA(al): 28(5/2) */
    opcode = (uint16_t)(0x40B9u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_al executes");
    expect_match("negx_l_al", &cpu);

    /* NEGX_B_AW - Table 8-6 NEGX Memory base + Table 8-1 EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x4038u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_aw executes");
    expect_match("negx_b_aw", &cpu);

    /* NEGX_W_DI - Table 8-6 NEGX Memory base + Table 8-1 EA(di): 16(3/1) */
    opcode = (uint16_t)(0x4068u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_di executes");
    expect_match("negx_w_di", &cpu);

    /* NEGX_L_IX - Table 8-6 NEGX Memory base + Table 8-1 EA(ix): 26(4/2) */
    opcode = (uint16_t)(0x40B0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_l_ix executes");
    expect_match("negx_l_ix", &cpu);

    /* NEGX_B_PD - Table 8-6 NEGX Memory base + Table 8-1 EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x4020u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_b_pd executes");
    expect_match("negx_b_pd", &cpu);

    /* NEGX_W_PI - Table 8-6 NEGX Memory base + Table 8-1 EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x4058u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "negx_w_pi executes");
    expect_match("negx_w_pi", &cpu);

    /* NOT_B_REG - Table 8-6 NOT Register standalone: 4(1/0) */
    opcode = (uint16_t)(0x4600u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_reg executes");
    expect_match("not_b_reg", &cpu);

    /* NOT_W_AI - Table 8-6 NOT Memory base + Table 8-1 EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x4650u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_ai executes");
    expect_match("not_w_ai", &cpu);

    /* NOT_L_AL - Table 8-6 NOT Memory base + Table 8-1 EA(al): 28(5/2) */
    opcode = (uint16_t)(0x46B9u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_al executes");
    expect_match("not_l_al", &cpu);

    /* NOT_B_AW - Table 8-6 NOT Memory base + Table 8-1 EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x4638u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_aw executes");
    expect_match("not_b_aw", &cpu);

    /* NOT_W_DI - Table 8-6 NOT Memory base + Table 8-1 EA(di): 16(3/1) */
    opcode = (uint16_t)(0x4668u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_di executes");
    expect_match("not_w_di", &cpu);

    /* NOT_L_IX - Table 8-6 NOT Memory base + Table 8-1 EA(ix): 26(4/2) */
    opcode = (uint16_t)(0x46B0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_l_ix executes");
    expect_match("not_l_ix", &cpu);

    /* NOT_B_PD - Table 8-6 NOT Memory base + Table 8-1 EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x4620u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_b_pd executes");
    expect_match("not_b_pd", &cpu);

    /* NOT_W_PI - Table 8-6 NOT Memory base + Table 8-1 EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x4658u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "not_w_pi executes");
    expect_match("not_w_pi", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0339 (batch B8, second slice): ALL 8 NBCD forms - exhaustive,     */
/* not a sample, given the small scope (Byte-only, one size). */
/* ---------------------------------------------------------------- */

static void test_match_rows_b8b(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b8b\n");

    /* NBCD_REG - Table 8-6 NBCD Register: 6(1/0) */
    opcode = (uint16_t)(0x4800u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_reg executes");
    expect_match("nbcd_reg", &cpu);

    /* NBCD_AI - Table 8-6 NBCD Memory base + Table 8-1 EA(ai): 12(2/1) */
    opcode = (uint16_t)(0x4810u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_ai executes");
    expect_match("nbcd_ai", &cpu);

    /* NBCD_PI - Table 8-6 NBCD Memory base + Table 8-1 EA(pi): 12(2/1) */
    opcode = (uint16_t)(0x4818u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_pi executes");
    expect_match("nbcd_pi", &cpu);

    /* NBCD_PD - Table 8-6 NBCD Memory base + Table 8-1 EA(pd): 14(2/1) */
    opcode = (uint16_t)(0x4820u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_pd executes");
    expect_match("nbcd_pd", &cpu);

    /* NBCD_DI - Table 8-6 NBCD Memory base + Table 8-1 EA(di): 16(3/1) */
    opcode = (uint16_t)(0x4828u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_di executes");
    expect_match("nbcd_di", &cpu);

    /* NBCD_IX - Table 8-6 NBCD Memory base + Table 8-1 EA(ix): 18(3/1) */
    opcode = (uint16_t)(0x4830u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_ix executes");
    expect_match("nbcd_ix", &cpu);

    /* NBCD_AW - Table 8-6 NBCD Memory base + Table 8-1 EA(aw): 16(3/1) */
    opcode = (uint16_t)(0x4838u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_aw executes");
    expect_match("nbcd_aw", &cpu);

    /* NBCD_AL - Table 8-6 NBCD Memory base + Table 8-1 EA(al): 20(4/1) */
    opcode = (uint16_t)(0x4839u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "nbcd_al executes");
    expect_match("nbcd_al", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0340 (batch B8, third slice): TAS's own Register form - matches   */
/* exactly, no lock-cycle involved (no memory access at all). */
/* ---------------------------------------------------------------- */

static void test_match_rows_b8c(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b8c\n");

    /* TAS_REG - Table 8-6 TAS Register: 4(1/0) */
    opcode = (uint16_t)(0x4AC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tas_reg executes");
    expect_match("tas_reg", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0340 (batch B8, third slice): TAS's own 7 memory forms, ALL of    */
/* which are ONE READ SHORT of their own documented, published cell - */
/* not S-1's fetch-ahead, but TAS's own indivisible (locked)          */
/* read-modify-write bus cycle (AHRM finding F-6: "the indivisible    */
/* read-modify-write cycle... will not fit into a DMA memory access   */
/* slot"), which this model's plain read-then-write handler does not  */
/* reproduce. Registered as disclosed simplification S-2 and          */
/* exception-list entry X-P7 (extending R0326's own Class P           */
/* framework) - see this batch's own                                  */
/* specs/instruction_timing_tas_semantics.md. Exhaustive, not a        */
/* sample, given the genuine interpretive weight of this finding. */
/* ---------------------------------------------------------------- */

static void test_tas_indivisible_lock_exception_list(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_tas_indivisible_lock_exception_list\n");

    /* X-P7 (ai): documented 18(3/1); real (2/1) - 1 fewer read */
    opcode = (uint16_t)(0x4AD0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_tas_lock_difference("TAS (An)", "X-P7", &cpu, 2u, 1u, 1u);

    /* X-P7 (pi): documented 18(3/1); real (2/1) - 1 fewer read */
    opcode = (uint16_t)(0x4AD8u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_tas_lock_difference("TAS (An)+", "X-P7", &cpu, 2u, 1u, 1u);

    /* X-P7 (pd): documented 20(3/1); real (2/1) - 1 fewer read */
    opcode = (uint16_t)(0x4AE0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_tas_lock_difference("TAS -(An)", "X-P7", &cpu, 2u, 1u, 1u);

    /* X-P7 (di): documented 22(4/1); real (3/1) - 1 fewer read */
    opcode = (uint16_t)(0x4AE8u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_tas_lock_difference("TAS (d16,An)", "X-P7", &cpu, 3u, 1u, 1u);

    /* X-P7 (ix): documented 24(4/1); real (3/1) - 1 fewer read */
    opcode = (uint16_t)(0x4AF0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_tas_lock_difference("TAS (d8,An,Xn)", "X-P7", &cpu, 3u, 1u, 1u);

    /* X-P7 (aw): documented 22(4/1); real (3/1) - 1 fewer read */
    opcode = (uint16_t)(0x4AF8u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_tas_lock_difference("TAS (xxx).W", "X-P7", &cpu, 3u, 1u, 1u);

    /* X-P7 (al): documented 26(5/1); real (4/1) - 1 fewer read */
    opcode = (uint16_t)(0x4AF9u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_tas_lock_difference("TAS (xxx).L", "X-P7", &cpu, 4u, 1u, 1u);
}

/* ---------------------------------------------------------------- */
/* R0341 (batch B8, fourth slice): ALL 30 reachable Scc forms         */
/* (16 conditions x 2 outcomes, less ST's own unreachable "false" and */
/* SF's own unreachable "true") - exhaustive, not a sample, matching  */
/* the documented value exactly at every form: no divergence, since   */
/* resolve_scc performs zero memory access regardless of outcome. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b8d(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b8d\n");

    /* ST_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x50C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "st_true executes");
    expect_match("st_true", &cpu);

    /* SF_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x51C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sf_false executes");
    expect_match("sf_false", &cpu);

    /* SHI_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x52C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "shi_true executes");
    expect_match("shi_true", &cpu);

    /* SHI_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x52C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "shi_false executes");
    expect_match("shi_false", &cpu);

    /* SLS_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x53C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sls_true executes");
    expect_match("sls_true", &cpu);

    /* SLS_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x53C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sls_false executes");
    expect_match("sls_false", &cpu);

    /* SCC_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x54C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scc_true executes");
    expect_match("scc_true", &cpu);

    /* SCC_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x54C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scc_false executes");
    expect_match("scc_false", &cpu);

    /* SCS_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x55C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scs_true executes");
    expect_match("scs_true", &cpu);

    /* SCS_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x55C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "scs_false executes");
    expect_match("scs_false", &cpu);

    /* SNE_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x56C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sne_true executes");
    expect_match("sne_true", &cpu);

    /* SNE_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x56C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sne_false executes");
    expect_match("sne_false", &cpu);

    /* SEQ_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x57C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "seq_true executes");
    expect_match("seq_true", &cpu);

    /* SEQ_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x57C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "seq_false executes");
    expect_match("seq_false", &cpu);

    /* SVC_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x58C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svc_true executes");
    expect_match("svc_true", &cpu);

    /* SVC_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x58C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svc_false executes");
    expect_match("svc_false", &cpu);

    /* SVS_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x59C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svs_true executes");
    expect_match("svs_true", &cpu);

    /* SVS_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x59C0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "svs_false executes");
    expect_match("svs_false", &cpu);

    /* SPL_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x5AC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "spl_true executes");
    expect_match("spl_true", &cpu);

    /* SPL_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x5AC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "spl_false executes");
    expect_match("spl_false", &cpu);

    /* SMI_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x5BC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "smi_true executes");
    expect_match("smi_true", &cpu);

    /* SMI_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x5BC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "smi_false executes");
    expect_match("smi_false", &cpu);

    /* SGE_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x5CC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sge_true executes");
    expect_match("sge_true", &cpu);

    /* SGE_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x5CC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sge_false executes");
    expect_match("sge_false", &cpu);

    /* SLT_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x5DC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "slt_true executes");
    expect_match("slt_true", &cpu);

    /* SLT_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x5DC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "slt_false executes");
    expect_match("slt_false", &cpu);

    /* SGT_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x5EC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sgt_true executes");
    expect_match("sgt_true", &cpu);

    /* SGT_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x5EC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sgt_false executes");
    expect_match("sgt_false", &cpu);

    /* SLE_TRUE - Table 8-6 Scc, Byte True, Register: 6(1/0) */
    opcode = (uint16_t)(0x5FC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sle_true executes");
    expect_match("sle_true", &cpu);

    /* SLE_FALSE - Table 8-6 Scc, Byte False, Register: 4(1/0) */
    opcode = (uint16_t)(0x5FC0u | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sle_false executes");
    expect_match("sle_false", &cpu);
}

/* ---------------------------------------------------------------- */
/* R0342 (batch B8, fifth and final slice): ALL 24 TST forms -        */
/* exhaustive, not a sample, closing Table 8-6. TST's own Memory base */
/* equals its Register value at every size (4(1/0), no write, no      */
/* "double for Long"), confirmed directly against handle_tst_b and    */
/* handle_tst_l/handle_tst_b_ai/handle_tst_l_al: every form performs   */
/* exactly the documented access count, no divergence anywhere.       */
/* ---------------------------------------------------------------- */

static void test_match_rows_b8e(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b8e\n");

    /* TST_B_REG */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_reg executes");
    expect_match("tst_b_reg", &cpu);

    /* TST_W_REG */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_reg executes");
    expect_match("tst_w_reg", &cpu);

    /* TST_L_REG */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_reg executes");
    expect_match("tst_l_reg", &cpu);

    /* TST_B_AI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_ai executes");
    expect_match("tst_b_ai", &cpu);

    /* TST_B_PI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_pi executes");
    expect_match("tst_b_pi", &cpu);

    /* TST_B_PD */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_pd executes");
    expect_match("tst_b_pd", &cpu);

    /* TST_B_DI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_di executes");
    expect_match("tst_b_di", &cpu);

    /* TST_B_IX */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_ix executes");
    expect_match("tst_b_ix", &cpu);

    /* TST_B_AW */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_aw executes");
    expect_match("tst_b_aw", &cpu);

    /* TST_B_AL */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_B_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_b_al executes");
    expect_match("tst_b_al", &cpu);

    /* TST_W_AI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_ai executes");
    expect_match("tst_w_ai", &cpu);

    /* TST_W_PI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_pi executes");
    expect_match("tst_w_pi", &cpu);

    /* TST_W_PD */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_pd executes");
    expect_match("tst_w_pd", &cpu);

    /* TST_W_DI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_di executes");
    expect_match("tst_w_di", &cpu);

    /* TST_W_IX */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_ix executes");
    expect_match("tst_w_ix", &cpu);

    /* TST_W_AW */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_aw executes");
    expect_match("tst_w_aw", &cpu);

    /* TST_W_AL */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_w_al executes");
    expect_match("tst_w_al", &cpu);

    /* TST_L_AI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_ai executes");
    expect_match("tst_l_ai", &cpu);

    /* TST_L_PI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_pi executes");
    expect_match("tst_l_pi", &cpu);

    /* TST_L_PD */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_pd executes");
    expect_match("tst_l_pd", &cpu);

    /* TST_L_DI */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_di executes");
    expect_match("tst_l_di", &cpu);

    /* TST_L_IX */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_ix executes");
    expect_match("tst_l_ix", &cpu);

    /* TST_L_AW */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_aw executes");
    expect_match("tst_l_aw", &cpu);

    /* TST_L_AL */
    opcode = (uint16_t)(AM_CPU_OPCODE_TST_L_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "tst_l_al executes");
    expect_match("tst_l_al", &cpu);

}

/* ---------------------------------------------------------------- */
/* R0343 (batch B9): Table 8-7 Shift/Rotate. The campaign's first     */
/* COMPUTED publication (n = base + 2*count, ADR-0014 Decision 4).    */
/* The risky axis is the count, so the register forms are covered     */
/* exhaustively across it - every mnemonic and size at count 0 (the   */
/* zero-count early-return path), at the 6-bit maximum 63, and at the */
/* quick-immediate maximum 8 - proving real r/w stay (1/0) no matter  */
/* what n the formula yields. ROXL/ROXR are additionally covered at   */
/* their own zero-net-effect period (9/17/33), where the handler      */
/* takes an early return yet the documented cost is NOT the base.     */
/* All 56 memory forms are covered too.                               */
/* ---------------------------------------------------------------- */

static void test_match_rows_b9(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b9\n");

    /* asl.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b #8,D0 executes");
    expect_match("asl.b #8,D0", &cpu);

    /* asl.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b D1,D0 count=0 executes");
    expect_match("asl.b D1,D0 count=0", &cpu);

    /* asl.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.b D1,D0 count=63 executes");
    expect_match("asl.b D1,D0 count=63", &cpu);

    /* asl.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w #8,D0 executes");
    expect_match("asl.w #8,D0", &cpu);

    /* asl.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w D1,D0 count=0 executes");
    expect_match("asl.w D1,D0 count=0", &cpu);

    /* asl.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w D1,D0 count=63 executes");
    expect_match("asl.w D1,D0 count=63", &cpu);

    /* asl.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l #8,D0 executes");
    expect_match("asl.l #8,D0", &cpu);

    /* asl.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l D1,D0 count=0 executes");
    expect_match("asl.l D1,D0 count=0", &cpu);

    /* asl.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.l D1,D0 count=63 executes");
    expect_match("asl.l D1,D0 count=63", &cpu);

    /* asl.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w ai executes");
    expect_match("asl.w ai", &cpu);

    /* asl.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w pi executes");
    expect_match("asl.w pi", &cpu);

    /* asl.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w pd executes");
    expect_match("asl.w pd", &cpu);

    /* asl.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w di executes");
    expect_match("asl.w di", &cpu);

    /* asl.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w ix executes");
    expect_match("asl.w ix", &cpu);

    /* asl.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w aw executes");
    expect_match("asl.w aw", &cpu);

    /* asl.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASL_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asl.w al executes");
    expect_match("asl.w al", &cpu);

    /* asr.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b #8,D0 executes");
    expect_match("asr.b #8,D0", &cpu);

    /* asr.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b D1,D0 count=0 executes");
    expect_match("asr.b D1,D0 count=0", &cpu);

    /* asr.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.b D1,D0 count=63 executes");
    expect_match("asr.b D1,D0 count=63", &cpu);

    /* asr.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w #8,D0 executes");
    expect_match("asr.w #8,D0", &cpu);

    /* asr.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w D1,D0 count=0 executes");
    expect_match("asr.w D1,D0 count=0", &cpu);

    /* asr.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w D1,D0 count=63 executes");
    expect_match("asr.w D1,D0 count=63", &cpu);

    /* asr.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l #8,D0 executes");
    expect_match("asr.l #8,D0", &cpu);

    /* asr.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l D1,D0 count=0 executes");
    expect_match("asr.l D1,D0 count=0", &cpu);

    /* asr.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.l D1,D0 count=63 executes");
    expect_match("asr.l D1,D0 count=63", &cpu);

    /* asr.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w ai executes");
    expect_match("asr.w ai", &cpu);

    /* asr.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w pi executes");
    expect_match("asr.w pi", &cpu);

    /* asr.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w pd executes");
    expect_match("asr.w pd", &cpu);

    /* asr.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w di executes");
    expect_match("asr.w di", &cpu);

    /* asr.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w ix executes");
    expect_match("asr.w ix", &cpu);

    /* asr.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w aw executes");
    expect_match("asr.w aw", &cpu);

    /* asr.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_ASR_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "asr.w al executes");
    expect_match("asr.w al", &cpu);

    /* lsl.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b #8,D0 executes");
    expect_match("lsl.b #8,D0", &cpu);

    /* lsl.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b D1,D0 count=0 executes");
    expect_match("lsl.b D1,D0 count=0", &cpu);

    /* lsl.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.b D1,D0 count=63 executes");
    expect_match("lsl.b D1,D0 count=63", &cpu);

    /* lsl.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w #8,D0 executes");
    expect_match("lsl.w #8,D0", &cpu);

    /* lsl.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w D1,D0 count=0 executes");
    expect_match("lsl.w D1,D0 count=0", &cpu);

    /* lsl.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w D1,D0 count=63 executes");
    expect_match("lsl.w D1,D0 count=63", &cpu);

    /* lsl.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l #8,D0 executes");
    expect_match("lsl.l #8,D0", &cpu);

    /* lsl.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l D1,D0 count=0 executes");
    expect_match("lsl.l D1,D0 count=0", &cpu);

    /* lsl.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.l D1,D0 count=63 executes");
    expect_match("lsl.l D1,D0 count=63", &cpu);

    /* lsl.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w ai executes");
    expect_match("lsl.w ai", &cpu);

    /* lsl.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w pi executes");
    expect_match("lsl.w pi", &cpu);

    /* lsl.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w pd executes");
    expect_match("lsl.w pd", &cpu);

    /* lsl.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w di executes");
    expect_match("lsl.w di", &cpu);

    /* lsl.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w ix executes");
    expect_match("lsl.w ix", &cpu);

    /* lsl.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w aw executes");
    expect_match("lsl.w aw", &cpu);

    /* lsl.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSL_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsl.w al executes");
    expect_match("lsl.w al", &cpu);

    /* lsr.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b #8,D0 executes");
    expect_match("lsr.b #8,D0", &cpu);

    /* lsr.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b D1,D0 count=0 executes");
    expect_match("lsr.b D1,D0 count=0", &cpu);

    /* lsr.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.b D1,D0 count=63 executes");
    expect_match("lsr.b D1,D0 count=63", &cpu);

    /* lsr.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w #8,D0 executes");
    expect_match("lsr.w #8,D0", &cpu);

    /* lsr.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w D1,D0 count=0 executes");
    expect_match("lsr.w D1,D0 count=0", &cpu);

    /* lsr.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w D1,D0 count=63 executes");
    expect_match("lsr.w D1,D0 count=63", &cpu);

    /* lsr.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l #8,D0 executes");
    expect_match("lsr.l #8,D0", &cpu);

    /* lsr.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l D1,D0 count=0 executes");
    expect_match("lsr.l D1,D0 count=0", &cpu);

    /* lsr.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.l D1,D0 count=63 executes");
    expect_match("lsr.l D1,D0 count=63", &cpu);

    /* lsr.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w ai executes");
    expect_match("lsr.w ai", &cpu);

    /* lsr.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w pi executes");
    expect_match("lsr.w pi", &cpu);

    /* lsr.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w pd executes");
    expect_match("lsr.w pd", &cpu);

    /* lsr.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w di executes");
    expect_match("lsr.w di", &cpu);

    /* lsr.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w ix executes");
    expect_match("lsr.w ix", &cpu);

    /* lsr.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w aw executes");
    expect_match("lsr.w aw", &cpu);

    /* lsr.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_LSR_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lsr.w al executes");
    expect_match("lsr.w al", &cpu);

    /* rol.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b #8,D0 executes");
    expect_match("rol.b #8,D0", &cpu);

    /* rol.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b D1,D0 count=0 executes");
    expect_match("rol.b D1,D0 count=0", &cpu);

    /* rol.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.b D1,D0 count=63 executes");
    expect_match("rol.b D1,D0 count=63", &cpu);

    /* rol.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w #8,D0 executes");
    expect_match("rol.w #8,D0", &cpu);

    /* rol.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w D1,D0 count=0 executes");
    expect_match("rol.w D1,D0 count=0", &cpu);

    /* rol.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w D1,D0 count=63 executes");
    expect_match("rol.w D1,D0 count=63", &cpu);

    /* rol.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l #8,D0 executes");
    expect_match("rol.l #8,D0", &cpu);

    /* rol.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l D1,D0 count=0 executes");
    expect_match("rol.l D1,D0 count=0", &cpu);

    /* rol.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.l D1,D0 count=63 executes");
    expect_match("rol.l D1,D0 count=63", &cpu);

    /* rol.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w ai executes");
    expect_match("rol.w ai", &cpu);

    /* rol.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w pi executes");
    expect_match("rol.w pi", &cpu);

    /* rol.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w pd executes");
    expect_match("rol.w pd", &cpu);

    /* rol.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w di executes");
    expect_match("rol.w di", &cpu);

    /* rol.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w ix executes");
    expect_match("rol.w ix", &cpu);

    /* rol.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w aw executes");
    expect_match("rol.w aw", &cpu);

    /* rol.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROL_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "rol.w al executes");
    expect_match("rol.w al", &cpu);

    /* ror.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b #8,D0 executes");
    expect_match("ror.b #8,D0", &cpu);

    /* ror.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b D1,D0 count=0 executes");
    expect_match("ror.b D1,D0 count=0", &cpu);

    /* ror.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.b D1,D0 count=63 executes");
    expect_match("ror.b D1,D0 count=63", &cpu);

    /* ror.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w #8,D0 executes");
    expect_match("ror.w #8,D0", &cpu);

    /* ror.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w D1,D0 count=0 executes");
    expect_match("ror.w D1,D0 count=0", &cpu);

    /* ror.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w D1,D0 count=63 executes");
    expect_match("ror.w D1,D0 count=63", &cpu);

    /* ror.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l #8,D0 executes");
    expect_match("ror.l #8,D0", &cpu);

    /* ror.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l D1,D0 count=0 executes");
    expect_match("ror.l D1,D0 count=0", &cpu);

    /* ror.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.l D1,D0 count=63 executes");
    expect_match("ror.l D1,D0 count=63", &cpu);

    /* ror.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w ai executes");
    expect_match("ror.w ai", &cpu);

    /* ror.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w pi executes");
    expect_match("ror.w pi", &cpu);

    /* ror.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w pd executes");
    expect_match("ror.w pd", &cpu);

    /* ror.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w di executes");
    expect_match("ror.w di", &cpu);

    /* ror.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w ix executes");
    expect_match("ror.w ix", &cpu);

    /* ror.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w aw executes");
    expect_match("ror.w aw", &cpu);

    /* ror.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROR_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ror.w al executes");
    expect_match("ror.w al", &cpu);

    /* roxl.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b #8,D0 executes");
    expect_match("roxl.b #8,D0", &cpu);

    /* roxl.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b D1,D0 count=0 executes");
    expect_match("roxl.b D1,D0 count=0", &cpu);

    /* roxl.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b D1,D0 count=63 executes");
    expect_match("roxl.b D1,D0 count=63", &cpu);

    /* roxl.b D1,D0 count=9 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 9u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.b D1,D0 count=9 executes");
    expect_match("roxl.b D1,D0 count=9", &cpu);

    /* roxl.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w #8,D0 executes");
    expect_match("roxl.w #8,D0", &cpu);

    /* roxl.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w D1,D0 count=0 executes");
    expect_match("roxl.w D1,D0 count=0", &cpu);

    /* roxl.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w D1,D0 count=63 executes");
    expect_match("roxl.w D1,D0 count=63", &cpu);

    /* roxl.w D1,D0 count=17 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 17u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w D1,D0 count=17 executes");
    expect_match("roxl.w D1,D0 count=17", &cpu);

    /* roxl.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l #8,D0 executes");
    expect_match("roxl.l #8,D0", &cpu);

    /* roxl.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l D1,D0 count=0 executes");
    expect_match("roxl.l D1,D0 count=0", &cpu);

    /* roxl.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l D1,D0 count=63 executes");
    expect_match("roxl.l D1,D0 count=63", &cpu);

    /* roxl.l D1,D0 count=33 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 33u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.l D1,D0 count=33 executes");
    expect_match("roxl.l D1,D0 count=33", &cpu);

    /* roxl.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w ai executes");
    expect_match("roxl.w ai", &cpu);

    /* roxl.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w pi executes");
    expect_match("roxl.w pi", &cpu);

    /* roxl.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w pd executes");
    expect_match("roxl.w pd", &cpu);

    /* roxl.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w di executes");
    expect_match("roxl.w di", &cpu);

    /* roxl.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w ix executes");
    expect_match("roxl.w ix", &cpu);

    /* roxl.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w aw executes");
    expect_match("roxl.w aw", &cpu);

    /* roxl.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXL_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxl.w al executes");
    expect_match("roxl.w al", &cpu);

    /* roxr.b #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b #8,D0 executes");
    expect_match("roxr.b #8,D0", &cpu);

    /* roxr.b D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b D1,D0 count=0 executes");
    expect_match("roxr.b D1,D0 count=0", &cpu);

    /* roxr.b D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b D1,D0 count=63 executes");
    expect_match("roxr.b D1,D0 count=63", &cpu);

    /* roxr.b D1,D0 count=9 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_B_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00000012u;
    cpu.d[1] = 9u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.b D1,D0 count=9 executes");
    expect_match("roxr.b D1,D0 count=9", &cpu);

    /* roxr.w #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w #8,D0 executes");
    expect_match("roxr.w #8,D0", &cpu);

    /* roxr.w D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w D1,D0 count=0 executes");
    expect_match("roxr.w D1,D0 count=0", &cpu);

    /* roxr.w D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w D1,D0 count=63 executes");
    expect_match("roxr.w D1,D0 count=63", &cpu);

    /* roxr.w D1,D0 count=17 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x00001234u;
    cpu.d[1] = 17u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w D1,D0 count=17 executes");
    expect_match("roxr.w D1,D0 count=17", &cpu);

    /* roxr.l #8,D0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l #8,D0 executes");
    expect_match("roxr.l #8,D0", &cpu);

    /* roxr.l D1,D0 count=0 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 0u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l D1,D0 count=0 executes");
    expect_match("roxr.l D1,D0 count=0", &cpu);

    /* roxr.l D1,D0 count=63 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 63u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l D1,D0 count=63 executes");
    expect_match("roxr.l D1,D0 count=63", &cpu);

    /* roxr.l D1,D0 count=33 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_L_DN_R_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x12345678u;
    cpu.d[1] = 33u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.l D1,D0 count=33 executes");
    expect_match("roxr.l D1,D0 count=33", &cpu);

    /* roxr.w ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w ai executes");
    expect_match("roxr.w ai", &cpu);

    /* roxr.w pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w pi executes");
    expect_match("roxr.w pi", &cpu);

    /* roxr.w pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w pd executes");
    expect_match("roxr.w pd", &cpu);

    /* roxr.w di */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w di executes");
    expect_match("roxr.w di", &cpu);

    /* roxr.w ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000100u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w ix executes");
    expect_match("roxr.w ix", &cpu);

    /* roxr.w aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w aw executes");
    expect_match("roxr.w aw", &cpu);

    /* roxr.w al */
    opcode = (uint16_t)(AM_CPU_OPCODE_ROXR_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "roxr.w al executes");
    expect_match("roxr.w al", &cpu);

}

/* ---------------------------------------------------------------- */
/* R0344 (batch B10): Table 8-8 Bit Manipulation, all 68 forms.       */
/* The first batch to mix MAXIMUM and EXACT rows. Only `n` is a       */
/* maximum on the six starred Long register forms of BCHG/BCLR/BSET;  */
/* r/w are exact everywhere, which is what this file measures - so    */
/* every one of the 68 rows is a MATCH row, starred or not.           */
/* ---------------------------------------------------------------- */

static void test_match_rows_b10(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b10\n");

    /* bchg dn_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_DN_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg dn_dn executes");
    expect_match("bchg dn_dn", &cpu);

    /* bchg imm_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_DN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_dn executes");
    expect_match("bchg imm_dn", &cpu);

    /* bchg ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_AI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg ai executes");
    expect_match("bchg ai", &cpu);

    /* bchg pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_PI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg pi executes");
    expect_match("bchg pi", &cpu);

    /* bchg pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg pd executes");
    expect_match("bchg pd", &cpu);

    /* bchg di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_DI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg di executes");
    expect_match("bchg di", &cpu);

    /* bchg ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IX_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg ix executes");
    expect_match("bchg ix", &cpu);

    /* bchg aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_AW_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg aw executes");
    expect_match("bchg aw", &cpu);

    /* bchg al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_AL_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg al executes");
    expect_match("bchg al", &cpu);

    /* bchg imm_ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_ai executes");
    expect_match("bchg imm_ai", &cpu);

    /* bchg imm_pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_pi executes");
    expect_match("bchg imm_pi", &cpu);

    /* bchg imm_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_pd executes");
    expect_match("bchg imm_pd", &cpu);

    /* bchg imm_di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_di executes");
    expect_match("bchg imm_di", &cpu);

    /* bchg imm_ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_ix executes");
    expect_match("bchg imm_ix", &cpu);

    /* bchg imm_aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_aw executes");
    expect_match("bchg imm_aw", &cpu);

    /* bchg imm_al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCHG_IMM_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bchg imm_al executes");
    expect_match("bchg imm_al", &cpu);

    /* bclr dn_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_DN_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr dn_dn executes");
    expect_match("bclr dn_dn", &cpu);

    /* bclr imm_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_DN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_dn executes");
    expect_match("bclr imm_dn", &cpu);

    /* bclr ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_AI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr ai executes");
    expect_match("bclr ai", &cpu);

    /* bclr pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_PI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr pi executes");
    expect_match("bclr pi", &cpu);

    /* bclr pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr pd executes");
    expect_match("bclr pd", &cpu);

    /* bclr di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_DI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr di executes");
    expect_match("bclr di", &cpu);

    /* bclr ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IX_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr ix executes");
    expect_match("bclr ix", &cpu);

    /* bclr aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_AW_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr aw executes");
    expect_match("bclr aw", &cpu);

    /* bclr al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_AL_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr al executes");
    expect_match("bclr al", &cpu);

    /* bclr imm_ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_ai executes");
    expect_match("bclr imm_ai", &cpu);

    /* bclr imm_pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_pi executes");
    expect_match("bclr imm_pi", &cpu);

    /* bclr imm_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_pd executes");
    expect_match("bclr imm_pd", &cpu);

    /* bclr imm_di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_di executes");
    expect_match("bclr imm_di", &cpu);

    /* bclr imm_ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_ix executes");
    expect_match("bclr imm_ix", &cpu);

    /* bclr imm_aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_aw executes");
    expect_match("bclr imm_aw", &cpu);

    /* bclr imm_al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BCLR_IMM_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bclr imm_al executes");
    expect_match("bclr imm_al", &cpu);

    /* bset dn_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_DN_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset dn_dn executes");
    expect_match("bset dn_dn", &cpu);

    /* bset imm_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_DN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_dn executes");
    expect_match("bset imm_dn", &cpu);

    /* bset ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_AI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset ai executes");
    expect_match("bset ai", &cpu);

    /* bset pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_PI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset pi executes");
    expect_match("bset pi", &cpu);

    /* bset pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset pd executes");
    expect_match("bset pd", &cpu);

    /* bset di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_DI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset di executes");
    expect_match("bset di", &cpu);

    /* bset ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IX_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset ix executes");
    expect_match("bset ix", &cpu);

    /* bset aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_AW_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset aw executes");
    expect_match("bset aw", &cpu);

    /* bset al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_AL_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset al executes");
    expect_match("bset al", &cpu);

    /* bset imm_ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_ai executes");
    expect_match("bset imm_ai", &cpu);

    /* bset imm_pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_pi executes");
    expect_match("bset imm_pi", &cpu);

    /* bset imm_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_pd executes");
    expect_match("bset imm_pd", &cpu);

    /* bset imm_di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_di executes");
    expect_match("bset imm_di", &cpu);

    /* bset imm_ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_ix executes");
    expect_match("bset imm_ix", &cpu);

    /* bset imm_aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_aw executes");
    expect_match("bset imm_aw", &cpu);

    /* bset imm_al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSET_IMM_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "bset imm_al executes");
    expect_match("bset imm_al", &cpu);

    /* btst dn_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_DN_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst dn_dn executes");
    expect_match("btst dn_dn", &cpu);

    /* btst imm_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_DN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_dn executes");
    expect_match("btst imm_dn", &cpu);

    /* btst ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_AI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst ai executes");
    expect_match("btst ai", &cpu);

    /* btst pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pi executes");
    expect_match("btst pi", &cpu);

    /* btst pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pd executes");
    expect_match("btst pd", &cpu);

    /* btst di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_DI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst di executes");
    expect_match("btst di", &cpu);

    /* btst ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IX_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst ix executes");
    expect_match("btst ix", &cpu);

    /* btst aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_AW_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst aw executes");
    expect_match("btst aw", &cpu);

    /* btst al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_AL_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst al executes");
    expect_match("btst al", &cpu);

    /* btst pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PCDI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pcdi executes");
    expect_match("btst pcdi", &cpu);

    /* btst pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_PCIX_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst pcix executes");
    expect_match("btst pcix", &cpu);

    /* btst imm_ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_ai executes");
    expect_match("btst imm_ai", &cpu);

    /* btst imm_pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pi executes");
    expect_match("btst imm_pi", &cpu);

    /* btst imm_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pd executes");
    expect_match("btst imm_pd", &cpu);

    /* btst imm_di */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_di executes");
    expect_match("btst imm_di", &cpu);

    /* btst imm_ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_ix executes");
    expect_match("btst imm_ix", &cpu);

    /* btst imm_aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_aw executes");
    expect_match("btst imm_aw", &cpu);

    /* btst imm_al */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_al executes");
    expect_match("btst imm_al", &cpu);

    /* btst imm_pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pcdi executes");
    expect_match("btst imm_pcdi", &cpu);

    /* btst imm_pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_BTST_IMM_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "btst imm_pcix executes");
    expect_match("btst imm_pcix", &cpu);

}

/* ---------------------------------------------------------------- */
/* R0345 (batch B11): Table 8-9's remaining rows. The MATCH half -     */
/* BRA.W, BSR.W and every DBcc cell whose documented r/w the model     */
/* really performs (cc true, and cc false with the count not yet       */
/* expired). The three cells that DIVERGE live in the exception-list   */
/* function below, not here.                                           */
/* ---------------------------------------------------------------- */

static void test_match_rows_b11(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b11\n");

    /* BRA.W - word displacement really is read: documented (2/0) matches */
    opcode = (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x00u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BRA.W executes");
    expect_match("BRA.W", &cpu);

    /* BSR.W - documented (2/2) matches */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSR_MATCH | 0x00u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "BSR.W executes");
    expect_match("BSR.W", &cpu);

    /* dbt cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBT_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbt cc true executes");
    expect_match("dbt cc true", &cpu);

    /* dbra branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBRA_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbra branch taken executes");
    expect_match("dbra branch taken", &cpu);

    /* dbhi cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBHI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbhi cc true executes");
    expect_match("dbhi cc true", &cpu);

    /* dbhi branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBHI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbhi branch taken executes");
    expect_match("dbhi branch taken", &cpu);

    /* dbls cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbls cc true executes");
    expect_match("dbls cc true", &cpu);

    /* dbls branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbls branch taken executes");
    expect_match("dbls branch taken", &cpu);

    /* dbcc cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCC_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcc cc true executes");
    expect_match("dbcc cc true", &cpu);

    /* dbcc branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCC_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcc branch taken executes");
    expect_match("dbcc branch taken", &cpu);

    /* dbcs cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcs cc true executes");
    expect_match("dbcs cc true", &cpu);

    /* dbcs branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcs branch taken executes");
    expect_match("dbcs branch taken", &cpu);

    /* dbne cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBNE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbne cc true executes");
    expect_match("dbne cc true", &cpu);

    /* dbne branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBNE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbne branch taken executes");
    expect_match("dbne branch taken", &cpu);

    /* dbeq cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBEQ_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbeq cc true executes");
    expect_match("dbeq cc true", &cpu);

    /* dbeq branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBEQ_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbeq branch taken executes");
    expect_match("dbeq branch taken", &cpu);

    /* dbvc cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVC_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvc cc true executes");
    expect_match("dbvc cc true", &cpu);

    /* dbvc branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVC_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvc branch taken executes");
    expect_match("dbvc branch taken", &cpu);

    /* dbvs cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvs cc true executes");
    expect_match("dbvs cc true", &cpu);

    /* dbvs branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvs branch taken executes");
    expect_match("dbvs branch taken", &cpu);

    /* dbpl cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBPL_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbpl cc true executes");
    expect_match("dbpl cc true", &cpu);

    /* dbpl branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBPL_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbpl branch taken executes");
    expect_match("dbpl branch taken", &cpu);

    /* dbmi cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBMI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbmi cc true executes");
    expect_match("dbmi cc true", &cpu);

    /* dbmi branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBMI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbmi branch taken executes");
    expect_match("dbmi branch taken", &cpu);

    /* dbge cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbge cc true executes");
    expect_match("dbge cc true", &cpu);

    /* dbge branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbge branch taken executes");
    expect_match("dbge branch taken", &cpu);

    /* dblt cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLT_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dblt cc true executes");
    expect_match("dblt cc true", &cpu);

    /* dblt branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLT_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dblt branch taken executes");
    expect_match("dblt branch taken", &cpu);

    /* dbgt cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGT_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbgt cc true executes");
    expect_match("dbgt cc true", &cpu);

    /* dbgt branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGT_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbgt branch taken executes");
    expect_match("dbgt branch taken", &cpu);

    /* dble cc true */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dble cc true executes");
    expect_match("dble cc true", &cpu);

    /* dble branch taken */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000005u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dble branch taken executes");
    expect_match("dble branch taken", &cpu);

}

/* ---------------------------------------------------------------- */
/* R0345: the three NEW exception-list entries. All three are S-1's   */
/* fetch-ahead, the same phenomenon X-P1 already records for Bcc.B -  */
/* which anticipated BRA.B, but conditionally ("if resolver-shared"), */
/* and handle_bra is NOT resolver-shared. Recorded explicitly rather  */
/* than folded into X-P1 by assumption.                               */
/*   X-P8  BRA.B                     documented (2/0), real (1/0)     */
/*   X-P9  BSR.B                     documented (2/2), real (1/2)     */
/*   X-P10 DBcc, counter expired     documented (3/0), real (2/0)     */
/* ---------------------------------------------------------------- */

static void test_conditional_exception_list(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_conditional_exception_list\n");

    /* X-P8: BRA.B carries its displacement in the opcode - no extension word exists */
    opcode = (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x02u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("BRA.B", "X-P8", &cpu, 1u, 0u, 1u);

    /* X-P9: BSR.B, same missing fetch; both stack writes really happen */
    opcode = (uint16_t)(AM_CPU_OPCODE_BSR_MATCH | 0x02u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("BSR.B", "X-P9", &cpu, 1u, 2u, 1u);

    /* dbra counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBRA_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbra counter expired executes");
    expect_recorded_difference("dbra counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbhi counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBHI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbhi counter expired executes");
    expect_recorded_difference("dbhi counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbls counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbls counter expired executes");
    expect_recorded_difference("dbls counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbcc counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCC_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_C);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcc counter expired executes");
    expect_recorded_difference("dbcc counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbcs counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBCS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbcs counter expired executes");
    expect_recorded_difference("dbcs counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbne counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBNE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbne counter expired executes");
    expect_recorded_difference("dbne counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbeq counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBEQ_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbeq counter expired executes");
    expect_recorded_difference("dbeq counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbvc counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVC_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_V);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvc counter expired executes");
    expect_recorded_difference("dbvc counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbvs counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBVS_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbvs counter expired executes");
    expect_recorded_difference("dbvs counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbpl counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBPL_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbpl counter expired executes");
    expect_recorded_difference("dbpl counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbmi counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBMI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbmi counter expired executes");
    expect_recorded_difference("dbmi counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbge counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_N);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbge counter expired executes");
    expect_recorded_difference("dbge counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dblt counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLT_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dblt counter expired executes");
    expect_recorded_difference("dblt counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dbgt counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBGT_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)((uint16_t)AM_CPU_SR_Z);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dbgt counter expired executes");
    expect_recorded_difference("dbgt counter expired", "X-P10", &cpu, 2u, 0u, 1u);

    /* dble counter expired */
    opcode = (uint16_t)(AM_CPU_OPCODE_DBLE_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)(0u);
    cpu.d[0] = 0x00000000u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "dble counter expired executes");
    expect_recorded_difference("dble counter expired", "X-P10", &cpu, 2u, 0u, 1u);

}

/* ---------------------------------------------------------------- */
/* R0346 (batch B12): Table 8-10's JMP/JSR/LEA/PEA rows. 24 of the 28  */
/* forms match their documented r/w exactly; the four that do not are  */
/* in the X-P11 function below, not here.                              */
/* ---------------------------------------------------------------- */

static void test_match_rows_b12(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b12\n");

    /* jmp di */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp di executes");
    expect_match("jmp di", &cpu);

    /* jmp aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp aw executes");
    expect_match("jmp aw", &cpu);

    /* jmp al */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp al executes");
    expect_match("jmp al", &cpu);

    /* jmp pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jmp pcdi executes");
    expect_match("jmp pcdi", &cpu);

    /* jsr di */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr di executes");
    expect_match("jsr di", &cpu);

    /* jsr ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr ix executes");
    expect_match("jsr ix", &cpu);

    /* jsr aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr aw executes");
    expect_match("jsr aw", &cpu);

    /* jsr al */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr al executes");
    expect_match("jsr al", &cpu);

    /* jsr pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr pcdi executes");
    expect_match("jsr pcdi", &cpu);

    /* jsr pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "jsr pcix executes");
    expect_match("jsr pcix", &cpu);

    /* lea ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_AI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea ai executes");
    expect_match("lea ai", &cpu);

    /* lea di */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_DI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea di executes");
    expect_match("lea di", &cpu);

    /* lea ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_IX_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea ix executes");
    expect_match("lea ix", &cpu);

    /* lea aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_AW_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea aw executes");
    expect_match("lea aw", &cpu);

    /* lea al */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_AL_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea al executes");
    expect_match("lea al", &cpu);

    /* lea pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_PCDI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea pcdi executes");
    expect_match("lea pcdi", &cpu);

    /* lea pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_LEA_PCIX_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "lea pcix executes");
    expect_match("lea pcix", &cpu);

    /* pea ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea ai executes");
    expect_match("pea ai", &cpu);

    /* pea di */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea di executes");
    expect_match("pea di", &cpu);

    /* pea ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea ix executes");
    expect_match("pea ix", &cpu);

    /* pea aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea aw executes");
    expect_match("pea aw", &cpu);

    /* pea al */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea al executes");
    expect_match("pea al", &cpu);

    /* pea pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea pcdi executes");
    expect_match("pea pcdi", &cpu);

    /* pea pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_PEA_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "pea pcix executes");
    expect_match("pea pcix", &cpu);

}

/* ---------------------------------------------------------------- */
/* R0346: X-P11 - four Table 8-10 control forms whose documented read */
/* count includes a target prefetch this model does not perform       */
/* (S-1). Uniform -1 read; writes identical.                          */
/* ---------------------------------------------------------------- */

static void test_table_8_10_prefetch_exception_list(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_table_8_10_prefetch_exception_list\n");

    /* jmp ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("jmp ai", "X-P11", &cpu, 1u, 0u, 1u);

    /* jmp ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("jmp ix", "X-P11", &cpu, 2u, 0u, 1u);

    /* jmp pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_JMP_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("jmp pcix", "X-P11", &cpu, 2u, 0u, 1u);

    /* jsr ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_JSR_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.sr = (uint16_t)AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("jsr ai", "X-P11", &cpu, 1u, 2u, 1u);

}

/* ---------------------------------------------------------------- */
/* R0347 (batch B13): MOVEM register-to-memory. Documented r/w match   */
/* the real bus exactly at every mode, size and register count - the   */
/* extra-word read that makes the M->R direction diverge happens only  */
/* on reads, so this direction has nothing to disclose.                */
/* ---------------------------------------------------------------- */

static void test_match_rows_b13(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b13\n");

    /* movem.w re ai n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ai n=1 executes");
    expect_match("movem.w re ai n=1", &cpu);

    /* movem.w re ai n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ai n=8 executes");
    expect_match("movem.w re ai n=8", &cpu);

    /* movem.w re pd n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re pd n=1 executes");
    expect_match("movem.w re pd n=1", &cpu);

    /* movem.w re pd n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re pd n=8 executes");
    expect_match("movem.w re pd n=8", &cpu);

    /* movem.w re di n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re di n=1 executes");
    expect_match("movem.w re di n=1", &cpu);

    /* movem.w re di n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re di n=8 executes");
    expect_match("movem.w re di n=8", &cpu);

    /* movem.w re ix n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ix n=1 executes");
    expect_match("movem.w re ix n=1", &cpu);

    /* movem.w re ix n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re ix n=8 executes");
    expect_match("movem.w re ix n=8", &cpu);

    /* movem.w re aw n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re aw n=1 executes");
    expect_match("movem.w re aw n=1", &cpu);

    /* movem.w re aw n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re aw n=8 executes");
    expect_match("movem.w re aw n=8", &cpu);

    /* movem.w re al n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re al n=1 executes");
    expect_match("movem.w re al n=1", &cpu);

    /* movem.w re al n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_RE_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.w re al n=8 executes");
    expect_match("movem.w re al n=8", &cpu);

    /* movem.l re ai n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ai n=1 executes");
    expect_match("movem.l re ai n=1", &cpu);

    /* movem.l re ai n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ai n=8 executes");
    expect_match("movem.l re ai n=8", &cpu);

    /* movem.l re pd n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re pd n=1 executes");
    expect_match("movem.l re pd n=1", &cpu);

    /* movem.l re pd n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000300u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re pd n=8 executes");
    expect_match("movem.l re pd n=8", &cpu);

    /* movem.l re di n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re di n=1 executes");
    expect_match("movem.l re di n=1", &cpu);

    /* movem.l re di n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re di n=8 executes");
    expect_match("movem.l re di n=8", &cpu);

    /* movem.l re ix n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ix n=1 executes");
    expect_match("movem.l re ix n=1", &cpu);

    /* movem.l re ix n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re ix n=8 executes");
    expect_match("movem.l re ix n=8", &cpu);

    /* movem.l re aw n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re aw n=1 executes");
    expect_match("movem.l re aw n=1", &cpu);

    /* movem.l re aw n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re aw n=8 executes");
    expect_match("movem.l re aw n=8", &cpu);

    /* movem.l re al n=1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re al n=1 executes");
    expect_match("movem.l re al n=1", &cpu);

    /* movem.l re al n=8 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_RE_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movem.l re al n=8 executes");
    expect_match("movem.l re al n=8", &cpu);

}

/* ---------------------------------------------------------------- */
/* R0347: S-3 / X-P12. Every MOVEM memory-to-register form documents  */
/* one read MORE than this model performs, at every mode, size and    */
/* register count. The MC68000's MOVEM M->R reads one word beyond the */
/* last register transferred; movem_{w,l}_er_transfer deliberately do */
/* not. This is a HARDWARE behaviour, not S-1's instruction prefetch, */
/* so it gets its own helper: reusing the S-1 one would print the     */
/* wrong cause, exactly the trap R0340 avoided for TAS's bus lock.    */
/* ---------------------------------------------------------------- */

static void expect_movem_extra_read_difference(const char *form, const am_cpu_t *cpu,
                                               unsigned expected_reads, unsigned expected_writes)
{
    char message[340];

    snprintf(message, sizeof(message),
             "%s: actual (%u/%u) is the expected-actual recorded for X-P12 - exactly 1 fewer read "
             "than the documented (%u/%u). The MC68000 reads one word beyond the last register "
             "transferred on MOVEM memory-to-register; this model does not (S-3). Writes identical",
             form, g_reads, g_writes,
             (unsigned)cpu->last_instruction_timing.r,
             (unsigned)cpu->last_instruction_timing.w);
    CHECK(g_reads == expected_reads
          && g_writes == expected_writes
          && (unsigned)cpu->last_instruction_timing.r == g_reads + 1u
          && (unsigned)cpu->last_instruction_timing.w == g_writes, message);
}

static void test_movem_extra_read_exception_list(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_movem_extra_read_exception_list\n");

    /* movem.w er ai n=1: documented r=3+1*1, real 3 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er ai n=1", &cpu, 3u, 0u);

    /* movem.w er ai n=8: documented r=3+1*8, real 10 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er ai n=8", &cpu, 10u, 0u);

    /* movem.w er pi n=1: documented r=3+1*1, real 3 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er pi n=1", &cpu, 3u, 0u);

    /* movem.w er pi n=8: documented r=3+1*8, real 10 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er pi n=8", &cpu, 10u, 0u);

    /* movem.w er di n=1: documented r=4+1*1, real 4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er di n=1", &cpu, 4u, 0u);

    /* movem.w er di n=8: documented r=4+1*8, real 11 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er di n=8", &cpu, 11u, 0u);

    /* movem.w er ix n=1: documented r=4+1*1, real 4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er ix n=1", &cpu, 4u, 0u);

    /* movem.w er ix n=8: documented r=4+1*8, real 11 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er ix n=8", &cpu, 11u, 0u);

    /* movem.w er aw n=1: documented r=4+1*1, real 4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er aw n=1", &cpu, 4u, 0u);

    /* movem.w er aw n=8: documented r=4+1*8, real 11 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er aw n=8", &cpu, 11u, 0u);

    /* movem.w er al n=1: documented r=5+1*1, real 5 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er al n=1", &cpu, 5u, 0u);

    /* movem.w er al n=8: documented r=5+1*8, real 12 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er al n=8", &cpu, 12u, 0u);

    /* movem.w er pcdi n=1: documented r=4+1*1, real 4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er pcdi n=1", &cpu, 4u, 0u);

    /* movem.w er pcdi n=8: documented r=4+1*8, real 11 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er pcdi n=8", &cpu, 11u, 0u);

    /* movem.w er pcix n=1: documented r=4+1*1, real 4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er pcix n=1", &cpu, 4u, 0u);

    /* movem.w er pcix n=8: documented r=4+1*8, real 11 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.w er pcix n=8", &cpu, 11u, 0u);

    /* movem.l er ai n=1: documented r=3+2*1, real 4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er ai n=1", &cpu, 4u, 0u);

    /* movem.l er ai n=8: documented r=3+2*8, real 18 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er ai n=8", &cpu, 18u, 0u);

    /* movem.l er pi n=1: documented r=3+2*1, real 4 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er pi n=1", &cpu, 4u, 0u);

    /* movem.l er pi n=8: documented r=3+2*8, real 18 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er pi n=8", &cpu, 18u, 0u);

    /* movem.l er di n=1: documented r=4+2*1, real 5 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er di n=1", &cpu, 5u, 0u);

    /* movem.l er di n=8: documented r=4+2*8, real 19 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er di n=8", &cpu, 19u, 0u);

    /* movem.l er ix n=1: documented r=4+2*1, real 5 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er ix n=1", &cpu, 5u, 0u);

    /* movem.l er ix n=8: documented r=4+2*8, real 19 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    cpu.a[0] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er ix n=8", &cpu, 19u, 0u);

    /* movem.l er aw n=1: documented r=4+2*1, real 5 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er aw n=1", &cpu, 5u, 0u);

    /* movem.l er aw n=8: documented r=4+2*8, real 19 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er aw n=8", &cpu, 19u, 0u);

    /* movem.l er al n=1: documented r=5+2*1, real 6 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er al n=1", &cpu, 6u, 0u);

    /* movem.l er al n=8: documented r=5+2*8, real 20 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write32(&memory, 0x00000104u, 0x00000200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er al n=8", &cpu, 20u, 0u);

    /* movem.l er pcdi n=1: documented r=4+2*1, real 5 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er pcdi n=1", &cpu, 5u, 0u);

    /* movem.l er pcdi n=8: documented r=4+2*8, real 19 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0000u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er pcdi n=8", &cpu, 19u, 0u);

    /* movem.l er pcix n=1: documented r=4+2*1, real 5 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0001u);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er pcix n=1", &cpu, 5u, 0u);

    /* movem.l er pcix n=8: documented r=4+2*8, real 19 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FFu);
    am_memory_write16(&memory, 0x00000104u, 0x0800u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_movem_extra_read_difference("movem.l er pcix n=8", &cpu, 19u, 0u);

}

/* ---------------------------------------------------------------- */
/* R0348 (batch B14): Table 8-11 Multiprecision, all 19 forms.        */
/* Every one is a MATCH row - this table's documented figures are     */
/* simply true of the model as written.                               */
/* ---------------------------------------------------------------- */

static void test_match_rows_b14(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b14\n");

    /* abcd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ABCD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "abcd executes");
    expect_match("abcd", &cpu);

    /* abcd_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ABCD_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "abcd_pd executes");
    expect_match("abcd_pd", &cpu);

    /* addx_b */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_B_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_b executes");
    expect_match("addx_b", &cpu);

    /* addx_b_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_B_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_b_pd executes");
    expect_match("addx_b_pd", &cpu);

    /* addx_l */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_L_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_l executes");
    expect_match("addx_l", &cpu);

    /* addx_l_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_L_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_l_pd executes");
    expect_match("addx_l_pd", &cpu);

    /* addx_w */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_W_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_w executes");
    expect_match("addx_w", &cpu);

    /* addx_w_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADDX_W_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "addx_w_pd executes");
    expect_match("addx_w_pd", &cpu);

    /* cmpm_b */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPM_B_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpm_b executes");
    expect_match("cmpm_b", &cpu);

    /* cmpm_l */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPM_L_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpm_l executes");
    expect_match("cmpm_l", &cpu);

    /* cmpm_w */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMPM_W_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "cmpm_w executes");
    expect_match("cmpm_w", &cpu);

    /* sbcd */
    opcode = (uint16_t)(AM_CPU_OPCODE_SBCD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sbcd executes");
    expect_match("sbcd", &cpu);

    /* sbcd_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_SBCD_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "sbcd_pd executes");
    expect_match("sbcd_pd", &cpu);

    /* subx_b */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_B_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_b executes");
    expect_match("subx_b", &cpu);

    /* subx_b_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_B_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_b_pd executes");
    expect_match("subx_b_pd", &cpu);

    /* subx_l */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_L_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_l executes");
    expect_match("subx_l", &cpu);

    /* subx_l_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_L_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_l_pd executes");
    expect_match("subx_l_pd", &cpu);

    /* subx_w */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_W_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_w executes");
    expect_match("subx_w", &cpu);

    /* subx_w_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUBX_W_PD_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "subx_w_pd executes");
    expect_match("subx_w_pd", &cpu);

}

/* ---------------------------------------------------------------- */
/* R0349 (batch B15): Table 8-12's MATCH half - 36 forms whose         */
/* documented r/w the model really performs. MOVE to CCR matches at    */
/* every mode; MOVE to SR does not, and lives in the X-P13 function.   */
/* ---------------------------------------------------------------- */

static void test_match_rows_b15(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b15\n");

    /* chk_w */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w executes");
    expect_match("chk_w", &cpu);

    /* chk_w_ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_ai executes");
    expect_match("chk_w_ai", &cpu);

    /* chk_w_al */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_al executes");
    expect_match("chk_w_al", &cpu);

    /* chk_w_aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_aw executes");
    expect_match("chk_w_aw", &cpu);

    /* chk_w_di */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_di executes");
    expect_match("chk_w_di", &cpu);

    /* chk_w_imm */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_IMM_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_imm executes");
    expect_match("chk_w_imm", &cpu);

    /* chk_w_ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_ix executes");
    expect_match("chk_w_ix", &cpu);

    /* chk_w_pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pcdi executes");
    expect_match("chk_w_pcdi", &cpu);

    /* chk_w_pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pcix executes");
    expect_match("chk_w_pcix", &cpu);

    /* chk_w_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pd executes");
    expect_match("chk_w_pd", &cpu);

    /* chk_w_pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_CHK_W_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "chk_w_pi executes");
    expect_match("chk_w_pi", &cpu);

    /* exg_aa */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXG_AA_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "exg_aa executes");
    expect_match("exg_aa", &cpu);

    /* exg_da */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXG_DA_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "exg_da executes");
    expect_match("exg_da", &cpu);

    /* exg_dd */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXG_DD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "exg_dd executes");
    expect_match("exg_dd", &cpu);

    /* ext_l */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXT_L_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ext_l executes");
    expect_match("ext_l", &cpu);

    /* ext_w */
    opcode = (uint16_t)(AM_CPU_OPCODE_EXT_W_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "ext_w executes");
    expect_match("ext_w", &cpu);

    /* link */
    opcode = (uint16_t)(AM_CPU_OPCODE_LINK_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "link executes");
    expect_match("link", &cpu);

    /* move_an_usp */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_AN_USP_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_an_usp executes");
    expect_match("move_an_usp", &cpu);

    /* move_ccr_ai */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_ai executes");
    expect_match("move_ccr_ai", &cpu);

    /* move_ccr_al */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_al executes");
    expect_match("move_ccr_al", &cpu);

    /* move_ccr_an */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_an executes");
    expect_match("move_ccr_an", &cpu);

    /* move_ccr_aw */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_aw executes");
    expect_match("move_ccr_aw", &cpu);

    /* move_ccr_di */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_di executes");
    expect_match("move_ccr_di", &cpu);

    /* move_ccr_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_DN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_dn executes");
    expect_match("move_ccr_dn", &cpu);

    /* move_ccr_imm */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_IMM_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_imm executes");
    expect_match("move_ccr_imm", &cpu);

    /* move_ccr_ix */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_ix executes");
    expect_match("move_ccr_ix", &cpu);

    /* move_ccr_pcdi */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pcdi executes");
    expect_match("move_ccr_pcdi", &cpu);

    /* move_ccr_pcix */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pcix executes");
    expect_match("move_ccr_pcix", &cpu);

    /* move_ccr_pd */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pd executes");
    expect_match("move_ccr_pd", &cpu);

    /* move_ccr_pi */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_CCR_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_ccr_pi executes");
    expect_match("move_ccr_pi", &cpu);

    /* move_sr_dest_dn */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_DN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_sr_dest_dn executes");
    expect_match("move_sr_dest_dn", &cpu);

    /* move_usp_an */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_USP_AN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "move_usp_an executes");
    expect_match("move_usp_an", &cpu);

    /* reset */
    opcode = (uint16_t)(AM_CPU_OPCODE_RESET_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "reset executes");
    expect_match("reset", &cpu);

    /* swap */
    opcode = (uint16_t)(AM_CPU_OPCODE_SWAP_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "swap executes");
    expect_match("swap", &cpu);

    /* trapv */
    opcode = (uint16_t)(AM_CPU_OPCODE_TRAPV_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "trapv executes");
    expect_match("trapv", &cpu);

    /* unlk */
    opcode = (uint16_t)(AM_CPU_OPCODE_UNLK_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "unlk executes");
    expect_match("unlk", &cpu);

    /* ILLEGAL: its own cost is Table 8-14's Illegal Instruction entry
     * 34(4/3), published centrally - the SAME code path and the SAME
     * cell X-P2 already records for TRAP #n, so the -1 read there is
     * the same phenomenon rather than a new one. The entry-level
     * exception-list rows are about the entry sequence, not about which
     * instruction triggered it. */
    opcode = (uint16_t)AM_CPU_OPCODE_ILLEGAL_MATCH;
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 4u * 4u, 0x00000280u);
    cpu.ssp = 0x00000300u;
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("ILLEGAL", "X-P2 (same central entry)", &cpu, 3u, 3u, 1u);

}

/* ---------------------------------------------------------------- */
/* R0349: X-P13 - 21 Table 8-12 forms whose documented read count     */
/* includes a prefetch this model does not perform (S-1). MOVE to SR  */
/* at every mode, the six ANDI/EORI/ORI-to-CCR/SR forms, and the      */
/* RTS/RTE/RTR return family. Uniform -1 read.                        */
/* ---------------------------------------------------------------- */

static void test_miscellaneous_prefetch_exception_list(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_miscellaneous_prefetch_exception_list\n");

    /* andi_b_ccr: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ANDI_B_CCR_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("andi_b_ccr", "X-P13", &cpu, 2u, 0u, 1u);

    /* andi_w_sr: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ANDI_W_SR_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("andi_w_sr", "X-P13", &cpu, 2u, 0u, 1u);

    /* eori_b_ccr: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_EORI_B_CCR_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("eori_b_ccr", "X-P13", &cpu, 2u, 0u, 1u);

    /* eori_w_sr: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_EORI_W_SR_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("eori_w_sr", "X-P13", &cpu, 2u, 0u, 1u);

    /* move_sr_ai: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_ai", "X-P13", &cpu, 2u, 0u, 1u);

    /* move_sr_al: documented (5/0), real (4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_al", "X-P13", &cpu, 4u, 0u, 1u);

    /* move_sr_an: documented (2/0), real (1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_an", "X-P13", &cpu, 1u, 0u, 1u);

    /* move_sr_aw: documented (4/0), real (3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_aw", "X-P13", &cpu, 3u, 0u, 1u);

    /* move_sr_di: documented (4/0), real (3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_di", "X-P13", &cpu, 3u, 0u, 1u);

    /* move_sr_dn: documented (2/0), real (1/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DN_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_dn", "X-P13", &cpu, 1u, 0u, 1u);

    /* move_sr_imm: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_imm", "X-P13", &cpu, 2u, 0u, 1u);

    /* move_sr_ix: documented (4/0), real (3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_ix", "X-P13", &cpu, 3u, 0u, 1u);

    /* move_sr_pcdi: documented (4/0), real (3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PCDI_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_pcdi", "X-P13", &cpu, 3u, 0u, 1u);

    /* move_sr_pcix: documented (4/0), real (3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PCIX_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_pcix", "X-P13", &cpu, 3u, 0u, 1u);

    /* move_sr_pd: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_pd", "X-P13", &cpu, 2u, 0u, 1u);

    /* move_sr_pi: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("move_sr_pi", "X-P13", &cpu, 2u, 0u, 1u);

    /* ori_b_ccr: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ORI_B_CCR_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("ori_b_ccr", "X-P13", &cpu, 2u, 0u, 1u);

    /* ori_w_sr: documented (3/0), real (2/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_ORI_W_SR_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("ori_w_sr", "X-P13", &cpu, 2u, 0u, 1u);

    /* rte: documented (5/0), real (4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_RTE_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("rte", "X-P13", &cpu, 4u, 0u, 1u);

    /* rtr: documented (5/0), real (4/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_RTR_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("rtr", "X-P13", &cpu, 4u, 0u, 1u);

    /* rts: documented (4/0), real (3/0) */
    opcode = (uint16_t)(AM_CPU_OPCODE_RTS_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    am_memory_write32(&memory, 0x00000300u, 0x00000180u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("rts", "X-P13", &cpu, 3u, 0u, 1u);

}

/* ---------------------------------------------------------------- */
/* X-P14 / S-4 - REGISTERED BY R0349, CLOSED BY R0379.                */
/*                                                                    */
/* R0349 found that MOVE from SR to memory documents 8(1/1) - the     */
/* read-modify-write shape CLR shares - while handle_move_sr_dest_*   */
/* wrote WITHOUT reading the destination, unlike handle_clr_* which   */
/* deliberately did. It registered the inconsistency and did not      */
/* repair it.                                                         */
/*                                                                    */
/* R0379 repairs it. The seven memory forms now perform the           */
/* destination read, so the model's actual access counts EQUAL its    */
/* published cells and the deviation is gone.                         */
/*                                                                    */
/* Grounds, from the Authorized source and not from a corpus:         */
/* Table 8-12 gives the memory form 8(1/1)+, and Table 8-1 states an  */
/* effective address time "includes fetching any extension words,     */
/* computing the address, and fetching the memory operand" - so the   */
/* second read in the composed cell IS that fetch. Corroborated at    */
/* 1118 of 1118 in the R0367 corpus's transaction logs, and by CLR    */
/* having done it all along.                                          */
/*                                                                    */
/* Manifest Sec 24.2 redefinition: the helper below asserted the      */
/* DEVIATION. It now asserts EQUALITY, in place and positively.       */
/* ---------------------------------------------------------------- */

static void expect_move_from_sr_missing_read(const char *form, const am_cpu_t *cpu,
                                             unsigned expected_reads, unsigned expected_writes)
{
    char message[360];

    /* R0379: `expected_reads` is the count R0349 recorded as the DEVIANT
     * one, so the equality now asserted is against expected_reads + 1 -
     * the documented count the published cell always claimed. The
     * parameter is left as R0349 wrote it so the two releases can be read
     * against each other. */
    snprintf(message, sizeof(message),
             "%s: performs (%u/%u), which EQUALS the documented (%u/%u) - X-P14 closed by R0379. "
             "MOVE from SR to memory reads its destination before writing it, as Table 8-12's "
             "8(1/1)+ composed with Table 8-1's operand fetch requires, and as CLR always did",
             form, g_reads, g_writes,
             (unsigned)cpu->last_instruction_timing.r,
             (unsigned)cpu->last_instruction_timing.w);
    CHECK(g_reads == expected_reads + 1u
          && g_writes == expected_writes
          && (unsigned)cpu->last_instruction_timing.r == g_reads
          && (unsigned)cpu->last_instruction_timing.w == g_writes, message);
}

static void test_move_from_sr_missing_read_exception_list(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_move_from_sr_missing_read_exception_list\n");

    /* move_sr_dest_ai: documented (2/1), real (1/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_move_from_sr_missing_read("move_sr_dest_ai", &cpu, 1u, 1u);

    /* move_sr_dest_al: documented (4/1), real (3/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AL_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_move_from_sr_missing_read("move_sr_dest_al", &cpu, 3u, 1u);

    /* move_sr_dest_aw: documented (3/1), real (2/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_AW_MATCH);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_move_from_sr_missing_read("move_sr_dest_aw", &cpu, 2u, 1u);

    /* move_sr_dest_di: documented (3/1), real (2/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_DI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_move_from_sr_missing_read("move_sr_dest_di", &cpu, 2u, 1u);

    /* move_sr_dest_ix: documented (3/1), real (2/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_IX_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0800u);
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_move_from_sr_missing_read("move_sr_dest_ix", &cpu, 2u, 1u);

    /* move_sr_dest_pd: documented (2/1), real (1/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_PD_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_move_from_sr_missing_read("move_sr_dest_pd", &cpu, 1u, 1u);

    /* move_sr_dest_pi: documented (2/1), real (1/1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_SR_DEST_PI_MATCH | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[0] = 0x00000200u;
    cpu.ssp = 0x00000300u;
    cpu.usp = 0x00000300u;
    am_memory_write16(&memory, 0x00000300u, 0x2000u);
    am_memory_write32(&memory, 0x00000302u, 0x00000180u);
    am_memory_write32(&memory, 0x00000200u, 0x00000180u);
    cpu.sr = (uint16_t)(cpu.sr | AM_CPU_SR_SUPERVISOR);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_move_from_sr_missing_read("move_sr_dest_pi", &cpu, 1u, 1u);

}

/* ---------------------------------------------------------------- */
/* R0350 (batch B16): Table 8-13 MOVEP, all four forms. MOVEP's        */
/* documented counts are BYTE counts, unlike every other Section 8     */
/* table; the model performs exactly them, so all four are MATCH rows. */
/* ---------------------------------------------------------------- */

static void test_match_rows_b16(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_b16\n");

    /* movep_l_er */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_L_ER_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_l_er executes");
    expect_match("movep_l_er", &cpu);

    /* movep_l_re */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_L_RE_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_l_re executes");
    expect_match("movep_l_re", &cpu);

    /* movep_w_er */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_W_ER_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_w_er executes");
    expect_match("movep_w_er", &cpu);

    /* movep_w_re */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVEP_W_RE_MATCH | (0u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u); /* displacement */
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "movep_w_re executes");
    expect_match("movep_w_re", &cpu);

}

static void test_stop_matches_its_own_convention(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};

    printf("test_stop_matches_its_own_convention\n");
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_STOP_MATCH);
    am_memory_write16(&memory, 0x00000102u, 0x2700u);
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);

    CHECK(g_reads == 0u && g_writes == 0u
          && (unsigned)cpu.last_instruction_timing.r == g_reads
          && (unsigned)cpu.last_instruction_timing.w == g_writes,
          "*** STOP, supervisor mode: ZERO real bus reads now - X-C1 DISCHARGED (R0425, "
          "ADR-0035). Both of STOP's words were prefetched by predecessors (opcode from the "
          "lookahead, immediate via the overlay-aware no-bus prefetch read) and STOP prefetches "
          "nothing (it halts), so it matches the PRINTED Table 8-12 cell 4(0/0) EXACTLY - the "
          "8(2/0) convention S-1 forced is retired");
}

/* ---------------------------------------------------------------- */
/* Exception-list rows: actual differs, by the recorded amount       */
/* ---------------------------------------------------------------- */

static void test_exception_list_rows(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_exception_list_rows\n");

    /* X-P1: Bcc byte displacement, branch TAKEN. Documented 10(2/0);
     * the second read is the target fetch hardware performs ahead. */
    seed_instruction(&cpu, &memory, 0x00000100u,
                     (uint16_t)(AM_CPU_OPCODE_BEQ_MATCH | 0x02u));
    cpu.sr = AM_CPU_SR_Z;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("Bcc.B taken", "X-P1", &cpu, 1u, 0u, 1u);

    /* X-P2: TRAP #3. Documented 34(4/3); the missing read is the
     * handler's own first-instruction fetch Table 8-14 counts. */
    seed_instruction(&cpu, &memory, 0x00000100u,
                     (uint16_t)(AM_CPU_OPCODE_TRAP_MATCH | 3u));
    am_memory_write32(&memory, 35u * 4u, 0x00000280u);
    cpu.ssp = 0x00000300u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("TRAP #n", "X-P2", &cpu, 3u, 3u, 1u);

    /* X-P3: Privilege Violation entry, reached through STOP in user
     * mode. */
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_STOP_MATCH);
    am_memory_write32(&memory, 8u * 4u, 0x00000280u);
    cpu.sr = 0u;
    cpu.ssp = 0x00000300u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("Privilege Violation entry, STOP in user mode", "X-P3",
                               &cpu, 3u, 3u, 1u);

    /* X-P4: Divide by Zero entry, reached through DIVU's Dn form. */
    opcode = (uint16_t)(AM_CPU_OPCODE_DIVU_W_MATCH | (0u << 9) | 1u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 5u * 4u, 0x00000280u);
    cpu.d[0] = 0x00000064u;
    cpu.d[1] = 0x00000000u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("Divide by Zero entry, DIVU.W Dn,Dn", "X-P4", &cpu, 3u, 3u, 1u);

    /* X-P5: Address Error entry on a DATA access - MOVE.W (An),Dn with
     * an odd An. Seven word writes: the Group 0 frame is 14 bytes. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 3u * 4u, 0x00000280u);
    cpu.a[0] = 0x00000201u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("Address Error entry, data access", "X-P5", &cpu, 3u, 7u, 1u);

    /* X-P6: Address Error entry on the instruction FETCH - an odd pc.
     * Two reads missing, not one: the faulting fetch itself is never
     * performed, because the alignment check precedes it. */
    am_cpu_init(&cpu);
    am_memory_init(&memory);
    am_memory_write32(&memory, 3u * 4u, 0x00000280u);
    cpu.pc = 0x00000101u;
    cpu.sr = AM_CPU_SR_SUPERVISOR;
    cpu.ssp = 0x00000300u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_recorded_difference("Address Error entry, instruction fetch at an odd pc", "X-P6",
                               &cpu, 2u, 7u, 2u);
}

/* ---------------------------------------------------------------- */
/* The campaign's baseline discipline                                */
/* ---------------------------------------------------------------- */

static void test_the_last_placeholder_now_matches(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    char message[256];

    printf("test_the_last_placeholder_now_matches\n");
    /* R0351 REWRITE. This test used to MEASURE an un-attached form and
     * deliberately assert nothing about its documented cell, because
     * none existed. MULU.W (A0),D0 was the sixth and last such
     * placeholder; R0351 attached Table 8-4's starred residue and with
     * it the last gated-0 row, so the measurement can now be checked
     * against a real published figure instead of merely recorded.
     *
     * That is the whole campaign in one assertion: a form that for
     * twenty-five Releases could only be measured is now measured AND
     * compared. */
    seed_instruction(&cpu, &memory, 0x00000100u,
                     (uint16_t)(AM_CPU_OPCODE_MULU_W_AI_MATCH | 0u));
    cpu.a[0] = 0x00000200u;
    counters_reset();
    CHECK(am_cpu_execute_instruction(&cpu, &memory) == AM_OK, "MULU.W (A0),D0 executes");
    snprintf(message, sizeof(message),
             "MULU.W (A0),D0 performs (%u/%u) actual word bus cycles", g_reads, g_writes);
    CHECK(g_reads >= 1u, message);
    expect_match("MULU.W (A0),D0", &cpu);
}


/*
 * R0360 note (the MOVE-matrix real-code slice): the eleven forms the
 * first real compiled 68000 binaries (R0359) proved missing, measured
 * against their published cells on the same --wrap instrument every
 * batch above uses. The register-only forms are pure MATCH rows; the
 * memory forms carry the S-1 fetch-ahead difference the exception
 * list has recorded since R0326, and are asserted through the same
 * expect_recorded_difference helper for exactly that reason.
 */
static void test_match_rows_r0360(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_r0360\n");

    /* MOVE.L A2,D1 - register to register: opcode fetch only. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AN_DN_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[2] = 0x00001234u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L An,Dn", &cpu);

    /* ADD.L A2,D1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_ADD_L_AN_DN_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[2] = 7u;
    cpu.d[1] = 9u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("ADD.L An,Dn", &cpu);

    /* SUB.L A2,D1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_SUB_L_AN_DN_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[2] = 4u;
    cpu.d[1] = 9u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("SUB.L An,Dn", &cpu);

    /* CMP.L A2,D1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_CMP_L_AN_DN_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[2] = 4u;
    cpu.d[1] = 9u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("CMP.L An,Dn", &cpu);

    /* MOVE.L A2,-(A1) - one 32-bit store (two write cycles), opcode
     * fetch only on the read side. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AN_PD_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[1] = 0x00000304u;
    cpu.a[2] = 0x0BADF00Du;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L An,-(An)", &cpu);

    /* MOVE.L (A2)+,(A1)+ - two read cycles for the operand plus the
     * opcode fetch, two write cycles. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_PI_PI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000200u, 0xC0FFEE00u);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An)+,(An)+", &cpu);

    /* MOVE.L #imm,-(An) - the documented cell counts three reads
     * (opcode + two immediate words); the model performs exactly
     * those, because the immediate IS read as a 32-bit access. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_IMM_PD_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x11223344u);
    cpu.a[1] = 0x00000304u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L #imm,-(An)", &cpu);

    /* MOVE.L #imm,(xxx).W - opcode + two immediate words + one
     * address word on the read side, one 32-bit store. */
    seed_instruction(&cpu, &memory, 0x00000100u, AM_CPU_OPCODE_MOVE_L_IMM_AW_MATCH);
    am_memory_write32(&memory, 0x00000102u, 0x55667788u);
    am_memory_write16(&memory, 0x00000106u, 0x0200u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L #imm,(xxx).W", &cpu);
}

/*
 * R0361 note (the generic effective-address layer): test_match_rows_r0361
 * extends the same file and the same --wrap instrument with the MOVE
 * batch ADR-0017 Decision 7 requires. The instrument validates r and w
 * only and is structurally BLIND to n, which is why the ADR pairs it
 * with three transcription cross-checks; what it can do, and what no
 * other instrument does, is confirm that the ONE shared code path now
 * serving 280 forms really performs the bus cycles the tables claim.
 *
 * The batch reaches EVERY source mode (against a memory destination, so
 * the source's own cycles are never the only ones), EVERY destination
 * mode (against a memory source, likewise), and BOTH memory-to-memory
 * extremes: the cheapest, MOVE.B (An),(An), and the most expensive form
 * in the whole matrix, MOVE.L (xxx).L,(xxx).L at 36(7/2).
 *
 * The one form deliberately absent is MOVE.L (d16,PC),(xxx).L: it
 * publishes UNAVAILABLE under its ADR-0014 Decision 5 quarantine, so
 * there is no documented count for the instrument to match. It is
 * asserted, as UNAVAILABLE, in test_cpu_timing_move.c.
 */
static void test_match_rows_r0361(void)
{
    am_cpu_t cpu = {0};
    am_memory_t memory = {0};
    uint16_t opcode;

    printf("test_match_rows_r0361\n");

    /* ---- every SOURCE mode, into the (A1) memory destination ---- */

    /* MOVE.L D0,(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH | (1u << 9) | 0u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.d[0] = 0x11223344u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L Dn,(An)", &cpu);

    /* MOVE.L A2,(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AN_AI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    cpu.a[2] = 0x11223344u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L An,(An)", &cpu);

    /* MOVE.L (A2),(A1) - the memory-to-memory long form. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_AI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),(An)", &cpu);

    /* MOVE.L (A2)+,(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_PI_AI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An)+,(An)", &cpu);

    /* MOVE.L -(A2),(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_PD_AI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000204u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L -(An),(An)", &cpu);

    /* MOVE.L (d16,A2),(A1) - displacement 0. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_DI_AI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (d16,An),(An)", &cpu);

    /* MOVE.L (d8,A2,D2.W),(A1) - index D2 = 0, displacement 0. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_IX_AI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x2000u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.d[2] = 0u;
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (d8,An,Xn),(An)", &cpu);

    /* MOVE.L (xxx).W,(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AW_AI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0200u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (xxx).W,(An)", &cpu);

    /* MOVE.L (xxx).L,(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AL_AI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (xxx).L,(An)", &cpu);

    /* MOVE.L (d16,PC),(A1) - base is the extension word's own address. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_PCDI_AI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x00FEu); /* 0x102 + 0xFE = 0x200 */
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (d16,PC),(An)", &cpu);

    /* MOVE.L (d8,PC,D3.L),(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_PCIX_AI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x3800u); /* index D3, long, disp 0 */
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.d[3] = 0x000000FEu;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (d8,PC,Xn),(An)", &cpu);

    /* MOVE.L #imm,(A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_IMM_AI_MATCH | (1u << 9));
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x11223344u);
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L #imm,(An)", &cpu);

    /* ---- every DESTINATION mode, from the (A2) memory source ---- */

    /* MOVE.L (A2),D1 */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_DN_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),Dn", &cpu);

    /* MOVE.L (A2),(A1)+ */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_PI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),(An)+", &cpu);

    /* MOVE.L (A2),-(A1) - the destination predecrement, charged as (An)
     * rather than as the source-side -(An) it looks like. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_PD_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000284u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),-(An)", &cpu);

    /* MOVE.L (A2),(d16,A1) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_DI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0000u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),(d16,An)", &cpu);

    /* MOVE.L (A2),(d8,A1,D2.W) */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_IX_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x2000u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.d[2] = 0u;
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),(d8,An,Xn)", &cpu);

    /* MOVE.L (A2),(xxx).W */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_AW_MATCH | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write16(&memory, 0x00000102u, 0x0280u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),(xxx).W", &cpu);

    /* MOVE.L (A2),(xxx).L */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_L_AI_AL_MATCH | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000280u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    cpu.a[2] = 0x00000200u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (An),(xxx).L", &cpu);

    /* ---- the two memory-to-memory extremes ---- */

    /* MOVE.B (A2),(A1) - the cheapest memory-to-memory form, 12(2/1),
     * and a byte access on BOTH sides: no alignment wrapper anywhere. */
    opcode = (uint16_t)(AM_CPU_OPCODE_MOVE_B_AI_AI_MATCH | (1u << 9) | 2u);
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write8(&memory, 0x00000200u, 0x5Au);
    cpu.a[2] = 0x00000200u;
    cpu.a[1] = 0x00000280u;
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.B (An),(An)", &cpu);

    /* MOVE.L (xxx).L,(xxx).L - the most expensive cell in the matrix,
     * 36(7/2): opcode 1 + source address 2 + source long 2 = 5 reads
     * plus the destination's own 2 address words, and 2 writes. */
    opcode = AM_CPU_OPCODE_MOVE_L_AL_AL_MATCH;
    seed_instruction(&cpu, &memory, 0x00000100u, opcode);
    am_memory_write32(&memory, 0x00000102u, 0x00000200u);
    am_memory_write32(&memory, 0x00000106u, 0x00000280u);
    am_memory_write32(&memory, 0x00000200u, 0x11223344u);
    counters_reset();
    am_cpu_execute_instruction(&cpu, &memory);
    expect_match("MOVE.L (xxx).L,(xxx).L", &cpu);
}

int main(void)
{
    printf("=== Aminds R0326 CPU Instruction Timing - actual access-count cross-check ===\n\n");

    test_the_harness_counts_word_equivalents();
    test_match_rows();
    test_match_rows_b1();
    test_match_rows_b2();
    test_match_rows_b3();
    test_match_rows_b4();
    test_match_rows_b5();
    test_match_rows_b6();
    test_match_rows_b7();
    test_match_rows_b7b();
    test_match_rows_b7c();
    test_match_rows_b7d();
    test_match_rows_b7e();
    test_match_rows_b8();
    test_match_rows_b8b();
    test_match_rows_b8c();
    test_tas_indivisible_lock_exception_list();
    test_match_rows_b8d();
    test_match_rows_b8e();
    test_match_rows_b9();
    test_match_rows_b10();
    test_match_rows_b11();
    test_conditional_exception_list();
    test_match_rows_b12();
    test_table_8_10_prefetch_exception_list();
    test_match_rows_b13();
    test_movem_extra_read_exception_list();
    test_match_rows_b14();
    test_match_rows_b15();
    test_miscellaneous_prefetch_exception_list();
    test_move_from_sr_missing_read_exception_list();
    test_match_rows_b16();
    test_match_rows_r0360();
    test_match_rows_r0361();
    test_stop_matches_its_own_convention();
    test_exception_list_rows();
    test_the_last_placeholder_now_matches();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
