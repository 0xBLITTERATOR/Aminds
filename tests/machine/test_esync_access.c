/*
 * test_esync_access.c
 *
 * Host-Side Automated Validation for R0408 - E-Synchronized Access
 * (ADR-0024 revision 2 + its condition pass). Same tiny,
 * dependency-free [PASS]/[FAIL] style as every other test file in this
 * project.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0408_E_Synchronized_Access/specs/esync_implementation.md
 * (S-6) and that release's design document Sec 4, whose eight groups
 * are the eight sections below in order.
 *
 * What is under test - the third bus access class and nothing else:
 *
 *   - THE COST (ADR-0024 D2): a CIA-window cycle completes at the next
 *     E-period ANCHOR, so its duration in CCK is
 *     5 + ((5 - (cck % 5)) % 5) - {5, 9, 8, 7, 6} CCK by start phase,
 *     = {10, 18, 16, 14, 12} 68000 clocks. Best case 10 clocks is the
 *     M68000 UM's Figure 10-6 (F-ES1) corroborated by Appendix B's
 *     Figure B-4 (F-ES4); hardware's worst case, 19 clocks, is printed
 *     in Figure B-5 (F-ES5) and is unreachable in the model by exactly
 *     one clock - convention CC-11's even-grid parity, under which the
 *     five durations above are EXACT rather than approximate.
 *
 *   - THE TRANSFER POINT (ADR-0024 D4): the full duration is elapsed
 *     BEFORE the storage transfer, so a CIA read returns the value as
 *     of the cycle's END - "the data is latched as E goes low
 *     internally" (F-ES2), "the processor latches the peripheral data
 *     in state 6 ... and E goes low at this time" (F-ES3). Group 3
 *     makes that observable: a read whose E-wait spans a timer
 *     decrement returns the POST-decrement byte. Revision 1's
 *     transfer-at-grant would have returned the pre-decrement one, and
 *     that is the whole difference between the two designs.
 *
 *   - THE LONG-ACCESS INVARIANT (Gate 2 F-16): a 32-bit CIA access is
 *     two word cycles and the second ALWAYS costs exactly 5 CCK,
 *     because the first one ended on an anchor.
 *
 *   - THE COMPOSITION (Gate 2 F-7): the instruction's documented total
 *     is still charged in full, with the E-wait composing ON TOP of it
 *     and never inside - the same rule R0353's suites assert for
 *     arbitration waits.
 *
 * NOT covered here, deliberately:
 *   - the interrupt entry's own IACK cycle, which hardware
 *     E-synchronizes (F-ES6). As R0408 wrote this item, the model
 *     deliberately did not: ADR-0024 D5 kept X-C7's printed 44(5/3) as a
 *     DISCLOSED Sec 24.3 deviation, short by 6..15 clocks per
 *     autovectored entry, always in the same direction. R0451 (ADR-0024
 *     Amendment A1, ratified 2026-09-11) re-decided D5: the entry now
 *     performs the acknowledge as one ESYNC cycle through this file's
 *     mechanism, unchanged, and X-C7 is discharged. It is still not
 *     covered HERE - its acceptance tests are test_iack_esync.c's.
 *   - which Phi-2 edge the 8520 actually counts on. CC-12 fixes the
 *     model's order (the E tick fires before the anchored transfer, so
 *     an anchored read is POST-tick); node0146 says only "counts 02
 *     pulses", so the convention is disclosed rather than sourced.
 *     Group 3 is deliberately decidable WITHOUT it - the decrement it
 *     turns on is strictly interior to the wait.
 *
 * NO ORACLE COVERS ANY OF THIS: the SingleStepTests corpus and MCL68
 * are CPU-only and never touch the CIA windows, and no reference trace
 * of an E cycle exists in this project yet. Disclosed per R0402 S-6's
 * precedent - the acceptance evidence below is purpose-built
 * assertions against the quoted sources.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_cia.h"
#include "aminds/am_timing.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/*
 * R0561 (ADR-0022 Amendment A1 D8 T1, 2026-11-15; RATIFIED with his "R0561: ratifico; Q1 a; Q2 a; Q3 b; Q4 a"):
 * a chipset's CIAs AS STORED are exact only when the deferred E ticks are paid, so this suite's reads of
 * a chipset CIA's deferred quantities (the Timer A counter) are made through the exact view, am_chipset_cia_exact,
 * and its accesses through the chipset's entries; the assertions are unchanged. Amended where they live.
 */
