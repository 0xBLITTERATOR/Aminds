/*
 * test_machine_boundary_poll.c
 *
 * Host-Side Automated Validation for R0353 - Machine Timing: Boundary
 * Poll, Clause (ii), the STOP State, X-C7. Same tiny, dependency-free
 * [PASS]/[FAIL] style as every other test file in this project.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0353_Machine_Timing_Boundary_Poll_Stop/specs/validation_strategy.md
 * and the binding numbers in that folder's boundary_poll_stop_semantics.md
 * Sec 6. Where a number below is the specification's rather than the
 * implementation's it is named as such.
 *
 * What is under test:
 *
 *   - am_chipset_ipl: the level the chipset PRESENTS on IPL2-IPL0
 *     (F-11's semantics - the request IS the level being held).
 *     R0407 MIGRATION (ADR-0023 D4): this used to read "a placeholder
 *     value until Paula; tests drive it as deterministic interface
 *     state", and that is no longer true - `ipl` is DERIVED from
 *     INTENA/INTREQ and Paula is its only author. The deterministic
 *     interface state a test may drive is bus.external_ipl, the
 *     expansion connector's own drive of the same three wires
 *     (rkm_0305), which the poll composes with Paula's level under
 *     convention CC-9. The fifteen `m.chipset.ipl = N` sites in this
 *     file became `m.bus.external_ipl = N`; the SEMANTICS of every
 *     assertion below are unchanged - present a level, observe the
 *     poll - which is why the migration is a rename and not a
 *     rewrite.
 *   - am_machine_step's COMPLETE three-clause definition (ADR-0013
 *     Decision 2, ADR-0015 Decisions 10/11): the boundary poll at the
 *     step's start (H-7's convention, for chipset events - R0563, ADR-0023 A2: a register write's change is sampled per CC-41),
 *     clause (ii) as a whole step,
 *     clause (i)'s one CCK for a stopped CPU, clause (iii) unchanged.
 *   - The STOP state as real CPU execution state: set by handle_stop,
 *     cleared by am_cpu_request_autovector_interrupt on a taken entry,
 *     never written by the machine loop (ADR-0015 Decision 10, union
 *     item 13). ADR-0012's two halves - a stopped state and a polling
 *     loop - land together, in this one Release.
 *   - X-C7 (as R0353 wrote it): the autovectored interrupt entry
 *     publishes Table 8-14's Interrupt row 44(5/3) AS PRINTED, kind
 *     CONVENTION, with its four-clock-acknowledge footnote disclosed and
 *     H-6 still open.
 *
 *     R0451 REVISION (ADR-0024 Amendment A1, ratified by Francesco
 *     2026-09-11; disclosed, ONE cause). The entry now PERFORMS the
 *     interrupt acknowledge, as one E-synchronized CPU-space word cycle
 *     at its start (convention C-IA1), so the cell is published EXACT:
 *     X-C7 is DISCHARGED and H-6 repaid. The entry's charge is the
 *     documented 22 CCK with the acknowledge's E wait and the vector
 *     read's H-3 parity CCK on top: 20 + dur + slot wait. Fourteen
 *     assertions of the two live suites change their expected value or
 *     kind - thirteen in this file, one in test_cpu_timing_exposure.c -
 *     and three premise checks here keep their conditions and are
 *     re-narrated (A1.2.6). Every new expected value is COMPUTED BELOW
 *     FROM THE RULE (a1_iack_dur, a1_slot_wait, a1_entry_cck), never
 *     copied from observed output. R0353's frozen record is untouched
 *     (Manifest Sec 36.2): this is the live regression suite it
 *     contributed, revised by the release that approved the change.
 *   - Level-7 EDGE sensitivity (NMI) against the level-sensitivity of
 *     levels 1-6, using the bus's own prev_ipl sample history.
 *   - The R0324-style structural confirmation ADR-0013 Decisions 5/6
 *     owe against the IMPLEMENTED bus path: the pushed SR is the
 *     pre-entry copy, mask included, read back from storage after a
 *     wired, timed, taken entry.
 *
 * NOT covered here, deliberately and by R0353's own scope boundary:
 * any real interrupt SOURCE (Paula's INTENA/INTREQ are a second,
 * independent masking layer, upstream of the SR mask - they arrived
 * with R0407 and are covered by test_machine_interrupts.c, which this
 * file deliberately does not duplicate); the E-clock model (H-6 open,
 * deferred to the milestone that must build one anyway for CIA
 * accesses - R0451: built by R0408 for the CIAs, applied to the
 * acknowledge by ADR-0024 A1; its own properties are
 * test_iack_esync.c's, and this file asserts only the entry totals it
 * changes); trace; exception priority arbitration beyond the trivial
 * boundary case (R0407 checked that trigger and did not trip it - there
 * is still only one boundary-pending source).
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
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

/* The machine's documented reset end state (ADR-0015 Decision 9, and
 * Decision 4's NORMATIVE worked example): Table 8-14's RESET row is
 * 40(6/0), so reset ends at CCK 20 on slot 20 - an EVEN, CPU-eligible
 * slot. R0352 asserts this; it is a precondition here. */
#define RESET_END_CCK   20u

/* Where this file's seeded programs live, and the initial SSP they are
 * reset with. Both are inside the 512 KiB chip window (ADR-0016) with room
 * for the 6-byte interrupt frame. */
#define PROGRAM_BASE    0x00000100u
#define INITIAL_SSP     0x00000300u
#define HANDLER_BASE    0x00000280u

/*
 * X-C7, the numbered convention this Release attaches (ADR-0015
 * Decision 10): Table 8-14's Interrupt row, 44(5/3), AS PRINTED. 44
 * clock periods is 22 CCK at ADR-0013 Decision 1's exact 2 clocks per
 * colour clock.
 *
 * R0451 (ADR-0024 A1): X-C7 is DISCHARGED - the same printed cell is
 * now published EXACT. The names are kept: they name the cell R0353
 * attached, and the number X-C7 is not reused. X_C7_TOTAL_CCK is the
 * DOCUMENTED total and no longer the entry's charge, which is
 * a1_entry_cck() below.
 */
#define X_C7_PUBLISHED_N   44u
#define X_C7_PUBLISHED_R   5u
#define X_C7_PUBLISHED_W   3u
#define X_C7_TOTAL_CCK     22u

/*
 * The REAL bus traffic of a wired entry, verified against the body of
 * am_cpu_raise_exception rather than assumed (specification Sec 6).
 * R0353 counted five granted word cycles, 10 CCK, and a boundary
 * remainder of 22 - 10 = 12 CCK: the vector read32 (2), the pc push32
 * (2) and the sr push16 (1).
 *
 * R0451 (ADR-0024 A1): SIX. The acknowledge comes first - one ESYNC
 * word cycle performed by am_cpu_request_autovector_interrupt before it
 * composes am_cpu_raise_exception - so the NOMINAL granted time, which
 * the boundary subtracts at 2 CCK per granted cycle, is 12 CCK and the
 * remainder is 22 - 12 = 10 CCK. The REAL bus time is no longer a
 * constant: the acknowledge lasts dur CCK, and the vector read after it
 * may pay one parity CCK - a1_entry_real_bus_cck() below.
 */
#define ENTRY_GRANTED_WORD_CYCLES  6u
#define ENTRY_GRANTED_CCK          12u
#define ENTRY_REMAINDER_CCK        10u

/* The real (r/w) split of those six cycles: three reads (R0451: the
 * acknowledge and the vector read's two; R0353's value was 2), three
 * writes. */
#define ENTRY_REAL_READS   3u
#define ENTRY_REAL_WRITES  3u

/* NOP is Table 8-12's 4(1/0): one word cycle, 2 CCK from an even
 * boundary. Named for the chained derivations below (R0451). */
#define NOP_STEP_CCK   2u