static am_cia_t r0561_exact(const am_chipset_t *chipset, unsigned which)
{
    am_cia_t e;

    memset(&e, 0, sizeof e);
    (void)am_chipset_cia_exact(chipset, which, &e);
    return e;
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
 * The decode, spelled once - the same two macros test_machine_cia.c
 * carries, and for the same reason (ADR-0022 D3): CIA-A answers at ODD
 * bytes of $BFE000-$BFEFFF, CIA-B at EVEN bytes of $BFD000-$BFDFFF,
 * register select is A11-A8.
 */
#define CIAA_REG(r)  (0x00BFE001u + ((uint32_t)(r) << 8))
#define CIAB_REG(r)  (0x00BFD000u + ((uint32_t)(r) << 8))

/* Chip RAM and ROM probes, for the class-unchanged group. */
#define CHIP_PROBE   0x00000000u
#define ROM_PROBE    AM_MEMORY_ROM_BASE

/* Where this file's one seeded program lives, and the reset SSP the
 * synthetic ROM image supplies. Both inside chip RAM. */
#define PROGRAM_BASE  0x00000100u
#define INITIAL_SSP   0x00000300u

/* The machine's documented reset end state (ADR-0015 Decision 9): Table
 * 8-14's RESET row is 40(6/0) and the 68000 clock is exactly 2 x CCK,
 * so reset ends at CCK 20. 20 is a multiple of 5, which is what makes
 * the E phase after a reset PHASE 0 and every figure below derivable
 * rather than measured. */
#define RESET_END_CCK 20u

/*
 * THE PER-PHASE TABLE, WRITTEN OUT (not computed).
 *
 * Deliberately a literal table rather than a call to the cost helper
 * below: a test that re-derives the expected value with the same
 * expression as the implementation asserts only that the code equals
 * itself. These five numbers are ADR-0024 Decision 2's, read off the
 * decision and the sources behind it, and they are what the
 * implementation is measured against.
 *
 *   phase 0 -> 5 CCK = 10 clocks   the BEST case: F-ES1 (Figure 10-6,
 *                                  20 half-states) and F-ES4
 *                                  (Figure B-4, S0 S2 S4 + 6w + S6)
 *   phase 1 -> 9 CCK = 18 clocks   the model's worst; hardware's is 19
 *                                  (F-ES5, Figure B-5's printed axis),
 *                                  unreachable by one clock under
 *                                  CC-11's even-grid parity
 *   phase 2 -> 8 CCK = 16 clocks
 *   phase 3 -> 7 CCK = 14 clocks
 *   phase 4 -> 6 CCK = 12 clocks
 */
static const uint64_t k_expected_cost[AM_TIMING_E_PERIOD_CCK] = {
    5u, 9u, 8u, 7u, 6u
};

/*
 * The cost of an ESYNC cycle STARTING at `cck`, in the one C-safe
 * spelling ADR-0024 Decision 2 carries exclusively. Used only where the
 * start phase is incidental to what the group is asserting (the long
 * access, the composition, the trace); the per-phase group above
 * asserts the literal table instead.
 *
 * The modular spelling `(0 - phase) mod 5` is NOT used and must not be:
 * 2^32 and 2^64 are both congruent to 1 (mod 5), so under C's unsigned
 * semantics the wrapped subtraction computes `(1 - phase) mod 5` at any
 * width this code could use - an off-by-one in PHASE, wrong at FOUR of
 * the five phases rather than at the worst case alone (Gate 2
 * re-attempt, re-measured by compiling both).
 */
static uint64_t esync_cost_at(uint64_t cck)
{
    return (uint64_t)AM_TIMING_E_PERIOD_CCK
         + ((AM_TIMING_E_PERIOD_CCK - (cck % AM_TIMING_E_PERIOD_CCK))
            % AM_TIMING_E_PERIOD_CCK);
}

/*
 * A synthetic ROM image: the reset SSP/PC pair, so the composed reset
 * performs the historical vector fetch through the overlay (R0357).
 */
static const unsigned char k_rom_image[8] = {
    0x00u, 0x00u, 0x03u, 0x00u,   /* $0: SSP = $00000300 */
    0x00u, 0x00u, 0x01u, 0x00u    /* $4: PC  = $00000100 */
};

/*
 * State equality, copied field for field from test_machine_cia.c rather
 * than shared through a header - the same deliberate duplication every
 * whole-machine suite in this project carries, so that a suite's own
 * idea of "the same state" is visible in the suite. R0408 adds NO new
 * machine state (the ESYNC cost is computed from `cck`), so this helper
 * is byte-for-byte the one R0407 left behind, and that fact is itself
 * part of what the determinism group asserts.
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
        return 0;
    }
    if (memcmp(a->memory.chip, b->memory.chip, sizeof(a->memory.chip)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.rom, b->memory.rom, sizeof(a->memory.rom)) != 0) {
        return 0;
    }
    if (memcmp(a->memory.slow, b->memory.slow, sizeof(a->memory.slow)) != 0) {
        return 0;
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
        return 0;
    }
    if (a->bus.cpu_req_cck != b->bus.cpu_req_cck || a->bus.cpu_req_end != b->bus.cpu_req_end) {
        return 0; /* R0563 (ADR-0023 Amendment A2, G2 C-3): the 68000's sample point - the last bus cycle's request
                   * CCK and the step-end stamp - named here because the bus is compared field by field (R0407's
                   * predicate rule: every file that compares external_ipl compares these too). */
    }
    return 1;
}

static int machine_wiring_is_sound(const am_machine_t *m)
{
    return m->memory.bus == &m->bus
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

/*
 * Composes a machine, loads the synthetic ROM image, resets it and
 * dismisses the overlay through the memory API (not through a CIA
 * write, which would itself cost an E period and move the phase every
 * group below states). On return: cck 20, E PHASE 0, no debt.
 */
static am_status_t compose_and_reset(am_machine_t *m)
{
    am_status_t status;

    status = am_machine_init(m);
    if (status != AM_OK) {
        return status;
    }
    status = am_memory_load_rom(&m->memory, k_rom_image,
                                (uint32_t)sizeof(k_rom_image));
    if (status != AM_OK) {
        return status;
    }
    status = am_machine_reset(m);
    if (status != AM_OK) {
        return status;
    }
    return am_memory_set_overlay(&m->memory, 0);
}

/* A byte read through the TIMED path - the only path to a CIA register
 * (the storage sextet refuses device windows by design, ADR-0016 U6). */
static uint8_t bus_read8(am_machine_t *m, uint32_t address)
{
    uint8_t value = 0xEEu;

    if (am_memory_read8(&m->memory, address, &value) != AM_OK) {
        return 0xEEu; /* a poison the assertions cannot mistake for $00 or $FF */
    }
    return value;
}

/* ------------------------------------------------------------------ */
/* 1. The per-phase table: one CIA byte read from each of the five     */
/*    reachable E phases costs exactly its printed figure.             */
/* ------------------------------------------------------------------ */

static void test_the_per_phase_cost_table(void)
{
    uint32_t phase;

    printf("test_the_per_phase_cost_table\n");

    for (phase = 0u; phase < AM_TIMING_E_PERIOD_CCK; phase++) {
        am_machine_t m = {0};
        uint64_t before;
        uint8_t value = 0x00u;
        char message[220];

        CHECK(compose_and_reset(&m) == AM_OK, "a machine composes and resets");
        CHECK(m.timing.cck == RESET_END_CCK
                  && m.timing.cck % AM_TIMING_E_PERIOD_CCK == 0u,
              "precondition: reset ends at CCK 20, which is E PHASE 0 - 20 is a "
              "multiple of the E period, so every figure in this file is derived "
              "from the reset state rather than measured out of it");

        /* Drive to the phase under test, deliberately and visibly. */
        CHECK(am_bus_elapse(&m.bus, phase, &m.memory) == AM_OK,
              "idle colour clocks drive the machine to the phase under test");
        snprintf(message, sizeof(message),
                 "the machine is at E phase %u - stated, not inherited", phase);
        CHECK(m.timing.cck % AM_TIMING_E_PERIOD_CCK == (uint64_t)phase, message);

        before = m.timing.cck;
        value = bus_read8(&m, CIAA_REG(AM_CIA_REG_PRA));
        CHECK(value != 0xEEu, "the CIA-A byte read is granted and answered");

        snprintf(message, sizeof(message),
                 "*** an ESYNC cycle starting at E phase %u costs exactly %u CCK "
                 "(%u 68000 clocks) - ADR-0024 D2's table, the cycle completing at "
                 "the next E anchor",
                 phase, (unsigned)k_expected_cost[phase],
                 (unsigned)(k_expected_cost[phase] * AM_TIMING_CPU_CLOCKS_PER_CCK));
        CHECK(m.timing.cck - before == k_expected_cost[phase], message);

        CHECK(m.bus.cycle_cck_debt == 0u,
              "*** and the debt is ZERO on return - ADR-0024 D4: the FULL ESYNC "
              "duration is elapsed inside the call, so the caller's transfer lands "
              "at the anchor and no residue is left for the next settle");
        CHECK(m.timing.cck % AM_TIMING_E_PERIOD_CCK == 0u,
              "the cycle ended ON an E anchor, from every start phase - "
              "cck + 5 + ((5 - cck%5) % 5) = 0 (mod 5) is the algebra the whole "
              "design rests on");
        CHECK(m.bus.cpu_word_cycles == 1u,
              "the grant was COUNTED (ADR-0015 D6, U5's double-charge argument): "
              "cpu_word_cycles is incremented before the wait, because the grant "
              "happened whatever the wait costs");
    }
}

/* ------------------------------------------------------------------ */
/* 2. The two extremes, named: best case at the anchor, worst at the   */
/*    phase that just missed it.                                       */
/* ------------------------------------------------------------------ */

static void test_the_best_and_worst_cases(void)
{
    am_machine_t m = {0};
    uint64_t before;

    printf("test_the_best_and_worst_cases\n");

    CHECK(compose_and_reset(&m) == AM_OK, "a machine composes and resets");
    before = m.timing.cck;
    (void)bus_read8(&m, CIAA_REG(AM_CIA_REG_PRA));
    CHECK(m.timing.cck - before == 5u,
          "*** BEST CASE: an access that arrives exactly on an E anchor costs one "
          "whole E period - 5 CCK = 10 68000 clocks, the figure Figure 10-6 prints "
          "as 20 half-states (F-ES1) and Figure B-4's axis prints as "
          "S0 S2 S4 + 6 wait states + S6 (F-ES4)");

    CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK, "one idle CCK: phase 1, the miss");
    before = m.timing.cck;
    (void)bus_read8(&m, CIAA_REG(AM_CIA_REG_PRA));
    CHECK(m.timing.cck - before == 9u,
          "*** WORST CASE IN THE MODEL: an access that misses the anchor by one CCK "
          "waits out the whole next period - 9 CCK = 18 clocks. Hardware's printed "
          "worst is 19 (F-ES5, Figure B-5's S0 S2 S4 + 15 w + S6): the missing clock "
          "is CC-11's even-grid parity, under which only 5 of E's 10 clock phases "
          "are reachable and these five durations are EXACT, not approximate");
}