/*
 * R0451 (ADR-0024 Amendment A1, A1.2.6) - THE RULE the entry's expected
 * values are derived from, inside this test and never from observed
 * output:
 *
 *   - dur: the acknowledge is an ESYNC cycle starting AT the boundary
 *     (convention C-IA1), so it lasts 5 + ((5 - cck % 5) % 5) CCK -
 *     ADR-0024 D2's cost function, in its one C-safe spelling;
 *   - the slot wait: the chip-RAM vector read that follows pays one H-3
 *     parity CCK iff the ANCHOR's hpos is ODD, as cpu_slot_is_eligible
 *     decides (even hpos = CPU-eligible). It is taken from hpos, never
 *     from cck parity: a PAL line is 227 CCK, so the two differ on every
 *     odd line;
 *   - the entry: the documented 22 CCK with the acknowledge's nominal
 *     2 replaced by its real dur, plus the slot wait - 20 + dur + slot,
 *     the manual's 40 + L (A1.2.3).
 *
 * Valid for an uncontended entry (no DMA claimant) that does not cross
 * a line end, which is every entry in this file: they all lie early in
 * line 0 of the first field. a1_hpos_of() serves the chained
 * derivations, where the boundary is itself derived: in the first field
 * after a reset, cck and hpos both count from 0 and every PAL line is
 * 227 CCK, so hpos = cck mod 227.
 */
#define A1_NOMINAL_CYCLE_CCK  2u   /* F-9: four clock periods per 16-bit cycle */

static uint64_t a1_iack_dur(uint64_t cck)
{
    return 5u + ((5u - (cck % 5u)) % 5u);
}

static uint64_t a1_slot_wait(uint16_t boundary_hpos, uint64_t dur)
{
    /* R0506 (ratified 2026-09-30): the 68000 takes the first open slot of
     * either parity, so an uncontended vector read after an odd anchor
     * waits nothing. H-3's one-CCK term is retired; the rule's shape is
     * kept so the derivation reads as ADR-0024 A1.2.3 wrote it. */
    (void)boundary_hpos; (void)dur;
    return 0u;
}

static uint64_t a1_entry_cck(uint64_t boundary_cck, uint16_t boundary_hpos)
{
    uint64_t dur = a1_iack_dur(boundary_cck);

    return (X_C7_TOTAL_CCK - A1_NOMINAL_CYCLE_CCK) + dur
         + a1_slot_wait(boundary_hpos, dur);
}

/* The entry's REAL bus time - what a direct primitive call followed by a
 * settle measures: the nominal 12 CCK, the acknowledge's E wait
 * (dur - 2) on top, and the vector read's slot wait. */
static uint64_t a1_entry_real_bus_cck(uint64_t boundary_cck, uint16_t boundary_hpos)
{
    uint64_t dur = a1_iack_dur(boundary_cck);

    return ENTRY_GRANTED_CCK + (dur - A1_NOMINAL_CYCLE_CCK)
         + a1_slot_wait(boundary_hpos, dur);
}

static uint16_t a1_hpos_of(uint64_t first_field_cck)
{
    return (uint16_t)(first_field_cck % AM_TIMING_LINE_CCK_SHORT);
}

/* R0425 (ADR-0035): X-C1 DISCHARGED. STOP now publishes EXACT 4(0/0) and
 * performs ZERO bus reads (both words prefetched, and STOP prefetches
 * nothing). The STOP step therefore charges no bus time of its own; the
 * 2 CCK it still costs is the deferred-elapse settlement of the previous
 * grant's debt at STOP's instruction boundary (R0352's timed-bus model),
 * which numerically equals STOP's real 4-clock (2 CCK) internal cost. */
#define STOP_STEP_CCK   2u

/* MOVE #imm,SR is Table 8-12's 16(3/0) = 8 CCK; the model performs two
 * word cycles (opcode + immediate) = 4 CCK, remainder 4 CCK. */
#define MOVE_TO_SR_STEP_CCK  8u

/* --- The state-equality helper (ADR-0015 Decision 8) --------------------- *
 *
 * Written once per affected file rather than shared through a new
 * test-support header, exactly as R0352 established: three small copies
 * of a comparison, each next to the assertions it serves, are cheaper
 * than a new build dependency between suites. This copy carries the two
 * fields R0353 adds - chipset.ipl and bus.prev_ipl - and the one R0407
 * adds - bus.external_ipl - because they are state, not wiring, and the
 * determinism property has to cover them. chipset.ipl rides in the
 * chipset memcmp; the two bus fields do not, because the bus is
 * compared field by field.
 */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    if (a->initialized != b->initialized) {
        return 0;
    }
    if (memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) != 0) {
        return 0;
    }
    if (a->memory.initialized != b->memory.initialized) {
        return 0;
    }
    if (a->memory.overlay != b->memory.overlay) {
        return 0; /* R0357: the overlay is owned decode STATE, not wiring */
    }
    /* R0355 (ADR-0016): the interim store became the historical map's
     * two storage windows - state equality compares both. */
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.rom, b->memory.rom, sizeof(a->memory.rom)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.slow, b->memory.slow, sizeof(a->memory.slow)) != 0) {
        return 0; /* R0358: the third storage window */
    }
    if (memcmp(&a->timing, &b->timing, sizeof(a->timing)) != 0) {
        return 0;
    }
    if (!(am_chipset_state_equal(&a->chipset, &b->chipset) && am_paula_state_equal(&a->paula, &b->paula) /* R0519 (ADR-0067 R-PA2) */)) {
        return 0;
    }
    if (a->bus.initialized != b->bus.initialized) {
        return 0;
    }
    if (a->bus.cpu_word_cycles != b->bus.cpu_word_cycles) {
        return 0;
    }
    if (a->bus.cycle_cck_debt != b->bus.cycle_cck_debt) {
        return 0;
    }
    if (a->bus.prev_ipl != b->bus.prev_ipl) {
        return 0;
    }
    if (a->bus.external_ipl != b->bus.external_ipl) {
        return 0; /* R0407 (ADR-0023 D4): the expansion connector's raw
                   * drive. The bus is compared FIELD BY FIELD, so unlike
                   * the memcmp'd chipset it is covered NOWHERE until it
                   * is named here - in every one of these helpers. R0407
                   * wrote "all five"; there were seven by R0408 and are
                   * EIGHT with R0409's own suite, so the count is
                   * replaced by the predicate the ADR states it with
                   * (ADR-0025 Consequences: by predicate, not by count). */
    }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck || a->bus.cpu_req_end != b->bus.cpu_req_end) {
        return 0; /* R0563 (ADR-0023 Amendment A2, G2 C-3): the 68000's sample point - the last bus cycle's request
                   * CCK and the step-end stamp - named here because the bus is compared field by field (R0407's
                   * predicate rule: every file that compares external_ipl compares these too). */
    }
    return 1;
}

/*
 * The wiring topology, per instance - the checked fact that licenses
 * excluding the wiring pointers from machine_state_equal above.
 */
static int machine_wiring_is_sound(const am_machine_t *m)
{
    return m->memory.bus == &m->bus
        /* R0406 (ADR-0022 D3): memory's second wiring pointer, named in
         * the ADR's Consequences so every one of these helpers learns it
         * together. (R0406 wrote "all four" and there were five even
         * then; R0409, which adds the third pointer below, corrects the
         * count to the obligation it was always standing in for.)
         * Wiring, not state - the equality helper above still excludes
         * memory's pointers and this is the checked fact that licenses
         * the exclusion. */
        && m->memory.chipset == &m->chipset
        /* R0409 (ADR-0025 Consequences): memory's THIRD wiring pointer,
         * and the obligation is stated by PREDICATE - every file
         * defining this helper learns it, all eight of them. Asserted as
         * pointer IDENTITY rather than non-NULL: the hazard is not an
         * absent clock but a DIFFERENT one, diverging from the clock the
         * bus arbitrated on. */
        && m->memory.timing == &m->timing
        && m->bus.timing == &m->timing
        && m->bus.chipset == &m->chipset
        && m->bus.initialized == 1
        /* [R0563 / ADR-0023 Amendment A3 (RATIFIED by Francesco 2026-11-21, "ratifico, tutte a (Recommended)"), D-A3.3, G2 C-2:
         * the chipset's wiring pointer to Master Machine Time, read by the register-write note, asserted as pointer
         * IDENTITY (ADR-0025 Consequences' form): the hazard is a divergent clock, not an absent one. Thirteen files define
         * this helper at R0563 (grep; R0409's "all eight of them" was its own count), each amended where it lives.] */
        && m->chipset.ipl_clock_src == &m->timing;
}