/* ------------------------------------------------------------------ */
/* 3. The transfer happens AT THE ANCHOR (ADR-0024 D4) - the           */
/*    observable that separates revision 2 from revision 1.            */
/* ------------------------------------------------------------------ */

static void test_the_transfer_happens_at_the_anchor(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint16_t counter_before;
    uint8_t value;

    printf("test_the_transfer_happens_at_the_anchor\n");

    CHECK(compose_and_reset(&m) == AM_OK, "a machine composes and resets");

    /*
     * CIA-A timer A: latch $1000, loaded from the latch by the high-byte
     * write while stopped (node0139), then started in continuous mode on
     * the E input (node0146). $1000 is far from underflow, so every
     * decrement below is a plain borrow-free decrement of the low byte.
     */
    CHECK(am_memory_write8(&m.memory, CIAA_REG(AM_CIA_REG_TALO), 0x00u) == AM_OK
              && am_memory_write8(&m.memory, CIAA_REG(AM_CIA_REG_TAHI), 0x10u) == AM_OK,
          "timer A's latch is loaded with $1000 while the timer is stopped");
    CHECK(r0561_exact(&m.chipset, 0u).ta.counter == 0x1000u,
          "the high-byte write loaded the counter from the latch (node0139)");
    CHECK(am_memory_write8(&m.memory, CIAA_REG(AM_CIA_REG_CRA),
                           AM_CIA_CR_START) == AM_OK,
          "timer A is STARTed");
    CHECK(m.timing.cck % AM_TIMING_E_PERIOD_CCK == 0u,
          "every one of those three writes was itself an ESYNC cycle, so the machine "
          "sits on an E anchor - which is exactly why the phase has to be driven "
          "deliberately below rather than assumed");
    CHECK(r0561_exact(&m.chipset, 0u).ta.counter == 0x1000u,
          "the counter has not moved yet: the E tick at the anchor fired BEFORE the "
          "write's transfer (CC-12), so START was still clear when it did");

    /* Phase 1: the 9-CCK access, whose wait spans an E boundary at +4
     * that is STRICTLY INTERIOR - and therefore decidable without
     * reference to CC-12's anchor ordering at all. */
    CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK,
          "one idle CCK drives the machine to E phase 1");
    counter_before = r0561_exact(&m.chipset, 0u).ta.counter;
    CHECK(counter_before == 0x1000u, "and no E boundary was crossed doing it");

    before = m.timing.cck;
    value = bus_read8(&m, CIAA_REG(AM_CIA_REG_TALO));
    CHECK(m.timing.cck - before == 9u, "the read costs the phase-1 figure, 9 CCK");
    CHECK(r0561_exact(&m.chipset, 0u).ta.counter == (uint16_t)(counter_before - 2u),
          "the E-wait spanned TWO decrements: one at +4 CCK, strictly interior to "
          "the wait, and one at the anchor itself (CC-12's post-tick ordering)");
    CHECK(value == (uint8_t)((counter_before - 2u) & 0xFFu),
          "*** THE READ RETURNED THE POST-DECREMENT BYTE - the value as of the "
          "cycle's END, which is what 'the data is latched as E goes low internally' "
          "(F-ES2) and 'the processor latches the peripheral data in state 6 ... and "
          "E goes low at this time' (F-ES3) mean in machine time");
    CHECK(value != (uint8_t)(counter_before & 0xFFu),
          "*** and it is NOT the value at the grant, which is the byte revision 1's "
          "transfer-at-grant would have returned - the blocking F-4 the re-attempt "
          "resolved in favour of fidelity. The +4 decrement alone settles this, so "
          "the assertion does not depend on CC-12 being the right edge");
    CHECK(m.bus.cycle_cck_debt == 0u,
          "no residue: the whole 9 CCK were elapsed before the transfer, not 7 with "
          "2 left as debt (re-attempt condition 4)");
}

/* ------------------------------------------------------------------ */
/* 4. Word and long accesses (Gate 2 F-16's invariant).                */
/* ------------------------------------------------------------------ */