/* --- Seeding helpers ----------------------------------------------------- *
 *
 * Every seed goes through the UNTIMED storage sextet (ADR-0015
 * Decision 3), which is exactly what it exists for: a composed
 * machine's memory can be prepared without the preparation itself
 * consuming machine time.
 */
static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    am_memory_storage_write16(&m->memory, address, value);
}

/*
 * Initializes a machine and seeds the two reset vectors plus every
 * autovector (levels 1-7 -> vectors 25-31, Table 6-2) pointing at the
 * same handler. Does NOT reset: each test resets when its own seeding
 * is complete.
 */
static void seed_machine(am_machine_t *m)
{
    uint8_t level;

    am_machine_init(m);
    /* R0357: the SSP/PC vector pair lives in the reset wrapper's ROM
     * image now; the INTERRUPT vectors below stay in chip, read at
     * entry time with the overlay already dismissed. */
    for (level = 1u; level <= 7u; level++) {
        am_memory_storage_write32(&m->memory, (uint32_t)(24u + level) * 4u, HANDLER_BASE);
    }
}

/*
 * R0357 (ADR-0016 U4/C3): the composed reset now performs the
 * historical sequence - the CPU's vector fetches read the ROM OVERLAY,
 * not chip RAM. Every reset in this file goes through this wrapper:
 * it places the suite's SSP/PC pair in a synthetic ROM image (even
 * values - P1-R3), resets, then performs the software dismissal the
 * future CIA write path will own (node012E; a DISCLOSED bypass), so
 * the chip-seeded programs and vectors below stay visible to the CPU.
 */
static am_status_t machine_reset_dismissing_overlay(am_machine_t *m)
{
    unsigned char vector_image[8];
    am_status_t status;

    vector_image[0] = (unsigned char)(INITIAL_SSP >> 24);
    vector_image[1] = (unsigned char)((INITIAL_SSP >> 16) & 0xFFu);
    vector_image[2] = (unsigned char)((INITIAL_SSP >> 8) & 0xFFu);
    vector_image[3] = (unsigned char)(INITIAL_SSP & 0xFFu);
    vector_image[4] = (unsigned char)(PROGRAM_BASE >> 24);
    vector_image[5] = (unsigned char)((PROGRAM_BASE >> 16) & 0xFFu);
    vector_image[6] = (unsigned char)((PROGRAM_BASE >> 8) & 0xFFu);
    vector_image[7] = (unsigned char)(PROGRAM_BASE & 0xFFu);
    status = am_memory_load_rom(&m->memory, vector_image, 8u);
    if (status != AM_OK) {
        return status;
    }
    status = am_machine_reset(m);
    if (status != AM_OK) {
        return status;
    }
    return am_memory_set_overlay(&m->memory, 0);
}

/*
 * Seeds MOVE #new_sr,SR at PROGRAM_BASE - the only historically honest
 * way this suite lowers the interrupt mask reset leaves at 7. It is a
 * real instruction, stepped through clause (iii), so the mask this
 * suite tests against is one the CPU itself loaded.
 */