static void test_word_and_long_accesses(void)
{
    uint32_t phase;

    printf("test_word_and_long_accesses\n");

    for (phase = 0u; phase < AM_TIMING_E_PERIOD_CCK; phase++) {
        am_machine_t m = {0};
        uint64_t before;
        uint64_t first_cost;
        uint16_t word = 0x0000u;
        uint32_t long_value = 0u;
        char message[220];

        CHECK(compose_and_reset(&m) == AM_OK, "a machine composes and resets");
        CHECK(am_bus_elapse(&m.bus, phase, &m.memory) == AM_OK, "driven to the phase under test");

        /* A word access in a CIA window is ONE cycle (one grant, one
         * class - R0356), whose two bytes resolve independently for the
         * lane composition CC-1 and NOT for a second grant. */
        before = m.timing.cck;
        CHECK(am_memory_read16(&m.memory, CIAA_REG(AM_CIA_REG_PRA) & ~1u,
                               &word) == AM_OK,
              "a CIA-window word read is granted");
        first_cost = m.timing.cck - before;
        snprintf(message, sizeof(message),
                 "a word access is ONE ESYNC cycle: %u CCK at phase %u, the same "
                 "figure a byte access pays - the 68000's data bus is 16 bits and a "
                 "cycle transfers a byte or a word, never more",
                 (unsigned)first_cost, phase);
        CHECK(first_cost == k_expected_cost[phase], message);

        /* A 32-bit access is TWO word cycles. The first ends on an
         * anchor by construction, so the second starts at phase 0. */
        before = m.timing.cck;
        first_cost = esync_cost_at(m.timing.cck);
        CHECK(am_memory_read32(&m.memory, CIAA_REG(AM_CIA_REG_PRA) & ~1u,
                               &long_value) == AM_OK,
              "a CIA-window long read is granted");
        snprintf(message, sizeof(message),
                 "*** the SECOND word cycle of a 32-bit CIA access costs exactly %u "
                 "CCK - always, from every start phase (%u here), because the first "
                 "one ended ON an anchor. F-16's invariant, asserted rather than "
                 "stated",
                 (unsigned)AM_TIMING_E_PERIOD_CCK, phase);
        CHECK((m.timing.cck - before) - first_cost
                  == (uint64_t)AM_TIMING_E_PERIOD_CCK, message);
        CHECK(m.bus.cycle_cck_debt == 0u,
              "and the long access leaves no debt either");
    }
}

/* ------------------------------------------------------------------ */
/* 5. Boundary composition: documented total, plus the E-wait ON TOP   */
/*    (Gate 2 F-7's verified property).                                */
/* ------------------------------------------------------------------ */