static void seed_move_to_sr(am_machine_t *m, uint16_t new_sr)
{
    seed_word(m, PROGRAM_BASE, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(m, PROGRAM_BASE + 2u, new_sr);
}

/* STOP #new_sr at the given address: opcode word plus one immediate. */
static void seed_stop(am_machine_t *m, uint32_t address, uint16_t new_sr)
{
    seed_word(m, address, AM_CPU_OPCODE_STOP_MATCH);
    seed_word(m, address + 2u, new_sr);
}

static uint8_t mask_of(const am_machine_t *m)
{
    return (uint8_t)((m->cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT);
}

/* --- 1. The poll with level 0 is byte-identical to R0352 ----------------- */

static void test_a_level_0_poll_leaves_clause_iii_byte_identical(void)
{
    am_machine_t m = {0};
    am_machine_t reference = {0};
    uint64_t before;
    uint8_t level = 0xFFu;

    printf("test_a_level_0_poll_leaves_clause_iii_byte_identical\n");
    seed_machine(&m);
    seed_word(&m, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&m, PROGRAM_BASE + 2u, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    CHECK(m.chipset.ipl == 0u,
          "a reset chipset presents level 0 - \"all lines negated indicates no interrupt "
          "request\" (M68000 UM Sec 6.3.2), the valid idle encoding");
    CHECK(am_chipset_ipl(&m.chipset, &level) == AM_OK && level == 0u,
          "am_chipset_ipl reports that level - since R0407 the level Paula DERIVES from "
          "INTENA/INTREQ, which after a reset are both zero (ADR-0023 D3/D6)");
    CHECK(m.bus.prev_ipl == 0u,
          "the bus's sample history starts at 0: no level has been presented yet");

    before = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK, "a NOP step with level 0 presented returns AM_OK");
    CHECK(m.timing.cck == before + 2u,
          "*** the step still charges EXACTLY 2 CCK - NOP's Table 8-12 4(1/0), one word bus "
          "cycle with a zero remainder: wiring the poll in changed nothing about clause (iii) "
          "when nothing is pending");
    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && m.cpu.last_instruction_timing.n == 4u,
          "the charge came from the instruction's own published EXACT cell, n == 4 - the poll "
          "published nothing of its own");
    CHECK(m.cpu.pc == PROGRAM_BASE + 2u, "the NOP really executed");
    CHECK(m.cpu.stopped == 0, "a NOP leaves the CPU running: the stopped state is untouched");
    CHECK(m.bus.prev_ipl == 0u,
          "the poll recorded the level it saw - still 0, so the sample history is unchanged");

    /*
     * The regression guard proper: an identically seeded machine
     * stepped the same number of times is STATE-EQUAL. If the poll had
     * any effect at all at level 0 - a bus cycle, a published value, a
     * clock tick - this comparison is where it would show.
     */
    seed_machine(&reference);
    seed_word(&reference, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&reference, PROGRAM_BASE + 2u, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&reference);
    CHECK(am_machine_step(&reference) == AM_OK, "the reference machine steps identically");
    CHECK(machine_state_equal(&m, &reference),
          "two machines stepped with level 0 presented are STATE-EQUAL - the poll is a pure "
          "read when no interrupt is pending");
    CHECK(machine_wiring_is_sound(&m) && machine_wiring_is_sound(&reference),
          "both machines' wiring is sound - the checked fact the state-equality exclusion "
          "rests on");
}

/* --- 2. A masked interrupt is not taken, and the step is clause (iii) ---- */

static void test_a_masked_interrupt_is_not_taken_and_the_step_is_clause_iii(void)
{
    am_machine_t m = {0};
    am_cpu_instruction_timing_t timing_before;
    uint32_t ssp_before;
    uint64_t before;

    printf("test_a_masked_interrupt_is_not_taken_and_the_step_is_clause_iii\n");
    seed_machine(&m);
    /* MOVE #$2500,SR: Supervisor, trace clear, mask 5. */
    seed_move_to_sr(&m, 0x2500u);
    seed_word(&m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    CHECK(am_machine_step(&m) == AM_OK, "the MOVE #$2500,SR step returns AM_OK");
    CHECK(mask_of(&m) == 5u, "the CPU itself loaded interrupt mask 5");
    CHECK(m.timing.cck == RESET_END_CCK + MOVE_TO_SR_STEP_CCK,
          "MOVE #imm,SR charged its Table 8-12 16(3/0) = 8 CCK, leaving an EVEN boundary");

    /* Level 5 is EQUAL to the mask: "interrupts are inhibited for all
     * priority levels less than or equal to the current priority". */
    m.bus.external_ipl = 5u;
    memcpy(&timing_before, &m.cpu.last_instruction_timing, sizeof(timing_before));
    ssp_before = m.cpu.ssp;
    before = m.timing.cck;

    CHECK(am_machine_step(&m) == AM_OK, "the next step, with level 5 presented, returns AM_OK");
    CHECK(m.cpu.pc == PROGRAM_BASE + 6u,
          "*** the NOP executed - a level EQUAL to the mask is inhibited, so the step is "
          "clause (iii) and not clause (ii)");
    CHECK(m.cpu.ssp == ssp_before,
          "nothing was pushed: a not-taken request leaves cpu AND memory completely "
          "untouched (ADR-0012's own contract, unchanged)");
    CHECK(m.timing.cck == before + 2u,
          "the step charged exactly the NOP's 2 CCK - a not-taken poll costs no machine time "
          "of its own");
    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && m.cpu.last_instruction_timing.n == 4u,
          "the field holds the NOP's own cell, not the Interrupt cell: a not-taken request "
          "publishes NOTHING");
    CHECK(memcmp(&timing_before, &m.cpu.last_instruction_timing, sizeof(timing_before)) != 0
          || timing_before.n == 4u,
          "and the value present is the one THIS step produced, never a stale one");
    CHECK(m.bus.prev_ipl == 5u,
          "*** prev_ipl was updated even though the request was declined - the sample history "
          "records what was PRESENTED, not what was taken (level-7 edge detection needs the "
          "presented level)");
    CHECK(mask_of(&m) == 5u, "the mask is unchanged: no entry happened, so nothing updated it");
}

/* --- 3. A taken interrupt IS the whole step (clause (ii)) ---------------- */

static void test_a_taken_interrupt_is_the_whole_step(void)
{
    am_machine_t m = {0};
    am_machine_t probe = {0};
    uint64_t before;
    uint16_t before_hpos;
    uint64_t probe_before;
    uint16_t probe_before_hpos;
    int taken = 0;

    printf("test_a_taken_interrupt_is_the_whole_step\n");
    seed_machine(&m);
    /* MOVE #$2000,SR: Supervisor, trace clear, mask 0 - every level
     * 1-7 is then strictly above the mask. */
    seed_move_to_sr(&m, 0x2000u);
    seed_word(&m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    seed_word(&m, HANDLER_BASE, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    CHECK(am_machine_step(&m) == AM_OK, "the MOVE #$2000,SR step returns AM_OK");
    CHECK(mask_of(&m) == 0u, "the CPU itself loaded interrupt mask 0");
    CHECK((m.timing.hpos & 1u) == 0u,
          "the boundary the interrupt is recognised at is EVEN. R0451 (ADR-0024 A1): that no "
          "longer decides the entry's parity wait - the entry starts with the ESYNC "
          "acknowledge, which takes no slot, and it is the acknowledge's ANCHOR that decides "
          "whether the chip-RAM vector read pays an H-3 parity CCK (here hpos 28 + 7 = 35, "
          "odd: it does). The step's total is derived from the rule below");

    m.bus.external_ipl = 5u;
    before = m.timing.cck;
    before_hpos = m.timing.hpos;
    CHECK(am_machine_step(&m) == AM_OK, "the step with level 5 presented returns AM_OK");

    CHECK(m.cpu.pc == HANDLER_BASE,
          "*** the step IS clause (ii): pc is the level-5 autovector's handler (vector 29 at "
          "$074, Table 6-2), and the NOP at PROGRAM_BASE+4 was NOT executed");
    CHECK(m.cpu.ssp == INITIAL_SSP - 6u,
          "the simple 6-byte (PC, SR) Group 1 frame was pushed - Figure 6-5, not Address "
          "Error's Group 0 frame");
    CHECK(mask_of(&m) == 5u,
          "the interrupt mask was set to the acknowledged level (Sec 6.2.5 / Sec 6.3.2)");
    CHECK(m.cpu.stopped == 0,
          "the stopped state is untouched - it was 0, the CPU was running, and a taken entry "
          "clears a flag that was already clear");

    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && m.cpu.last_instruction_timing.n == X_C7_PUBLISHED_N
          && m.cpu.last_instruction_timing.r == X_C7_PUBLISHED_R
          && m.cpu.last_instruction_timing.w == X_C7_PUBLISHED_W,
          "*** the entry published Table 8-14's Interrupt row 44(5/3) AS PRINTED, kind EXACT - "
          "R0451 (ADR-0024 A1.2.3): X-C7 is DISCHARGED, because the four-clock-acknowledge "
          "footnote's condition is now modelled (the acknowledge is an E-synchronized cycle "
          "whose excess composes on top of the cell) and H-6 is repaid");
    CHECK(m.timing.cck == before + a1_entry_cck(before, before_hpos),
          "*** the clause-(ii) step charged 20 + dur + slot wait CCK, computed from the boundary "
          "by the rule (ADR-0024 A1.2.3; here 20 + 7 + 0 = 27, R0506 having retired the slot wait): the documented 22 CCK - 44 "
          "clock periods at ADR-0013 Decision 1's 2 clocks per colour clock - charged in full "
          "through the SAME am_bus_instruction_boundary clause (iii) uses, with the "
          "acknowledge's E wait and the vector read's parity CCK ON TOP: one charging path, "
          "no special case");
    CHECK(m.bus.cpu_word_cycles == 0u && m.bus.cycle_cck_debt == 0u,
          "the boundary closed the entry's accounting and left no debt owed");
    CHECK(m.bus.prev_ipl == 5u, "the poll recorded the presented level");

    /*
     * The 12 + 10 SPLIT of those 22 CCK (R0451, ADR-0024 A1: R0353's was
     * 10 + 12, before the entry performed the acknowledge), observed
     * directly. The step's
     * own boundary charge zeroes cpu_word_cycles, so the split is
     * measured on a second machine by invoking the entry primitive
     * itself - the same public call the step makes, on the same wired,
     * bus-attached memory, so every cycle below is a real granted one.
     */
    seed_machine(&probe);
    seed_move_to_sr(&probe, 0x2000u);
    machine_reset_dismissing_overlay(&probe);
    CHECK(am_machine_step(&probe) == AM_OK, "the probe machine lowers its mask the same way");
    probe.bus.cpu_word_cycles = 0u;
    probe_before = probe.timing.cck;
    probe_before_hpos = probe.timing.hpos;
    CHECK(am_cpu_request_autovector_interrupt(&probe.cpu, &probe.memory, 5u, &taken) == AM_OK
          && taken == 1,
          "the entry primitive, called directly on the wired machine, takes the request");
    CHECK(probe.bus.cpu_word_cycles == ENTRY_GRANTED_WORD_CYCLES,
          "*** the wired entry performs SIX granted word bus cycles - R0451 (ADR-0024 A1): the "
          "acknowledge (1, ESYNC), then the vector read32 (2), the pc push32 (2) and the sr "
          "push16 (1) - verified against the bodies of the entry primitive and "
          "am_cpu_raise_exception, not assumed");
    CHECK(am_bus_settle(&probe.bus, &probe.memory) == AM_OK, "settling the last grant's own debt returns AM_OK");
    CHECK(probe.timing.cck == probe_before + a1_entry_real_bus_cck(probe_before, probe_before_hpos),
          "those six cycles cost, in REAL bus time, their nominal 12 CCK plus the "
          "acknowledge's E wait (dur - 2) and no parity CCK (R0506) - computed from the "
          "boundary by the rule (here 12 + 5 + 1 = 18); the boundary remainder is computed from "
          "the NOMINAL time, 22 - 12 = 10 CCK (ADR-0024 D4)");
    CHECK(X_C7_TOTAL_CCK - ENTRY_GRANTED_CCK == ENTRY_REMAINDER_CCK,
          "12 nominal granted + 10 remainder == 22: the specification's Sec 6 arithmetic as "
          "ADR-0024 A1 restates it (six cycles; R0353's five gave 10 + 12), asserted here so "
          "the split is asserted and not merely narrated");
}

/* --- 3b. X-P16: documented (5/3) against the model's real (3/3) ---------- *
 * (R0451, ADR-0024 A1.2.7: R0353's real count was (2/3); the acknowledge
 * half of X-P16 is discharged.) */

static void test_the_entry_s_real_accesses_are_the_recorded_difference(void)
{
    am_machine_t m = {0};
    uint16_t granted;
    int taken = 0;

    printf("test_the_entry_s_real_accesses_are_the_recorded_difference\n");
    seed_machine(&m);
    seed_move_to_sr(&m, 0x2000u);
    machine_reset_dismissing_overlay(&m);
    am_machine_step(&m);
    m.bus.cpu_word_cycles = 0u;
    am_cpu_request_autovector_interrupt(&m.cpu, &m.memory, 3u, &taken);
    granted = m.bus.cpu_word_cycles;

    /*
     * EXCEPTION-LIST ENTRY X-P16, enforced rather than narrated - the
     * same discipline expect_recorded_difference applies to X-P2/X-P9/
     * X-P15. The published cell is 44(5/3).
     *
     * As R0353 wrote it, the model really performed (2/3), and the three
     * missing reads had two separately named causes: the handler-prefetch
     * pair (-2) and the interrupt ACKNOWLEDGE cycle itself (-1), "which
     * this model does not perform at all" - out of scope by ADR-0012's
     * construction, with its Amiga duration hypothesis H-6.
     *
     * R0451 (ADR-0024 A1.2.7): the acknowledge is PERFORMED now - one
     * ESYNC word cycle at the entry's start - so the model really
     * performs (3/3), and ONE cause remains:
     *
     *   -2 reads: the fetch of the first instruction of the handler
     *             routine, which Table 8-14's own header says its times
     *             include ("all stacking, the vector fetch, and the
     *             fetch of the first instruction of the handler
     *             routine"). The interrupt entry is not reached through
     *             am_cpu_execute_instruction, where ADR-0035's tail
     *             fetch-ahead lives, so the pair is never performed -
     *             X-P16's remainder, owned by the CPU-validation track
     *             (A1.7).
     *
     * The three writes match exactly, as they do in every entry the
     * campaign has measured.
     */
    CHECK(taken == 1, "a level 3 request above a zero mask is taken");
    CHECK(granted == ENTRY_REAL_READS + ENTRY_REAL_WRITES,
          "the entry's six granted word cycles (R0451: the acknowledge is one of them) are its "
          "whole real bus traffic");
    CHECK((unsigned)m.cpu.last_instruction_timing.w == ENTRY_REAL_WRITES,
          "X-P16: the documented THREE write cycles are performed exactly - the frame push is "
          "complete, pc push32 (2) plus sr push16 (1)");
    CHECK((unsigned)m.cpu.last_instruction_timing.r == ENTRY_REAL_READS + 2u,
          "*** X-P16: actual (3/3) against the published documented (5/3) - TWO fewer read "
          "cycles, ONE cause: the handler-prefetch PAIR, which the interrupt entry never "
          "performs (the tail fetch-ahead lives in am_cpu_execute_instruction, which the entry "
          "does not pass through - ADR-0024 A1.2.7). R0451 discharged the other half: the "
          "acknowledge is performed now, and it is one of the three reads");
    CHECK(m.cpu.last_instruction_timing.n
              >= 4u * (uint16_t)(m.cpu.last_instruction_timing.r
                                 + m.cpu.last_instruction_timing.w),
          "and the Interrupt cell satisfies the invariant that gates X-C6, 4*(r+w) <= n: "
          "44 >= 4*(5+3) = 32, so a taken entry can never reach the negative-remainder branch");
}

/* --- 4. STOP halts: each undisturbed step is exactly one CCK ------------- */

static void test_stop_halts_the_cpu_at_one_cck_per_step(void)
{
    am_machine_t m = {0};
    am_cpu_t cpu_after_stop;
    am_cpu_t cpu_after_halted_steps;
    uint64_t after_stop;
    int i;
    int every_step_ok = 1;

    printf("test_stop_halts_the_cpu_at_one_cck_per_step\n");
    seed_machine(&m);
    seed_stop(&m, PROGRAM_BASE, 0x2000u); /* Supervisor, mask 0 */
    seed_word(&m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    CHECK(m.cpu.stopped == 0, "a freshly reset CPU is not stopped");
    CHECK(am_machine_step(&m) == AM_OK, "the STOP step returns AM_OK");
    CHECK(m.cpu.stopped == 1,
          "*** STOP really halts now: handle_stop sets the CPU's own stopped flag, and the "
          "\"halt half is unobservable\" posture R0301 disclosed ends here");
    CHECK(m.cpu.sr == 0x2000u, "STOP loaded the full sr from its immediate operand");
    CHECK(m.cpu.pc == PROGRAM_BASE + 4u,
          "pc advanced past both of STOP's words - the CPU is halted AT the next instruction, "
          "not before its own");
    after_stop = m.timing.cck;
    CHECK(after_stop == RESET_END_CCK + STOP_STEP_CCK,
          "the STOP step charged 2 CCK - X-C1 DISCHARGED (R0425): STOP does ZERO bus reads, so "
          "this is the deferred-elapse settlement at its boundary, not real bus "
          "time");
    memcpy(&cpu_after_stop, &m.cpu, sizeof(cpu_after_stop));

    for (i = 0; i < 10; i++) {
        if (am_machine_step(&m) != AM_OK) {
            every_step_ok = 0;
        }
    }
    memcpy(&cpu_after_halted_steps, &m.cpu, sizeof(cpu_after_halted_steps));

    CHECK(every_step_ok, "ten halted steps all return AM_OK - halting is not an error");
    CHECK(m.timing.cck == after_stop + 10u,
          "*** clause (i): each undisturbed halted step is EXACTLY ONE CCK - the smallest "
          "amount of machine time after which the whole machine is again observable "
          "(ADR-0013 Decision 2)");
    CHECK(memcmp(&cpu_after_stop, &cpu_after_halted_steps, sizeof(cpu_after_stop)) == 0,
          "*** the CPU is BYTE-IDENTICAL across all ten halted steps - a stopped CPU is never "
          "offered an instruction, so nothing of it can change");
    CHECK(m.cpu.pc == PROGRAM_BASE + 4u,
          "and pc in particular did not advance: the NOP after STOP was never fetched");
    CHECK(m.bus.cpu_word_cycles == 0u && m.bus.cycle_cck_debt == 0u,
          "a halted step grants no bus cycle and owes no time - it is idle machine time, "
          "ticked through the same per-CCK order every other CCK is entered through");
    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && m.cpu.last_instruction_timing.n == 4u,
          "the published field still reads STOP's own discharged X-C1 4(0/0) EXACT (R0425): a "
          "halted step executes nothing, so it publishes nothing and leaves no stale-looking "
          "fresh value");
    CHECK(m.timing.vpos == 0u,
          "ten idle CCK stayed inside line 0 - the beam moved with the halt, as it must: "
          "machine time never stops just because the CPU has");
}

/* --- 5. STOP exits through clause (ii), and only through it ------------- */

static void test_stop_exits_only_through_a_taken_interrupt(void)
{
    am_machine_t m = {0};
    uint64_t before_masked;
    uint64_t before_entry;
    uint16_t entry_hpos;

    printf("test_stop_exits_only_through_a_taken_interrupt\n");
    seed_machine(&m);
    seed_stop(&m, PROGRAM_BASE, 0x2300u); /* Supervisor, mask 3 */
    seed_word(&m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    seed_word(&m, HANDLER_BASE, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    CHECK(am_machine_step(&m) == AM_OK, "the STOP #$2300 step returns AM_OK");
    CHECK(m.cpu.stopped == 1 && mask_of(&m) == 3u,
          "the CPU is stopped with the mask STOP itself loaded, 3");

    /* A level AT the mask does not wake it: the recognition rule is the
     * CPU's own, and it is unchanged by being stopped. */
    m.bus.external_ipl = 3u;
    before_masked = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK, "a step with level 3 presented returns AM_OK");
    CHECK(m.cpu.stopped == 1,
          "*** an INHIBITED level does not wake a stopped CPU - only an ACKNOWLEDGED "
          "interrupt does (User's Manual Sec 6, STOP)");
    CHECK(m.timing.cck == before_masked + 1u,
          "and that step was still clause (i)'s single CCK");
    CHECK(m.bus.prev_ipl == 3u, "the poll still recorded the presented level");

    /*
     * Above the mask: taken, and the exit is clause (ii).
     *
     * THE PARITY A HALTED STEP CREATES. Clause (i) is exactly ONE CCK -
     * an ODD number - so every halted step FLIPS the boundary's slot
     * parity: the STOP step left an even boundary, and one halted step
     * has made it odd. That is a real property of a stopped 68000, not
     * an artefact - a CPU halted for an odd number of colour clocks
     * wakes up out of phase with the slot grid.
     *
     * As R0353 wrote this block, the wake-up entry's first bus cycle -
     * then the vector read - was not eligible at the slot it started on
     * and paid exactly one denial CCK before it was granted, H-3's wait
     * on top of the documented total.
     *
     * R0451 (ADR-0024 A1): the entry's first bus cycle is now the ESYNC
     * acknowledge, and an ESYNC cycle NEVER contends for a slot - so the
     * odd boundary costs no denial at all. Whether the vector read after
     * the acknowledge pays a parity CCK is decided by the acknowledge's
     * ANCHOR (here hpos 23 + 7 = 30, even: it does not). The odd boundary
     * still matters, through a different mechanism: it is the E phase the
     * acknowledge starts at that sets dur.
     */
    CHECK((m.timing.hpos & 1u) != 0u,
          "*** one halted step has left the boundary on an ODD slot - clause (i)'s single CCK "
          "flips the slot parity every time (R0451: the ESYNC acknowledge the entry starts "
          "with takes no slot, so the odd boundary no longer costs the entry a denial CCK)");
    m.bus.external_ipl = 4u;
    before_entry = m.timing.cck;
    entry_hpos = m.timing.hpos;
    CHECK(am_machine_step(&m) == AM_OK, "the step with level 4 presented returns AM_OK");
    CHECK(m.cpu.stopped == 0,
          "*** the stopped state is cleared by the CPU MODULE, inside the entry primitive, on "
          "a taken and COMPLETED entry - the machine loop never writes cpu->stopped (ADR-0015 "
          "Decision 10, union item 13; Manifest Sec 15.6, one writer per state element)");
    CHECK(m.cpu.pc == HANDLER_BASE, "pc is the level-4 autovector's handler (vector 28)");
    CHECK(mask_of(&m) == 4u, "the mask was raised to the acknowledged level");
    CHECK(m.timing.cck == before_entry + a1_entry_cck(before_entry, entry_hpos),
          "*** the exit step charged 20 + dur + slot wait CCK, computed from the boundary by "
          "the rule (R0451, ADR-0024 A1.2.3; here 20 + 7 + 0 = 27, where R0353's model charged "
          "22 + one parity-denial CCK) - leaving the stopped state IS clause (ii), never a free "
          "transition, and clause (iii)'s own \"bus waits included\" applies to it identically: "
          "the documented total is charged in full and every wait sits on top of it, never "
          "inside it");
    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && m.cpu.last_instruction_timing.n == X_C7_PUBLISHED_N,
          "and it published the Interrupt cell 44(5/3), kind EXACT (R0451: X-C7 discharged), "
          "exactly as an entry from a running CPU does: the entry path is one path, whether or "
          "not the CPU was stopped");

    /* And afterwards the machine is running again: clause (iii). As
     * R0353 wrote it, the denial had re-phased the bus. R0451 (ADR-0024
     * A1): there is no denial any more, and the boundary is even for a
     * different reason - an uncontended chip-vector entry that does not
     * cross a line end ALWAYS ends on an even hpos: from an odd anchor
     * the vector read's parity CCK re-phases it, from an even one it is
     * already in phase, and the remaining 20 CCK of the entry are even.
     * So the handler's NOP pays nothing extra. */
    CHECK((m.timing.hpos & 1u) == 0u,
          "the entry left the machine on an EVEN boundary (R0451: not a denial's re-phasing - "
          "an uncontended chip-vector entry ends on an even hpos from either anchor parity)");
    m.bus.external_ipl = 0u;
    before_entry = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK, "the following step returns AM_OK");
    CHECK(m.timing.cck == before_entry + 2u && m.cpu.pc == HANDLER_BASE + 2u,
          "*** the next step is clause (iii) again - the handler's first NOP, charged its own "
          "2 CCK: ADR-0012's two halves, a stopped state and a polling loop, are closed "
          "TOGETHER in this one function");
}

/* --- 6. Level 7 is EDGE-sensitive; levels 1-6 are level-sensitive -------- */

static void test_level_7_is_edge_triggered_and_does_not_retrigger(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint64_t chain;

    printf("test_level_7_is_edge_triggered_and_does_not_retrigger\n");
    seed_machine(&m);
    seed_word(&m, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&m, PROGRAM_BASE + 2u, AM_CPU_OPCODE_NOP);
    seed_word(&m, HANDLER_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&m, HANDLER_BASE + 2u, AM_CPU_OPCODE_NOP);
    seed_word(&m, HANDLER_BASE + 4u, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    CHECK(mask_of(&m) == 7u,
          "reset leaves the mask at 7 - and level 7 is taken anyway, so this test also "
          "exercises the mask-piercing half of the recognition rule");

    /* Rising edge 0 -> 7: taken. */
    m.bus.external_ipl = 7u;
    before = m.timing.cck;
    /* R0451: the chain every later boundary of this test is derived
     * from - this entry's rule-derived total, then the steps below. */
    chain = before + a1_entry_cck(before, m.timing.hpos);
    CHECK(am_machine_step(&m) == AM_OK, "the step at the 0 -> 7 transition returns AM_OK");
    CHECK(m.cpu.pc == HANDLER_BASE,
          "*** level 7 PIERCES the mask - it \"cannot be inhibited by the interrupt priority "
          "mask, thus providing a 'nonmaskable interrupt' capability\" - now observable "
          "through the machine step rather than only through a direct primitive call");
    CHECK(m.timing.cck == chain,
          "and the entry charged 20 + dur + slot wait CCK, from the rule (R0451, ADR-0024 A1; "
          "here 20 + 5 + 0 = 25 under R0506, where R0353 charged X-C7's 22)");
    CHECK(m.bus.prev_ipl == 7u, "the bus's sample history now holds 7");

    /* HELD at 7: NOT retriggered, three steps running. */
    before = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK && am_machine_step(&m) == AM_OK,
          "two further steps with 7 still held return AM_OK");
    CHECK(m.cpu.pc == HANDLER_BASE + 4u,
          "*** a HELD level 7 does not retrigger: both steps executed the handler's own NOPs. "
          "Real hardware generates a level 7 interrupt \"each time the interrupt request level "
          "changes from some lower level to level 7\" (Sec 6.3.2) - a TRANSITION, not a held "
          "state, which is why the sampler must remember the previous level at all");
    CHECK(m.timing.cck == before + 4u,
          "and those two steps cost 2 CCK each, not 22: no entry happened");
    CHECK(m.bus.prev_ipl == 7u, "the history still holds 7 while 7 is still held");
    chain += 2u * NOP_STEP_CCK;

    /* Drop to 0, then raise 7 again: retriggered. */
    m.bus.external_ipl = 0u;
    CHECK(am_machine_step(&m) == AM_OK, "a step with the level withdrawn returns AM_OK");
    chain += NOP_STEP_CCK; /* the withdrawal step executes the handler's third NOP */
    CHECK(m.bus.prev_ipl == 0u,
          "the withdrawal is recorded - the history tracks what is PRESENTED, so the next "
          "rise is a genuine edge");
    m.bus.external_ipl = 7u;
    before = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK, "the step at the new 0 -> 7 transition returns AM_OK");
    CHECK(before == chain
              && m.timing.cck == chain + a1_entry_cck(chain, a1_hpos_of(chain))
              && m.cpu.pc == HANDLER_BASE,
          "*** dropping the level and re-raising it DOES retrigger - the edge is what is "
          "detected, and detecting it is exactly what ADR-0012 could not do without a sampler "
          "(R0451: the boundary is CHAINED through this test's first entry and the three NOPs, "
          "and the entry derived from it by the rule - here 52 and 20 + 8 + 0 = 28)");
}