static void test_the_e_wait_composes_on_top_of_the_documented_total(void)
{
    uint32_t phase;
    am_machine_t step_machine = {0};
    uint64_t before;

    printf("test_the_e_wait_composes_on_top_of_the_documented_total\n");

    /*
     * (a) At the bus, over the whole table. The shape is one
     * instruction's worth of cycles - three UNCONDITIONED word cycles
     * (chosen so that no H-3 parity wait can enter the measurement and
     * confuse an E wait with an arbitration wait) and one ESYNC cycle -
     * closed with a published n of 16, which is what Table 8-5 prints
     * for MOVE.B (xxx).L,Dn: 16(4/0), documented 8 CCK over 4 granted
     * word cycles, remainder zero.
     */
    for (phase = 0u; phase < AM_TIMING_E_PERIOD_CCK; phase++) {
        am_machine_t m = {0};
        uint64_t start;
        uint64_t duration;
        /* 300, not 240: at 240 this message was SILENTLY TRUNCATED at
         * "the excess survives to the tota" on its first run. snprintf
         * truncates without complaining, and a [PASS] line that stops
         * mid-sentence is a small version of exactly the failure R0387
         * named - an instrument quietly losing part of what it reports.
         * Recorded here rather than fixed in silence. */
        char message[300];

        CHECK(compose_and_reset(&m) == AM_OK, "a machine composes and resets");
        CHECK(am_bus_elapse(&m.bus, phase, &m.memory) == AM_OK, "driven to the phase under test");
        start = m.timing.cck;

        CHECK(am_bus_cpu_cycle(&m.bus, ROM_PROBE, 0, AM_BUS_WIDTH_WORD,
                               AM_BUS_ACCESS_UNCONDITIONED, &m.memory) == AM_OK
                  && am_bus_cpu_cycle(&m.bus, ROM_PROBE + 2u, 0, AM_BUS_WIDTH_WORD,
                                      AM_BUS_ACCESS_UNCONDITIONED, &m.memory) == AM_OK
                  && am_bus_cpu_cycle(&m.bus, ROM_PROBE + 4u, 0, AM_BUS_WIDTH_WORD,
                                      AM_BUS_ACCESS_UNCONDITIONED, &m.memory) == AM_OK
                  && am_bus_settle(&m.bus, &m.memory) == AM_OK,
              "three UNCONDITIONED word cycles - the fetches - cost 2 CCK each");
        CHECK(m.timing.cck - start == 3u * 2u, "6 CCK so far, no wait of any kind");

        duration = esync_cost_at(m.timing.cck);
        CHECK(am_bus_cpu_cycle(&m.bus, CIAA_REG(AM_CIA_REG_PRA), 0,
                               AM_BUS_WIDTH_BYTE, AM_BUS_ACCESS_ESYNC, &m.memory) == AM_OK,
              "and the fourth cycle - the operand, in the CIA window - is ESYNC");
        CHECK(am_bus_instruction_boundary(&m.bus, 16u, &m.memory) == AM_OK,
              "the instruction boundary closes on a published n of 16");

        snprintf(message, sizeof(message),
                 "*** the instruction cost 8 documented CCK + %u CCK of E wait ON "
                 "TOP = %u, never 8 with the wait absorbed inside it (F-7). "
                 "`granted_cck` stays the NOMINAL 4 x 2 = 8, which is exactly why "
                 "the remainder is 0 and the excess survives to the total",
                 (unsigned)(duration - 2u),
                 (unsigned)(8u + (duration - 2u)));
        CHECK(m.timing.cck - start == 8u + (duration - 2u), message);
        CHECK(m.bus.cpu_word_cycles == 0u && m.bus.cycle_cck_debt == 0u,
              "and the boundary left no debt and no carried count");
    }

    /*
     * (b) The same property at the machine, through a real instruction.
     * MOVE.B ($00BFE001).L,D0 = $1039 $00BF $E001. From the reset end
     * state the three fetches are granted on even slots at CCK 20, 22
     * and 24, so the operand cycle starts at CCK 26 - E phase 1, the
     * 9-CCK case - and the step costs 8 + 7 = 15 CCK.
     */
    CHECK(am_machine_init(&step_machine) == AM_OK, "a second machine composes");
    CHECK(am_memory_load_rom(&step_machine.memory, k_rom_image,
                             (uint32_t)sizeof(k_rom_image)) == AM_OK,
          "with the same synthetic reset vectors");
    am_memory_storage_write16(&step_machine.memory, PROGRAM_BASE, 0x1039u);
    am_memory_storage_write16(&step_machine.memory, PROGRAM_BASE + 2u, 0x00BFu);
    am_memory_storage_write16(&step_machine.memory, PROGRAM_BASE + 4u, 0xE001u);
    CHECK(am_machine_reset(&step_machine) == AM_OK, "and resets");
    CHECK(am_memory_set_overlay(&step_machine.memory, 0) == AM_OK,
          "the overlay is dismissed so the seeded program is what the CPU fetches");

    before = step_machine.timing.cck;
    CHECK(am_machine_step(&step_machine) == AM_OK,
          "one step of MOVE.B ($00BFE001).L,D0 returns AM_OK");
    CHECK(step_machine.cpu.last_instruction_timing.n == 16u,
          "the instruction publishes Table 8-5's 16(4/0)");
    CHECK(step_machine.cpu.pc == PROGRAM_BASE + 6u, "and it really executed");
    CHECK(step_machine.timing.cck - before == 12u,
          "*** the step costs 12 CCK, and the E-clock fidelity is INTACT: the CIA operand "
          "cycle still E-synchronises and pays its wait (4 CCK of E wait over the 8 CCK of "
          "base bus time). R0425 (ADR-0035) shifted the ABSOLUTE timing: the opcode fetch is "
          "no longer part of this instruction (it was prefetched by a predecessor / the reset "
          "boundary), so the operand cycle starts earlier and lands on a different E phase "
          "than the pre-prefetch CCK 26 - the operand E-syncs correctly at its new phase. The "
          "cold-post-reset opcode being free (X-P15 reset-fill deferred to level-2) is the "
          "reason this cold instance runs 3 CCK lighter than the pre-prefetch 15");
    CHECK(step_machine.timing.cck % AM_TIMING_E_PERIOD_CCK == 2u,
          "and the instruction ends 2 CCK PAST an E anchor: the E-synced operand still ends on "
          "the anchor, but under the prefetch model the last bus cycle is now the TAIL "
          "fetch-ahead (a normal chip read, +2 CCK), not the operand - ADR-0035's tail "
          "placement, the cycle-exact placement being the Visual68000 level-2 residual");
}

/* ------------------------------------------------------------------ */
/* 6. The other two classes are untouched (ADR-0016 D3's invariant,    */
/*    as redefined: identical FOR THE TWO ORIGINAL CLASSES).           */
/* ------------------------------------------------------------------ */