static void test_levels_one_to_six_are_level_sensitive(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint64_t chain;

    printf("test_levels_one_to_six_are_level_sensitive\n");
    seed_machine(&m);
    seed_move_to_sr(&m, 0x2000u);
    seed_word(&m, HANDLER_BASE, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(&m, HANDLER_BASE + 2u, 0x2000u); /* the handler lowers the mask again */
    machine_reset_dismissing_overlay(&m);
    CHECK(am_machine_step(&m) == AM_OK, "the MOVE #$2000,SR step returns AM_OK");

    m.bus.external_ipl = 6u;
    before = m.timing.cck;
    /* R0451: the chain the retrigger's boundary is derived from. */
    chain = before + a1_entry_cck(before, m.timing.hpos);
    CHECK(am_machine_step(&m) == AM_OK, "the first step with level 6 held returns AM_OK");
    CHECK(m.cpu.pc == HANDLER_BASE && m.timing.cck == chain,
          "level 6 above a zero mask is taken - the entry is the whole step, charged "
          "20 + dur + slot wait from the rule (R0451, ADR-0024 A1; here 20 + 7 + 0 = 27, R0506)");
    CHECK(mask_of(&m) == 6u,
          "the mask is now 6, so the SAME held level 6 is inhibited by the CPU's own rule");

    CHECK(am_machine_step(&m) == AM_OK, "the handler's MOVE #$2000,SR step returns AM_OK");
    CHECK(mask_of(&m) == 0u, "the handler lowered the mask back to 0");
    chain += MOVE_TO_SR_STEP_CCK;

    before = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK, "the next step with level 6 STILL held returns AM_OK");
    CHECK(m.cpu.pc == HANDLER_BASE && before == chain
              && m.timing.cck == chain + a1_entry_cck(chain, a1_hpos_of(chain)),
          "*** a HELD level 6 retriggers as soon as the mask allows it - levels 1-6 are "
          "LEVEL-sensitive, and only level 7's edge rule is special. The edge rule must "
          "therefore never be generalised to the other six levels (R0451: the boundary is "
          "CHAINED through the first entry and the handler's MOVE, and the entry derived from "
          "it by the rule - here 64 and 20 + 6 + 0 = 26)");
    CHECK(m.bus.prev_ipl == 6u,
          "prev_ipl carried 6 across all of it, and gated nothing: it is consulted for "
          "level 7 and for nothing else");
}