static void test_the_other_classes_are_unchanged(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint16_t word = 0u;

    printf("test_the_other_classes_are_unchanged\n");

    CHECK(compose_and_reset(&m) == AM_OK, "a machine composes and resets");
    CHECK(m.timing.hpos % 2u == 0u, "precondition: reset ends on an EVEN slot");

    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, CHIP_PROBE, &word) == AM_OK,
          "a chip-RAM word read is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "chip RAM from an even slot still costs 2 CCK - ARBITRATED, unchanged by "
          "R0408 and by construction: the class branch is on ESYNC alone");

    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, ROM_PROBE, &word) == AM_OK,
          "a ROM word read is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "ROM from an even slot still costs 2 CCK - UNCONDITIONED, unchanged");

    CHECK(am_timing_tick(&m.timing) == AM_OK && m.timing.hpos % 2u == 1u,
          "one manual tick lands the beam on an odd slot");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, ROM_PROBE, &word) == AM_OK,
          "a ROM word read from an odd slot is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "ROM from an ODD slot still costs 2 CCK - UNCONDITIONED skips the "
          "eligibility wait, exactly as R0356 left it");

    CHECK(m.timing.hpos % 2u == 1u, "still on an odd slot");
    before = m.timing.cck;
    CHECK(am_memory_read16(&m.memory, CHIP_PROBE, &word) == AM_OK,
          "a chip-RAM word read from an odd slot is granted");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK && m.timing.cck - before == 2u,
          "chip RAM from an odd slot costs 2 CCK - R0506: no parity denial, the odd "
          "slot is open. The E clock does not reach the arbitrated world at all");

    CHECK(am_bus_cpu_cycle(&m.bus, CHIP_PROBE, 0, AM_BUS_WIDTH_WORD,
                           (am_bus_access_class_t)3, &m.memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** a class outside the enumeration is still REFUSED, never defaulted or "
          "clamped (ADR-0016 D3/C7) - the guard learned a third value, not a "
          "fall-through");
}

/* ------------------------------------------------------------------ */
/* 7. Determinism: R0408 adds no state, so two machines fed the same   */
/*    script stay byte-identical.                                      */
/* ------------------------------------------------------------------ */

static void test_determinism(void)
{
    am_machine_t a = {0};
    am_machine_t b = {0};
    uint32_t i;
    int diverged = 0;

    printf("test_determinism\n");

    CHECK(compose_and_reset(&a) == AM_OK && compose_and_reset(&b) == AM_OK,
          "two machines compose and reset identically");
    CHECK(machine_state_equal(&a, &b), "and start in equal state");

    /* A script that visits every phase and both windows, with idle
     * elapses of coprime length so the phase really does walk. */
    for (i = 0u; i < 40u; i++) {
        (void)bus_read8(&a, CIAA_REG(AM_CIA_REG_PRA));
        (void)bus_read8(&b, CIAA_REG(AM_CIA_REG_PRA));
        (void)am_memory_write8(&a.memory, CIAB_REG(AM_CIA_REG_TALO), (uint8_t)i);
        (void)am_memory_write8(&b.memory, CIAB_REG(AM_CIA_REG_TALO), (uint8_t)i);
        (void)am_bus_elapse(&a.bus, (i % 7u) + 1u, &a.memory);
        (void)am_bus_elapse(&b.bus, (i % 7u) + 1u, &b.memory);
        if (!machine_state_equal(&a, &b)) {
            diverged = 1;
        }
    }
    CHECK(!diverged,
          "*** forty rounds of E-synchronized access at walking phases leave the two "
          "machines in byte-identical state at every round - R0408 adds NO new "
          "state anywhere, because the cost is a function of `cck` alone");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "and the wiring both machines were compared WITHOUT is still sound - the "
          "checked fact that licenses excluding it");

    /* The negative control: the comparison really can see a difference.
     * [R0561, 2026-11-15 - ADR-0022 Amendment A1 D6 (a): the ONE admitted WRITE of a chipset CIA's stored counter in the tests
     * (tests/check_cia_lazy_structure.sh pins it by file and function). It stays a write of the stored field: both machines have
     * identical call histories, hence identical debts, and CIA-A's Timer A is stopped here, so the stored counter is the exact
     * one and the flipped bit is a flipped bit of the exact counter, which am_chipset_state_equal compares (A1 D5 O6).] */
    a.chipset.cia_a.ta.counter = (uint16_t)(a.chipset.cia_a.ta.counter ^ 0x0001u);
    CHECK(!machine_state_equal(&a, &b),
          "negative control: a single flipped counter bit IS seen - the equality "
          "helper is not vacuous");
}

/* ------------------------------------------------------------------ */
/* 8. Trace visibility (Gate 2 F-15, contracts fixed by ADR-0024).     */
/* ------------------------------------------------------------------ */

#define TRACE_CAP 16
static am_bus_trace_record_t g_records_a[TRACE_CAP];
static am_bus_trace_record_t g_records_b[TRACE_CAP];