/* --- 7. The structural confirmation (spec Sec 5(a); ADR-0012's trigger) -- */

static void test_the_pushed_sr_is_the_pre_entry_copy_read_back_from_storage(void)
{
    am_machine_t m = {0};
    uint16_t pre_entry_sr;
    uint32_t frame_ssp;
    uint16_t frame_sr = 0u;
    uint32_t frame_pc = 0u;
    uint32_t expected_pc;

    printf("test_the_pushed_sr_is_the_pre_entry_copy_read_back_from_storage\n");
    seed_machine(&m);
    /* Mask 2 with two CCR bits deliberately set, so the frame carries
     * something distinguishable in BOTH halves of sr. */
    seed_move_to_sr(&m, 0x2205u); /* S=1, T=0, mask 2, X and C set */
    seed_word(&m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    seed_word(&m, HANDLER_BASE, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);
    CHECK(am_machine_step(&m) == AM_OK, "the MOVE #$2205,SR step returns AM_OK");

    pre_entry_sr = m.cpu.sr;
    expected_pc = m.cpu.pc;
    frame_ssp = m.cpu.ssp - 6u;
    CHECK(pre_entry_sr == 0x2205u, "the pre-entry sr is $2205 - mask 2, X and C set");

    m.bus.external_ipl = 6u;
    CHECK(am_machine_step(&m) == AM_OK, "the level-6 entry step returns AM_OK");
    CHECK(m.cpu.sr == 0x2605u,
          "the post-entry sr is $2605 - the mask raised to 6, Supervisor still set, Trace "
          "still clear, and all five CCR bits untouched");

    /*
     * READ BACK THROUGH STORAGE (ADR-0015 Decision 3): the untimed
     * sextet is exactly the observation path for this - it sees the
     * same backing store the timed cycles wrote to, without adding
     * machine time to the measurement.
     */
    CHECK(am_memory_storage_read16(&m.memory, frame_ssp, &frame_sr) == AM_OK,
          "the frame's sr word is readable at the new top of stack");
    CHECK(am_memory_storage_read32(&m.memory, frame_ssp + 2u, &frame_pc) == AM_OK,
          "the frame's pc long is readable at the new top of stack + 2");
    CHECK(m.cpu.ssp == frame_ssp, "ssp really moved down by the 6-byte frame");

    CHECK(frame_sr == pre_entry_sr,
          "*** ADR-0013 Decision 6's structural confirmation, re-established against the "
          "IMPLEMENTED bus path: the SR in the frame is the PRE-ENTRY copy, MASK INCLUDED "
          "($2205, mask 2 - not the post-entry $2605) - which is exactly what RTE must "
          "restore. Real hardware copies sr, then sets S / clears T / sets the mask, then "
          "pushes the copy; this implementation pushes the pre-entry sr and applies the mask "
          "afterwards, and the FINAL state is identical in every field");
    CHECK((frame_sr & 0x0700u) >> 8 == 2u,
          "and the frame's own mask field reads 2 - the level the CPU was running at when the "
          "interrupt arrived, not the level it acknowledged");
    CHECK(frame_pc == expected_pc,
          "the frame's pc is the address of the instruction that would have been executed had "
          "the interrupt not been taken (Sec 6.3.2) - the boundary poll satisfies that "
          "precondition naturally, because a step polls at an instruction boundary");
    CHECK(frame_sr != m.cpu.sr,
          "the pushed value and the live value genuinely DIFFER - this test is exercising the "
          "ordering property, not passing through a case where both happen to be equal");

    /*
     * The second half of the confirmation (spec Sec 5(b)/(c)) is a CODE
     * TRACE, not an assertion, and is recorded by line in this
     * Release's docs/README.md: no call of any kind lies between the
     * composed am_cpu_raise_exception's AM_OK check and the mask
     * update, and no participant reachable from the catch-up loop has
     * any path to am_cpu_t (check_bus_discipline.sh enforces the
     * latter on every verify run).
     */
}

/* --- 8. Reset zeroes the new state; the never-reset posture is unchanged - */

static void test_reset_zeroes_the_new_state_and_the_bench_posture_survives(void)
{
    /* R0358: static - four ~1.3 MiB instances no longer fit the frame
     * guard (P1-R4); the test runs once, and statics are zero-initialized,
     * the same posture test_machine_timed_bus already uses. */
    static am_machine_t m;
    static am_machine_t a;
    static am_machine_t b;
    static am_machine_t fresh;
    uint64_t before;
    uint8_t level = 0xFFu;
    int i;
    int every_step_ok = 1;

    printf("test_reset_zeroes_the_new_state_and_the_bench_posture_survives\n");

    /* Init-state defaults, before any reset at all. */
    seed_machine(&fresh);
    CHECK(fresh.chipset.ipl == 0u && fresh.bus.prev_ipl == 0u
              && fresh.bus.external_ipl == 0u && fresh.cpu.stopped == 0,
          "am_machine_init leaves ipl, prev_ipl, external_ipl and stopped all zero - each "
          "gets its default from the same memset every other field does");

    /*
     * Drive all three away from zero, then reset.
     *
     * The ORDER here is load-bearing, and getting it wrong is exactly
     * how this test failed when it was first written: raising the level
     * BEFORE the STOP step means the poll runs first, the entry is
     * taken, and STOP is never executed at all - the machine ends up
     * running in a handler with `stopped` still 0. The level is
     * therefore raised AFTER STOP has halted the CPU, and the mask STOP
     * loads ($2700, mask 7) inhibits it, so the machine stays halted
     * while the poll records the sample.
     */
    seed_machine(&m);
    seed_stop(&m, PROGRAM_BASE, 0x2700u);
    machine_reset_dismissing_overlay(&m);
    CHECK(am_machine_step(&m) == AM_OK, "the STOP #$2700 step returns AM_OK");
    CHECK(m.cpu.stopped == 1, "the CPU is halted with the mask STOP loaded, 7");
    m.bus.external_ipl = 6u;
    CHECK(am_machine_step(&m) == AM_OK, "one halted step with level 6 held returns AM_OK");
    CHECK(m.cpu.stopped == 1 && m.bus.prev_ipl == 6u
              && am_chipset_ipl(&m.chipset, &level) == AM_OK
              && (uint8_t)(level | m.bus.external_ipl) == 6u,
          "*** R0407: all three fields are now non-zero - a stopped CPU, a held (but "
          "inhibited) level 6, and the sample the poll recorded. This assertion used to read "
          "the chipset FIELD and is reworded to the accessor plus CC-9's composition, which "
          "is what the poll itself does: Paula presents 0, the connector drives 6, the wires "
          "carry 6");

    CHECK(machine_reset_dismissing_overlay(&m) == AM_OK, "am_machine_reset returns AM_OK");
    CHECK(m.bus.external_ipl == 0u && m.chipset.ipl == 0u,
          "*** R0407 (ADR-0023 D4, the reviewer's NF-9): reset zeroes the CONNECTOR's drive "
          "too, so the wires carry nothing at all afterwards. Asserted on the field this "
          "test actually drove - checking only chipset.ipl would have gone VACUOUS the "
          "moment the drive moved to the bus, which is exactly the failure mode a migration "
          "produces when the assertions are renamed without being re-read");
    CHECK(m.bus.prev_ipl == 0u,
          "*** reset zeroes the sample history - the first level presented after a reset is "
          "always a fresh edge");
    CHECK(m.cpu.stopped == 0,
          "*** reset clears the stopped state - am_cpu_reset's own commit block, so a failed "
          "reset still leaves the CPU completely untouched");
    CHECK(m.timing.cck == RESET_END_CCK,
          "and reset still ends at cck == 20: R0353 changed nothing about the reset "
          "sequence's own cost (ADR-0015 Decision 9)");
    CHECK(machine_wiring_is_sound(&m), "the wiring is untouched by reset, as before");

    /*
     * The never-reset bench posture (am_machine.h): a machine that has
     * been initialized but never reset steps deterministically from the
     * init-state CPU - pc 0, all registers 0, mask 0. The poll runs
     * there too, sees level 0 and declines.
     */
    /* R0357: this phase runs on `fresh` (already in exactly the
     * initialized-but-never-reset posture) instead of borrowing `a`.
     * The old flow could reuse `a` only because seed_machine's chip
     * vector writes incidentally erased these two NOPs before the
     * determinism phase below; with the vectors living in the reset
     * wrapper's ROM image (U4/C3) that erasure is gone, and reusing
     * `a` would smuggle a hidden chip difference into the two-machine
     * comparison. */
    seed_word(&fresh, 0x00000000u, AM_CPU_OPCODE_NOP);
    seed_word(&fresh, 0x00000002u, AM_CPU_OPCODE_NOP);
    before = fresh.timing.cck;
    CHECK(before == 0u, "an initialized-but-never-reset machine sits at the origin of time");
    CHECK(am_machine_step(&fresh) == AM_OK,
          "it steps without error - a legitimate bench posture, not an error");
    CHECK(fresh.cpu.pc == 0x00000002u && fresh.timing.cck == before + 2u,
          "and the step was clause (iii): the poll saw level 0 on a never-reset machine and "
          "declined, exactly as it does on a reset one");
    CHECK(fresh.cpu.stopped == 0 && fresh.bus.prev_ipl == 0u,
          "no new state was disturbed by stepping a never-reset machine");

    /* Determinism, under state equality, across a run that exercises
     * all three clauses: STOP, halted steps, a taken entry, and
     * ordinary instructions. */
    seed_machine(&a);
    seed_machine(&b);
    seed_stop(&a, PROGRAM_BASE, 0x2000u);
    seed_stop(&b, PROGRAM_BASE, 0x2000u);
    seed_word(&a, HANDLER_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&b, HANDLER_BASE, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&a);
    machine_reset_dismissing_overlay(&b);
    for (i = 0; i < 40; i++) {
        if (i == 5) {
            a.bus.external_ipl = 4u;
            b.bus.external_ipl = 4u;
        }
        if (i == 6) {
            a.bus.external_ipl = 0u;
            b.bus.external_ipl = 0u;
        }
        if (am_machine_step(&a) != AM_OK || am_machine_step(&b) != AM_OK) {
            every_step_ok = 0;
        }
    }
    CHECK(every_step_ok, "40 steps on each of two independent machines all return AM_OK");
    CHECK(machine_state_equal(&a, &b),
          "*** two machines driven through STOP, halted steps, a taken entry and ordinary "
          "instructions are STATE-EQUAL - determinism holds across all three clauses, with "
          "the two new state fields included in the comparison");
    CHECK(a.timing.cck == b.timing.cck && a.timing.cck > RESET_END_CCK + 40u,
          "both measured the same machine time, and the run really cost more than 40 idle CCK");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "each machine's wiring is sound and points only into ITSELF, unchanged by the run");
}