static void test_the_trace_exposes_the_e_wait(void)
{
    am_machine_t m = {0};
    am_bus_trace_t tr;
    uint64_t start;
    uint64_t duration;

    printf("test_the_trace_exposes_the_e_wait\n");

    CHECK(sizeof(am_bus_trace_record_t) == 24u,
          "the record is STILL exactly 24 bytes - the E wait came out of the "
          "reserved word, not out of the byte-comparison contract (ADR-0024, "
          "re-attempt condition 4(ii))");

    CHECK(compose_and_reset(&m) == AM_OK, "a machine composes and resets");
    CHECK(am_bus_trace_attach(&m.bus, &tr, g_records_a, TRACE_CAP) == AM_OK,
          "a trace is attached");

    /* Phase 1, so the E wait is the interesting 9 rather than the
     * minimum 5, and so `waits` staying 0 means something. */
    CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK, "driven to E phase 1");
    start = m.timing.cck;
    duration = esync_cost_at(start);
    (void)bus_read8(&m, CIAA_REG(AM_CIA_REG_PRA));

    CHECK(tr.count == 1u && tr.dropped == 0u, "one record, nothing dropped");
    CHECK(tr.records[0].kind == (uint8_t)AM_BUS_TRACE_CYCLE
              && tr.records[0].cls == (uint8_t)AM_BUS_ACCESS_ESYNC,
          "it is a CYCLE record of the new class");
    CHECK(tr.records[0].e_wait == (uint16_t)duration,
          "*** the record carries the ESYNC cycle's own duration - 9 CCK here - in a "
          "SIBLING field, so what the E clock cost is visible to a reference-trace "
          "comparison at all");
    CHECK(tr.records[0].waits == 0u,
          "*** and `waits` is UNTOUCHED at 0 - it is H-3's observable, 'CCK spent "
          "denied before the grant', and overloading it would have destroyed the "
          "instrument R0396 built to settle H-3 (condition 4(i))");
    CHECK(tr.records[0].cck == start + duration,
          "*** `cck` is the machine time AT THE TRANSFER, which under D4 is the "
          "anchor - so the record is written AFTER the wait and keeps its documented "
          "meaning (condition 4(iii))");
    /*
     * R0410 (ADR-0026 Decision 3): this assertion used to read
     * `reserved == 0` and to say "the remaining half of the reserved
     * word is still zero". There is no reserved half any more -
     * `steal_wait` consumed it - and the check is kept rather than
     * deleted because the field it now names has a REAL statement to
     * make here: an ESYNC cycle skips the eligibility loop entirely
     * (ADR-0024 D2), so nothing can steal a slot from it and the
     * counter is structurally zero. ADR-0026 named
     * test_bus_trace.c:46 as the one test-semantics change; this
     * SECOND site is the ADR's enumeration being one short, recorded
     * as a Gate 3 rule-14 item rather than quietly fixed.
     */
    CHECK(tr.records[0].steal_wait == 0u,
          "*** and steal_wait is 0 - an ESYNC cycle runs no eligibility loop at all, "
          "so bitplane theft cannot reach it: the field that replaced the last "
          "reserved half is structurally zero for this class");

    /* An ARBITRATED cycle in the same trace: e_wait is zero there, and
     * `waits` is where its cost shows up. The two are not the same
     * quantity and the trace does not pretend they are. */
    CHECK(am_timing_tick(&m.timing) == AM_OK && m.timing.hpos % 2u == 1u,
          "one manual tick lands the beam on an odd slot");
    CHECK(am_bus_cpu_cycle(&m.bus, CHIP_PROBE, 0, AM_BUS_WIDTH_WORD,
                           AM_BUS_ACCESS_ARBITRATED, &m.memory) == AM_OK,
          "an ARBITRATED cycle from an odd slot is granted at once (R0506)");
    CHECK(tr.count == 2u && tr.records[1].waits == 0u
              && tr.records[1].e_wait == 0u,
          "*** its record carries waits == 0 and e_wait == 0 - two different fields, "
          "neither borrowing the other's meaning; R0506 retired the parity wait the "
          "first used to show");

    /* And the comparison mode can SEE the new field: an instrument that
     * carries a quantity it cannot compare is the R0387 defect. */
    {
        am_bus_trace_t tb;
        am_bus_trace_divergence_t d;

        memset(&tb, 0, sizeof(tb));
        tb.records = g_records_b;
        tb.capacity = TRACE_CAP;
        tb.count = tr.count;
        memcpy(g_records_b, g_records_a, tr.count * sizeof(am_bus_trace_record_t));
        CHECK(am_bus_trace_compare(&tr, &tb, &d) == AM_OK && d.diverged == 0,
              "two identical traces do not diverge");
        g_records_b[0].e_wait = (uint16_t)(g_records_b[0].e_wait + 1u);
        CHECK(am_bus_trace_compare(&tr, &tb, &d) == AM_OK && d.diverged == 1
                  && d.index == 0u && d.field != NULL
                  && strcmp(d.field, "E wait") == 0,
              "*** and a difference in the E wait alone IS reported, at its index and "
              "by its name - a field the comparison could not see would be a "
              "quantity the trace only pretends to carry");
    }
}

int main(void)
{
    printf("=== Aminds R0408 - E-Synchronized Access (ADR-0024) ===\n\n");

    test_the_per_phase_cost_table();
    test_the_best_and_worst_cases();
    test_the_transfer_happens_at_the_anchor();
    test_word_and_long_accesses();
    test_the_e_wait_composes_on_top_of_the_documented_total();
    test_the_other_classes_are_unchanged();
    test_determinism();
    test_the_trace_exposes_the_e_wait();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