/* --- 9. Argument validation for the new public surface ------------------- *
 *
 * Not one of the validation strategy's eight behavioural tests: this is
 * the error-contract coverage every module in this project carries, for
 * the one function R0353 adds. No new status code is introduced.
 */
static void test_new_api_argument_validation(void)
{
    am_machine_t m = {0};
    am_chipset_t uninitialized_chipset = {0};
    uint8_t level = 0xA5u;

    printf("test_new_api_argument_validation\n");
    seed_machine(&m);
    machine_reset_dismissing_overlay(&m);

    CHECK(am_chipset_ipl(NULL, &level) == AM_ERROR_INVALID_ARGUMENT,
          "am_chipset_ipl(NULL, out) is rejected");
    CHECK(am_chipset_ipl(&m.chipset, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_chipset_ipl with a NULL output pointer is rejected - the level is the whole "
          "result, so there is nothing to report without it");
    CHECK(am_chipset_ipl(&uninitialized_chipset, &level) == AM_ERROR_NOT_INITIALIZED,
          "am_chipset_ipl before init is rejected");
    CHECK(level == 0xA5u, "no rejected call wrote through the output pointer");
    CHECK(am_chipset_ipl(&m.chipset, &level) == AM_OK && level == 0u,
          "a live chipset reports its presented level");
    CHECK(m.timing.cck == RESET_END_CCK,
          "and reading the presented level advances no machine time: the poll is a read, and "
          "the boundary CCK it happens at is the one the step begins on (H-7's convention, for chipset events; R0563 CC-41 for register writes)");

    CHECK(am_chipset_tick(&m.chipset, &m.timing, &m.memory) == AM_OK,
          "am_chipset_tick returns AM_OK (real CIA work since R0406, edge sampling and the "
          "level derivation since R0407, still infallible on the real-work path)");
    CHECK(m.chipset.ipl == 0u,
          "*** and the tick presented nothing: R0353's sentence \"no source drives ipl\" is "
          "retired - INTENA/INTREQ drive it now - but the RESULT is the same on a machine "
          "whose Paula has not been programmed, because an empty INTREQ derives level 0");
}

int main(void)
{
    printf("=== Aminds R0353 Machine Timing - Boundary Poll, Clause (ii), STOP, X-C7 "
           "verification ===\n\n");

    test_a_level_0_poll_leaves_clause_iii_byte_identical();
    test_a_masked_interrupt_is_not_taken_and_the_step_is_clause_iii();
    test_a_taken_interrupt_is_the_whole_step();
    test_the_entry_s_real_accesses_are_the_recorded_difference();
    test_stop_halts_the_cpu_at_one_cck_per_step();
    test_stop_exits_only_through_a_taken_interrupt();
    test_level_7_is_edge_triggered_and_does_not_retrigger();
    test_levels_one_to_six_are_level_sensitive();
    test_the_pushed_sr_is_the_pre_entry_copy_read_back_from_storage();
    test_reset_zeroes_the_new_state_and_the_bench_posture_survives();
    test_new_api_argument_validation();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
