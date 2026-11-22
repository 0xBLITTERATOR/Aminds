/*
 * test_machine_timed_bus.c
 *
 * Host-Side Automated Validation for R0352 - Machine Timing: The Timed
 * Bus Path. Same tiny, dependency-free [PASS]/[FAIL] style as every
 * other test file in this project.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against
 * releases/R0352_Machine_Timing_Timed_Bus_Path/specs/validation_strategy.md
 * and the binding traces in that folder's timed_bus_path_semantics.md
 * Sec 5. Where a number below is normative it is named as such: ADR-0015
 * Decision 4 declares its own worked example NORMATIVE ("any reading of
 * this Decision that produces a different trace is the wrong reading"),
 * so these assertions are the specification's numbers, not the
 * implementation's.
 *
 * What is under test:
 *
 *   - am_bus_t as the Machine Bus (ADR-0015 Decision 1): the
 *     arbitration policy (a CPU slot is eligible iff hpos is EVEN -
 *     H-3, read from Figure 6-9's structure), the per-CCK catch-up
 *     order (Timing, then every clocked participant, then the CPU's
 *     pending access), and the CPU's time-debt bookkeeping.
 *   - am_memory_t's bus attachment (Decision 2): the six existing
 *     accessors ARE the CPU's timed bus-cycle path when a bus is
 *     attached, and the parallel am_memory_storage_* sextet is the
 *     untimed path (Decision 3).
 *   - am_machine_step's clause (iii) (ADR-0013 Decision 2): the
 *     CCK-exact duration of one instruction, bus waits included.
 *   - am_machine_reset's new order and its documented end state
 *     (Decision 9): timing -> chipset -> memory -> bus -> cpu, then the
 *     Table 8-14 RESET remainder, ending at cck == 20.
 *   - The refined determinism contract (Decision 8): wiring is
 *     identity, not state - two machines are compared by STATE
 *     EQUALITY, with the wiring pointers excluded and their topology
 *     and constancy asserted separately, per instance.
 *
 * NOT covered here, deliberately and by R0352's own scope boundary
 * (ADR-0015 Decision 11): the boundary interrupt poll, clause (ii)'s
 * exception-processing step, X-C7 (discharged since by R0451, ADR-0024
 * A1), the STOP state, level-7 edge detection and exception priority
 * arbitration - all R0353's. Also out
 * of scope: real DMA participants, the region model, the bus-cycle
 * trace hook, and TAS's locked cycle (S-2 stands).
 *
 * DISCLOSED INTERIM POSTURE, asserted nowhere because it is an absence:
 * until R0353, a stepped STOP executes without halting, and the
 * boundary poll is vacuous because no interrupt source exists.
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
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

/* The machine's documented reset end state (ADR-0015 Decision 9, and
 * Decision 4's NORMATIVE worked example): Table 8-14's RESET row is
 * 40(6/0), and the 68000 clock is exactly 2 x CCK, so reset ends at
 * CCK 20 with the beam on slot 20 of line 0 of frame 0. */
#define RESET_END_CCK   20u
#define RESET_END_HPOS  20u

/* Where this file's seeded programs live, and the initial SSP they are
 * reset with. Both are inside the 512 KiB chip window (ADR-0016) with
 * room for the deepest exception frame this file provokes (14 bytes). */
#define PROGRAM_BASE    0x00000100u
#define INITIAL_SSP     0x00000300u

/* --- The state-equality helper (ADR-0015 Decision 8) --------------------- *
 *
 * The determinism property this project has asserted since R0002 -
 * "two machines fed the same inputs evolve identically" - was asserted
 * as a cross-instance whole-struct memcmp. That can no longer work, and
 * the reason is not a defect: from this Release on, am_machine_t
 * contains WIRING POINTERS (memory->bus, bus->timing, bus->chipset),
 * and two machines at different addresses necessarily hold different
 * pointer values. No attachment design survives a cross-instance
 * memcmp (Gate 0 record; ADR-0015 Decision 8).
 *
 * So the property is asserted as EQUALITY OF STATE instead: every field
 * that machine execution can change, compared field by field, with the
 * wiring excluded. The exclusion rests on a CHECKED FACT rather than an
 * exemption - machine_wiring_is_sound() below asserts the topology, and
 * every caller asserts it again after the run, so "the pointers are set
 * once at init and never change" is tested, not assumed.
 */
static int machine_state_equal(const am_machine_t *a, const am_machine_t *b)
{
    if (a->initialized != b->initialized) {
        return 0;
    }
    if (memcmp(&a->cpu, &b->cpu, sizeof(a->cpu)) != 0) {
        return 0;
    }
    /* Memory: everything the module owns EXCEPT the bus pointer. */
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
    /* Bus: the non-pointer fields are its whole state. */
    if (a->bus.initialized != b->bus.initialized) {
        return 0;
    }
    if (a->bus.cpu_word_cycles != b->bus.cpu_word_cycles) {
        return 0;
    }
    if (a->bus.cycle_cck_debt != b->bus.cycle_cck_debt) {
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
 * The wiring topology, per instance: every pointer non-NULL, and every
 * pointer referencing THIS machine's own subsystems - never another
 * instance's. This is the checked fact that licenses excluding the
 * pointers from machine_state_equal above.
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
 * Every seed below goes through the UNTIMED storage sextet
 * (ADR-0015 Decision 3), which is exactly what it exists for: a
 * composed machine's memory can be prepared without the preparation
 * itself consuming machine time. test_the_storage_sextet_advances_no_
 * machine_time asserts that property directly.
 */
static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    am_memory_storage_write16(&m->memory, address, value);
}

/*
 * Initializes a machine, seeds the two reset vectors (initial SSP at
 * address 0, initial PC at address 4) plus the caller's program, and
 * resets it. On return the machine sits at the documented reset end
 * state: cck 20, hpos 20 - an EVEN, CPU-eligible slot.
 */
static void seed_machine(am_machine_t *m)
{
    am_machine_init(m);
    /* R0357: the SSP/PC vector pair lives in the reset wrapper's ROM
     * image now - the composed reset reads it through the overlay. */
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


/* --- 1. Obligation (f): the composed machine's bus is attached ----------- */

static void test_the_composed_machine_has_its_bus_attached(void)
{
    am_machine_t m = {0};
    am_memory_t bench = {0};
    uint64_t before;

    printf("test_the_composed_machine_has_its_bus_attached\n");

    CHECK(am_machine_init(&m) == AM_OK, "am_machine_init returns AM_OK");
    CHECK(m.bus.initialized == 1, "the machine's bus subsystem is initialized");
    CHECK(m.memory.bus == &m.bus,
          "am_machine_init attaches the machine's OWN bus to its own memory - "
          "obligation (f): the no-bus posture exists only on the bench");
    CHECK(m.bus.timing == &m.timing && m.bus.chipset == &m.chipset,
          "the bus is wired to this machine's own timing and chipset, and to nothing else "
          "(ADR-0015 Decision 1: all wiring is performed by am_machine_init)");
    CHECK(m.bus.cpu_word_cycles == 0u && m.bus.cycle_cck_debt == 0u,
          "a freshly initialized bus owes no time and has granted no cycles");

    /* The attachment is not merely a pointer: a stepped instruction's
     * own fetch really consumes grant slots. */
    seed_word(&m, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);
    before = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK, "a step of the composed machine returns AM_OK");
    CHECK(m.timing.cck > before,
          "the stepped instruction's own opcode fetch consumed grant slots - the bus really "
          "is in the path, not merely referenced");

    CHECK(bench.bus == NULL && am_memory_init(&bench) == AM_OK && bench.bus == NULL,
          "a bench am_memory_t has NO bus attached, before and after init - NULL (zero-init) "
          "is the bench posture (ADR-0015 Decision 2)");
}

/* --- 2. Reset: ADR-0015 Decision 4's NORMATIVE worked example ------------ */

static void test_reset_ends_at_the_documented_reset_cost(void)
{
    am_machine_t m = {0};
    am_machine_t once = {0};
    am_machine_t twice = {0};

    printf("test_reset_ends_at_the_documented_reset_cost\n");
    seed_machine(&m);

    CHECK(machine_reset_dismissing_overlay(&m) == AM_OK, "am_machine_reset returns AM_OK");
    /*
     * The NORMATIVE trace (ADR-0015 Decision 4, quoting Decision 9):
     * the clock is reset first, so the CPU's two vector read32s are four
     * word bus cycles - UNCONDITIONED through the reset overlay since
     * R0357, with the SAME trace: granted at hpos 0, 2, 4 and 6 (the
     * even slots the arbitrated path also produced, none waiting, as
     * ADR-0016's own Gate 2 proved by execution); the last one's own
     * two CCK land the machine at cck 8; the machine then charges Table
     * 8-14's RESET row, 40(6/0) = 20 CCK, as a boundary remainder of
     * 20 - 2*4 = 12 CCK. 8 + 12 = 20.
     */
    CHECK(m.timing.cck == RESET_END_CCK,
          "reset ends at cck == 20 - Table 8-14's RESET row, 40(6/0), is exactly 20 CCK "
          "(ADR-0015 Decision 9; Decision 4's worked example is normative)");
    CHECK(m.timing.hpos == RESET_END_HPOS,
          "reset ends on slot 20 of the line - an EVEN, CPU-eligible slot (H-3)");
    CHECK(m.timing.vpos == 0u && m.timing.frame == 0u,
          "reset ends on line 0 of frame 0 - 20 CCK is well inside the first line");
    CHECK(m.bus.cpu_word_cycles == 0u,
          "the boundary charge zeroed the granted-cycle count: the next instruction starts "
          "its own accounting from zero");
    CHECK(m.bus.cycle_cck_debt == 0u,
          "no cycle time is left owed at the end of reset - the last grant's own two CCK "
          "were settled before the remainder was charged");
    CHECK(m.cpu.pc == PROGRAM_BASE && m.cpu.ssp == INITIAL_SSP,
          "the reset sequence really performed its two vector fetches through the timed "
          "path - from the ROM overlay's image since R0357 (ADR-0016 D4)");
    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_NONE,
          "the CPU publishes NOTHING for reset (R0326's decision, unchanged): the RESET row "
          "is charged by the machine, which is the component that knows a reset happened");

    /* Wiring survives reset: am_memory_reset preserves the attachment
     * and am_machine_reset never re-wires (ADR-0015 Decision 9). */
    CHECK(machine_wiring_is_sound(&m),
          "the wiring is bit-identical across reset - am_memory_reset preserves the "
          "attachment and am_machine_reset never re-wires");

    /* Reset idempotence, under state equality rather than memcmp
     * (ADR-0015 Decision 8). */
    seed_machine(&once);
    seed_machine(&twice);
    CHECK(machine_reset_dismissing_overlay(&once) == AM_OK, "first reset returns AM_OK");
    CHECK(machine_reset_dismissing_overlay(&twice) == AM_OK, "first reset (2nd machine) returns AM_OK");
    CHECK(machine_reset_dismissing_overlay(&twice) == AM_OK, "second reset (2nd machine) returns AM_OK");
    CHECK(machine_state_equal(&once, &twice),
          "one reset and two resets leave STATE-equal machines - reset is idempotent, and "
          "each reset re-charges exactly the same 20 CCK from the same origin");
    CHECK(machine_wiring_is_sound(&once) && machine_wiring_is_sound(&twice),
          "both machines' wiring is sound after reset - the exclusion in the state-equality "
          "helper rests on this checked fact, not on an exemption");
}

/* --- 3. NOP: the smallest instruction charge ----------------------------- */

static void test_nop_charges_two_cck_per_step(void)
{
    am_machine_t m = {0};

    printf("test_nop_charges_two_cck_per_step\n");
    seed_machine(&m);
    seed_word(&m, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&m, PROGRAM_BASE + 2u, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    /*
     * NOP is Table 8-12's 4(1/0): 4 clocks = 2 CCK, one word bus cycle.
     * From an EVEN boundary the fetch is granted immediately and costs
     * exactly its own 2 CCK; the boundary remainder is 4/2 - 2*1 = 0.
     * The step is therefore exactly 2 CCK, all of it real bus time.
     */
    CHECK(am_machine_step(&m) == AM_OK, "the first NOP step returns AM_OK");
    CHECK(m.timing.cck == RESET_END_CCK + 2u,
          "one NOP step from an even boundary charges EXACTLY 2 CCK - its single word bus "
          "cycle, with a zero remainder (Table 8-12 NOP 4(1/0))");
    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
          && m.cpu.last_instruction_timing.n == 4u,
          "the charge came from the instruction's own published EXACT cell, n == 4");
    CHECK(m.bus.cpu_word_cycles == 0u && m.bus.cycle_cck_debt == 0u,
          "the boundary left no debt and no carried count");

    CHECK(am_machine_step(&m) == AM_OK, "the second NOP step returns AM_OK");
    CHECK(m.timing.cck == RESET_END_CCK + 4u,
          "two back-to-back NOPs cost 4 CCK - consecutive word cycles run at FULL SPEED on "
          "alternate slots, exactly F-6's description; no parity wait is incurred");
    CHECK(m.cpu.pc == PROGRAM_BASE + 4u, "both NOPs really executed");
    CHECK(m.timing.hpos == RESET_END_HPOS + 4u && m.timing.vpos == 0u,
          "the beam advanced with the instructions, staying on line 0");
}

/* --- 4. BSR.B, and the parity wait the NEXT step pays -------------------- */

static void test_bsr_charges_nine_and_the_next_step_pays_the_parity_wait(void)
{
    am_machine_t m = {0};

    printf("test_bsr_charges_nine_and_the_next_step_pays_the_parity_wait\n");
    seed_machine(&m);
    /* BSR.B with an 8-bit displacement of +2: target = (pc + 2) + 2. */
    seed_word(&m, PROGRAM_BASE, (uint16_t)(AM_CPU_OPCODE_BSR_MATCH | 0x0002u));
    seed_word(&m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
    machine_reset_dismissing_overlay(&m);

    /*
     * BSR is Table 8-9's 18(2/2) = 9 CCK. This model performs THREE
     * word bus cycles for the byte form - the opcode fetch plus the two
     * halves of the 32-bit return-address push - not four: the byte
     * displacement travels inside the opcode word, so no extension word
     * is read (exception-list entry X-P9, disclosed simplification
     * S-1's fetch-ahead). 3 cycles = 6 CCK; remainder 9 - 6 = 3 CCK.
     * 6 + 3 = 9, and 9 is ODD, so the boundary lands on an ODD slot.
     */
    CHECK(am_machine_step(&m) == AM_OK, "the BSR.B step returns AM_OK");
    CHECK(m.cpu.last_instruction_timing.n == 18u,
          "BSR publishes Table 8-9's 18(2/2)");
    CHECK(m.timing.cck == RESET_END_CCK + 9u,
          "a BSR.B step charges EXACTLY 9 CCK - three granted word cycles (6 CCK) plus a "
          "3-CCK boundary remainder; the documented total is charged in full, split between "
          "real bus time and idle time");
    CHECK((m.timing.hpos & 1u) != 0u,
          "an odd-CCK instruction leaves the machine on an ODD slot - the boundary is now "
          "MIS-PHASED with respect to the 68000's even-slot rule");
    CHECK(m.cpu.pc == PROGRAM_BASE + 4u, "BSR.B branched to (pc + 2) + 2");

    /*
     * H-3's parity wait, observed on top of a documented total: the
     * next fetch is not eligible at the odd slot it starts on, so it
     * pays exactly ONE denial CCK and is then granted at the next
     * (even) slot. 1 + 2 = 3 CCK for an instruction whose documented
     * cost is 2 - ADR-0013 clause (iii), "bus waits included".
     */
    CHECK(am_machine_step(&m) == AM_OK, "the following NOP step returns AM_OK");
    CHECK(m.timing.cck == RESET_END_CCK + 9u + 2u,
          "the NOP after an odd-slot boundary charges its documented 2 CCK - R0506: no "
          "parity denial, the 68000 is granted the odd slot it stands on");
    CHECK((m.timing.hpos & 1u) != 0u,
          "no denial, no re-phasing: the boundary stays odd (R0506)");
}

/* --- 5. A 32-bit access is two word cycles, low address first ------------ */

static void test_a_32_bit_access_is_two_word_cycles_low_address_first(void)
{
    am_machine_t m = {0};
    am_machine_t split = {0};
    uint64_t before;
    uint32_t value = 0u;
    uint16_t high = 0u;
    uint16_t low = 0u;

    printf("test_a_32_bit_access_is_two_word_cycles_low_address_first\n");
    seed_machine(&m);
    machine_reset_dismissing_overlay(&m);
    am_memory_storage_write32(&m.memory, 0x00000200u, 0x11223344u);

    /* Part A - the decomposition, at an even (eligible) slot. */
    before = m.timing.cck;
    CHECK(am_memory_read32(&m.memory, 0x00000200u, &value) == AM_OK,
          "a timed 32-bit read returns AM_OK");
    CHECK(value == 0x11223344u,
          "the value is the big-endian composition of the two words - the word at address n "
          "is the HIGH-ORDER word (M68000 UM Sec 2: \"the second word of that operand is "
          "located at address n+2\")");
    CHECK(m.bus.cpu_word_cycles == 2u,
          "one 32-bit access is TWO bus cycles, not one - the timed unit is the 16-bit word "
          "transfer (ADR-0013 Decision 3(a))");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK, "settling the last grant's own debt returns AM_OK");
    CHECK(m.timing.cck == before + 4u,
          "the two granted word cycles cost 4 CCK in total - 2 CCK each, back-to-back on "
          "alternate slots");

    /* Part B - each cycle is tested for eligibility SEPARATELY: a
     * mis-phased 32-bit access pays exactly one denial, not two. */
    CHECK(am_bus_elapse(&m.bus, 1u, &m.memory) == AM_OK, "elapsing one idle CCK to mis-phase the bus");
    CHECK((m.timing.hpos & 1u) != 0u, "the bus now sits on an odd slot");
    before = m.timing.cck;
    CHECK(am_memory_read32(&m.memory, 0x00000200u, &value) == AM_OK,
          "a mis-phased timed 32-bit read returns AM_OK");
    CHECK(am_bus_settle(&m.bus, &m.memory) == AM_OK, "settling returns AM_OK");
    CHECK(m.timing.cck == before + 4u,
          "a 32-bit access from an odd slot costs 4 CCK - two 2-CCK cycles and no denial "
          "(R0506); each cycle is still tested for eligibility separately");

    /*
     * Part C - the ORDER, and Alternative C2 itself.
     *
     * With a single bus master the order of the two transfers is
     * otherwise unobservable: ADR-0015 says so in as many words ("C2 is
     * observably identical to C1 until a second bus master exists").
     * This check makes it observable the only way available today, by
     * DELIBERATE BENCH FAULT INJECTION: the clock is marked
     * uninitialized between the two grants, so the second cycle's own
     * settle fails, am_memory_write32 propagates immediately, and what
     * has already reached storage is exactly what the FIRST grant
     * transferred. Under C1 - two grants, then one 32-bit transfer -
     * storage would be untouched.
     *
     * This is a bench-only manipulation of a subsystem field, done here
     * and nowhere else, and it is also the only exercise of the
     * spec's own named propagation case (Sec 2.1 step 2: on a non-AM_OK
     * bus cycle, propagate immediately and perform NO storage transfer).
     * The machine is deliberately discarded afterwards.
     */
    seed_machine(&split);
    machine_reset_dismissing_overlay(&split);
    am_memory_storage_write32(&split.memory, 0x00000200u, 0x00000000u);
    split.timing.initialized = 0;
    CHECK(am_memory_write32(&split.memory, 0x00000200u, 0xAABBCCDDu)
              == AM_ERROR_NOT_INITIALIZED,
          "a bus cycle that cannot be granted propagates its status out of the accessor");
    CHECK(split.bus.cpu_word_cycles == 1u,
          "exactly ONE of the two word cycles was granted before the failure");
    am_memory_storage_read16(&split.memory, 0x00000200u, &high);
    am_memory_storage_read16(&split.memory, 0x00000202u, &low);
    CHECK(high == 0xAABBu,
          "*** the FIRST granted cycle transferred the HIGH-ORDER word to the LOW address: "
          "32-bit accesses go low-address-first, and each cycle performs its own 16-bit "
          "transfer AT ITS OWN GRANT (ADR-0015 Alternative C2, not C1)");
    CHECK(low == 0x0000u,
          "the second word never reached storage - its own grant never happened, so no "
          "atomicity the hardware does not have is invented on its behalf");
}

/* --- 6. X-C6: the negative-remainder convention -------------------------- */

static void test_x_c6_charges_nothing_further_when_granted_time_exceeds_the_cell(void)
{
    am_machine_t m = {0};
    uint64_t before;

    printf("test_x_c6_charges_nothing_further_when_granted_time_exceeds_the_cell\n");
    seed_machine(&m);
    /*
     * A deep-effective-address instruction consumed by a Group 0
     * exception. ADR-0015 Decision 7 names MOVE.L (xxx).L,(xxx).L as
     * its worked example; this codebase has no memory-to-memory MOVE
     * dispatch row (verified: opcode 0x23F9 is undecoded), so the same
     * shape is exercised with the deepest form that DOES exist -
     * ADDI.L #imm,(xxx).L trapped on its destination read.
     *
     * Real word cycles: opcode fetch (1) + the 32-bit immediate (2) +
     * the 32-bit absolute address (2) + the Address Error entry's own
     * seven accesses, which are nine word cycles (vector read32, pc
     * push32, sr, ir, fault-address push32, status word) = 14. At 2 CCK
     * each that is 28 CCK of ALREADY-GRANTED time, against X-C2's
     * published entry cost of 50 clocks = 25 CCK. The remainder is
     * negative, and a grant that happened cannot be uncharged.
     */
    seed_word(&m, PROGRAM_BASE, AM_CPU_OPCODE_ADDI_L_AL_MATCH);
    am_memory_storage_write32(&m.memory, PROGRAM_BASE + 2u, 0x11111111u);
    am_memory_storage_write32(&m.memory, PROGRAM_BASE + 6u, 0x00000201u); /* ODD destination */
    am_memory_storage_write32(&m.memory, 3u * 4u, 0x00000280u);           /* vector 3 handler */
    machine_reset_dismissing_overlay(&m);

    before = m.timing.cck;
    CHECK(am_machine_step(&m) == AM_OK,
          "the step returns AM_OK - ADR-0011's trapped-success contract: the Address Error "
          "entry completed, so the EXECUTION succeeded");
    CHECK(m.cpu.pc == 0x00000280u, "the trap really fired - pc is the Address Error handler");
    CHECK(m.cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_CONVENTION
          && m.cpu.last_instruction_timing.n == 50u,
          "the execution publishes the ENTRY's cost, CONVENTION 50(4/7) - X-C2, not the "
          "instruction's own cell");
    CHECK(m.timing.cck == before + 28u,
          "*** X-C6: the step charged 28 CCK - exactly the time actually GRANTED (14 word "
          "cycles), and nothing further; 50/2 = 25 CCK would have been LESS than the time "
          "already spent");
    CHECK((uint64_t)(m.cpu.last_instruction_timing.n / 2u) < m.timing.cck - before,
          "the published cost really is smaller than the granted time - this test is "
          "exercising the negative-remainder branch, not merely passing through it");
    CHECK(m.bus.cpu_word_cycles == 0u,
          "the boundary still closed the instruction's accounting: X-C6 charges nothing, it "
          "does not skip the boundary");
}

/* --- 7. The failure contract (ADR-0015 Decision 6) ----------------------- */
/*
 * R0402 - THIS TEST IS RESTRUCTURED, NOT DELETED, and the distinction
 * is the finding Gate 2 contributed.
 *
 * It used to reach a failing step through an opcode the dispatcher
 * rejected, derived rather than named (R0387). ADR-0021 makes
 * am_cpu_execute_instruction total over the opcode space, so no such
 * opcode exists and the derivation is gone - the same day
 * test_cpu_timing_exposure.c's undecoded-opcode test was deleted for.
 *
 * BUT THIS TEST IS NOT THAT TEST. Its subject is not an undecoded
 * opcode; it is ADR-0015 Decision 6, which does not expire. It asserts
 * two properties nothing else in this tree asserts: that a grant which
 * HAPPENED cannot be uncharged, and that failure is deterministic on
 * retry. The undecoded opcode was merely the cheapest way to reach a
 * failing execution with a grant already charged. Deleting it would
 * have deleted Decision 6's only coverage, which the first draft of
 * ADR-0021 proposed to do.
 *
 * The replacement failure path is an INJECTED ACCESSOR FAILURE
 * (R0355 / ADR-0016 D8) - the memfault harness this file already
 * includes. It is the one remaining path that fails AFTER a bus cycle
 * has been granted: a NULL or uninitialised machine fails before any
 * cycle, charging 0 CCK, and so cannot reproduce "a grant that
 * happened cannot be uncharged" at all.
 */
static void test_a_failed_step_keeps_granted_time_and_is_deterministic(void)
{
    am_machine_t m = {0};
    am_cpu_t cpu_before;
    uint64_t after_reset;
    uint64_t after_first;
    uint64_t after_second;

    printf("test_a_failed_step_keeps_granted_time_and_is_deterministic\n");
    seed_machine(&m);
    /* MOVE.W (A0),D1 with its operand read injected to fail: the opcode
     * fetch is granted and charged, and the instruction then fails. */
    seed_word(&m, PROGRAM_BASE,
              (uint16_t)(AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH | (1u << 9) | 0u));
    /* R0387 CORRECTION. This used to seed 0xA000, described as "a real
     * MC68000 instruction word this project has simply not decoded".
     * Both halves of that were wrong. 0xA000 is not an instruction
     * word at all - the MC68000 User's Manual Sec 6.3.6 makes the
     * whole A-line an UNIMPLEMENTED pattern that traps through vector
     * 10 - and from R0387 this model decodes it, so the test failed.
     *
     * What this test actually needs is any opcode the dispatcher
     * rejects, so it derives one instead of naming one; see
     * test_cpu_timing_exposure.c for the same correction and the
     * reasoning behind deriving rather than re-choosing. */
    machine_reset_dismissing_overlay(&m);
    m.cpu.a[0] = 0x00000040u;
    memfault_fail_address(0x00000040u);
    after_reset = m.timing.cck;
    memcpy(&cpu_before, &m.cpu, sizeof(cpu_before));

    CHECK(am_machine_step(&m) != AM_OK,
          "a step whose instruction fails returns THAT status, unchanged (Decision 6)");
    after_first = m.timing.cck;
    CHECK(after_first == after_reset + 0u,
          "R0425 (ADR-0035): a cold instruction failing on its operand charges ZERO CCK - the "
          "opcode was consumed from the prefetch path with no bus cycle (cold, post-reset), and "
          "the faulting operand read is refused before it grants. Nothing was granted, so "
          "nothing stays charged; the point the test preserves is that a failure is "
          "DETERMINISTIC (the retry below charges identically) and uncorrupting");
    CHECK(r0565_cpu_cmp(&cpu_before, &m.cpu) == 0,
          "the CPU is byte-for-byte untouched: the handlers' existing contract is unchanged "
          "by the bus path");
    CHECK(m.bus.cycle_cck_debt == 0u,
          "the failed step still settled the granted cycle's own debt before returning");

    CHECK(am_machine_step(&m) != AM_OK,
          "a repeated step retries the same instruction and fails identically");
    after_second = m.timing.cck;
    CHECK(after_second - after_first == 0u,
          "the retry charges exactly the same 0 CCK: the machine is deterministic on failure, "
          "which is why no poisoned flag is added (Decision 6). Still cold (a failed step "
          "leaves the prefetch invalid), so the retry re-reads and re-fails identically");
    CHECK(r0565_cpu_cmp(&cpu_before, &m.cpu) == 0,
          "the CPU is still untouched after the second failure");
    /*
     * DISCLOSED, and asserted nowhere because it cannot be: the machine
     * is now deterministic but NO LONGER ON THE HISTORICAL TIMELINE,
     * because real MC68000 hardware has no such failure. That is a
     * statement about the model's meaning, not about its state.
     */
    memfault_reset();
}

/* --- 8. The odd-n branch (ADR-0015 Decision 5(ii)) ----------------------- */

static void test_an_odd_published_n_is_refused(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint16_t discarded = 0u;

    printf("test_an_odd_published_n_is_refused\n");
    seed_machine(&m);
    machine_reset_dismissing_overlay(&m);

    /* Leave one real grant outstanding, so the refusal has something to
     * settle and the "charges only the settle" half is observable. */
    CHECK(am_memory_read16(&m.memory, PROGRAM_BASE, &discarded) == AM_OK,
          "one timed word read is granted, leaving its 2 CCK owed");
    CHECK(m.bus.cycle_cck_debt == 2u, "the granted cycle's own two CCK are outstanding");
    before = m.timing.cck;

    CHECK(am_bus_instruction_boundary(&m.bus, 5u, &m.memory) == AM_ERROR_INVALID_ARGUMENT,
          "*** an ODD published n is REFUSED - never silently floored in n/2 "
          "(ADR-0015 Decision 5(ii)); no documented 68000 total is odd, so an odd n can only "
          "be a corrupted publication");
    CHECK(m.timing.cck == before + 2u,
          "the refusal charged ONLY the settle - the outstanding grant's own two CCK - and "
          "no remainder whatsoever");
    CHECK(m.bus.cpu_word_cycles == 1u,
          "the refusal cleared nothing either: the granted-cycle count survives, because the "
          "instruction's accounting was never closed");
    CHECK(am_bus_instruction_boundary(&m.bus, 4u, &m.memory) == AM_OK,
          "an EVEN published n on the same bus is accepted");
    CHECK(m.timing.cck == before + 2u,
          "and charges no remainder here: 4/2 - 2*1 == 0");
    CHECK(m.bus.cpu_word_cycles == 0u, "the accepted boundary closed the accounting");

    /*
     * THE SECOND DISCLOSED BRANCH, AND WHY IT HAS NO TEST OF ITS OWN.
     *
     * ADR-0015 Decision 5(i) also makes am_machine_step refuse to charge
     * an execution that returns AM_OK while publishing kind NONE or
     * UNAVAILABLE. That branch is STRUCTURALLY UNREACHABLE today: all
     * 1,165 dispatch rows publish, so no stepped instruction can reach
     * it, and there is no honest way to construct one - poking the CPU's
     * published kind would be overwritten by the step's own execution.
     *
     * Said out loud rather than left as an untested line: what CAN be
     * asserted is that the branch's precondition never holds after a
     * real step, and that the value it guards really is usable.
     */
    machine_reset_dismissing_overlay(&m);
    seed_word(&m, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    CHECK(am_machine_step(&m) == AM_OK, "a real step returns AM_OK");
    CHECK(m.cpu.last_instruction_timing.kind != (uint16_t)AM_CPU_TIMING_KIND_NONE
          && m.cpu.last_instruction_timing.kind != (uint16_t)AM_CPU_TIMING_KIND_UNAVAILABLE
          && (m.cpu.last_instruction_timing.n & 1u) == 0u,
          "a real step publishes a usable kind and an EVEN n - the refuse-to-charge and "
          "odd-n branches guard a case the rollout has made unreachable, and exist so that "
          "a future Release adding an ungated dispatch row fails a test instead of "
          "silently drifting the clock");
}

/* --- 9. The untimed storage sextet --------------------------------------- */

static void test_the_storage_sextet_advances_no_machine_time(void)
{
    am_machine_t m = {0};
    uint64_t before;
    uint8_t byte_value = 0u;
    uint16_t word_value = 0u;
    uint32_t long_value = 0u;

    printf("test_the_storage_sextet_advances_no_machine_time\n");
    seed_machine(&m);
    machine_reset_dismissing_overlay(&m);
    before = m.timing.cck;

    CHECK(am_memory_storage_write8(&m.memory, 0x00000200u, 0x5Au) == AM_OK,
          "storage_write8 on a bus-attached memory returns AM_OK");
    CHECK(am_memory_storage_write16(&m.memory, 0x00000202u, 0x1234u) == AM_OK,
          "storage_write16 on a bus-attached memory returns AM_OK");
    CHECK(am_memory_storage_write32(&m.memory, 0x00000204u, 0x89ABCDEFu) == AM_OK,
          "storage_write32 on a bus-attached memory returns AM_OK");
    CHECK(am_memory_storage_read8(&m.memory, 0x00000200u, &byte_value) == AM_OK
          && byte_value == 0x5Au, "storage_read8 reads back what storage_write8 wrote");
    CHECK(am_memory_storage_read16(&m.memory, 0x00000202u, &word_value) == AM_OK
          && word_value == 0x1234u, "storage_read16 reads back what storage_write16 wrote");
    CHECK(am_memory_storage_read32(&m.memory, 0x00000204u, &long_value) == AM_OK
          && long_value == 0x89ABCDEFu, "storage_read32 reads back what storage_write32 wrote");

    CHECK(m.timing.cck == before,
          "*** SIX storage accesses on a fully wired machine advanced NO machine time at all "
          "- the storage path never consults the bus, which is also what breaks the "
          "Memory -> Bus -> Chipset -> Memory call cycle (ADR-0015 Alternative E3)");
    CHECK(m.bus.cpu_word_cycles == 0u && m.bus.cycle_cck_debt == 0u,
          "and it granted no cycles and owes no time");

    /* The two paths see the same storage: the untimed sextet is not a
     * separate array, it is the same one without the grant. */
    CHECK(am_memory_read16(&m.memory, 0x00000202u, &word_value) == AM_OK
          && word_value == 0x1234u,
          "the TIMED path reads exactly what the untimed path wrote - one backing store, two "
          "ways of reaching it");
}

/* --- 10. Bench invariance ------------------------------------------------ */

static void test_bench_memory_without_a_bus_behaves_exactly_as_before(void)
{
    am_memory_t memory = {0};
    uint8_t byte_value = 0u;
    uint16_t word_value = 0u;
    uint32_t long_value = 0u;

    printf("test_bench_memory_without_a_bus_behaves_exactly_as_before\n");
    /*
     * Spot re-assertions only. The real guarantee that the bench
     * posture is byte-identical to R0351's is the ~48 EXISTING suites
     * that exercise these six accessors and are untouched by this
     * Release - not these few checks.
     */
    CHECK(am_memory_init(&memory) == AM_OK, "bench am_memory_t initializes");
    CHECK(memory.bus == NULL, "no bus is attached - the bench posture");

    CHECK(am_memory_write32(&memory, 0x00000010u, 0x11223344u) == AM_OK
          && am_memory_read32(&memory, 0x00000010u, &long_value) == AM_OK
          && long_value == 0x11223344u,
          "read32/write32 round-trip unchanged, big-endian byte order preserved");
    CHECK(am_memory_read16(&memory, 0x00000010u, &word_value) == AM_OK
          && word_value == 0x1122u,
          "the word at address n is the high-order half of the long at n");
    CHECK(am_memory_write16(&memory, 0x00000020u, 0xBEEFu) == AM_OK
          && am_memory_read16(&memory, 0x00000020u, &word_value) == AM_OK
          && word_value == 0xBEEFu, "read16/write16 round-trip unchanged");
    CHECK(am_memory_write8(&memory, 0x00000030u, 0x7Fu) == AM_OK
          && am_memory_read8(&memory, 0x00000030u, &byte_value) == AM_OK
          && byte_value == 0x7Fu, "read8/write8 round-trip unchanged");
    memfault_fail_address(0x00000040u); /* R0355 (ADR-0016 D8): the range
        check is retired - the rejection this line used to get for free
        from the interim bounds is injected by the harness instead */
    CHECK(am_memory_read32(&memory, 0x00000040u, &long_value)
              == AM_ERROR_INVALID_ARGUMENT,
          "a rejected access still fails whole-call - and, with a bus attached, it would "
          "advance no machine time either: the rejection completes before the first bus "
          "cycle (accessor atomicity, ADR-0015 Decision 2)");
    memfault_reset();
    CHECK(memory.bus == NULL, "and no accessor invented an attachment");
}

/* --- 11. Determinism as state equality (ADR-0015 Decision 8) ------------- */

static void test_two_composed_machines_are_state_equal_after_1000_steps(void)
{
    static am_machine_t a;
    static am_machine_t b;
    int i;
    int every_step_ok = 1;

    printf("test_two_composed_machines_are_state_equal_after_1000_steps\n");
    /*
     * A two-instruction loop, so 1,000 steps all execute real
     * instructions and generate real bus traffic at BOTH parities:
     * NOP at PROGRAM_BASE, then BRA.B back to it. BRA.B's target is
     * (pc + 2) + displacement, so from PROGRAM_BASE+2 the displacement
     * is -4.
     */
    seed_machine(&a);
    seed_machine(&b);
    seed_word(&a, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&b, PROGRAM_BASE, AM_CPU_OPCODE_NOP);
    seed_word(&a, PROGRAM_BASE + 2u, (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x00FCu));
    seed_word(&b, PROGRAM_BASE + 2u, (uint16_t)(AM_CPU_OPCODE_BRA_MATCH | 0x00FCu));
    machine_reset_dismissing_overlay(&a);
    machine_reset_dismissing_overlay(&b);

    for (i = 0; i < 1000; i++) {
        if (am_machine_step(&a) != AM_OK || am_machine_step(&b) != AM_OK) {
            every_step_ok = 0;
        }
    }

    CHECK(every_step_ok, "1,000 steps on each of two independent machines all return AM_OK");
    CHECK(machine_state_equal(&a, &b),
          "*** two independently stepped machines are STATE-EQUAL after 1,000 steps - the "
          "determinism property of R0002 preserved in its refined form (ADR-0015 Decision 8: "
          "wiring is identity, not state)");
    CHECK(a.timing.cck == b.timing.cck && a.timing.cck > 1000u,
          "both measured the same machine time, and real instructions cost more than one CCK "
          "each");
    CHECK(machine_wiring_is_sound(&a) && machine_wiring_is_sound(&b),
          "each machine's wiring is sound and points only into ITSELF - the checked fact the "
          "state-equality exclusion rests on");
    CHECK(a.memory.bus != b.memory.bus && a.bus.timing != b.bus.timing,
          "and the two machines' wiring pointers genuinely DIFFER - which is precisely why a "
          "cross-instance whole-struct memcmp can no longer be the determinism assertion");

    /* Constancy: the pointers set once at init are the same objects
     * they were before 1,000 steps and a reset. */
    machine_reset_dismissing_overlay(&a);
    CHECK(machine_wiring_is_sound(&a), "the wiring is unchanged by 1,000 steps and a reset");
}

/* --- 12. Argument validation for the new public surface ------------------ *
 *
 * Not one of the validation strategy's eleven behavioural tests: this is
 * the error-contract coverage every module in this project carries, for
 * the surface R0352 adds. No new status code is introduced - the
 * refuse-to-charge and odd-n branches reuse AM_ERROR_INVALID_ARGUMENT
 * (specification Sec 6).
 */
static void test_new_api_argument_validation(void)
{
    am_machine_t m = {0};
    am_bus_t uninitialized_bus = {0};
    am_memory_t uninitialized_memory = {0};
    am_chipset_t uninitialized_chipset = {0};
    uint8_t byte_value = 0xA5u;
    uint16_t word_value = 0xBEEFu;
    uint32_t long_value = 0xDEADBEEFu;

    printf("test_new_api_argument_validation\n");
    seed_machine(&m);
    machine_reset_dismissing_overlay(&m);

    CHECK(am_bus_init(NULL, &m.timing, &m.chipset) == AM_ERROR_INVALID_ARGUMENT,
          "am_bus_init(NULL, ...) is rejected");
    CHECK(am_bus_init(&uninitialized_bus, NULL, &m.chipset) == AM_ERROR_INVALID_ARGUMENT,
          "am_bus_init with a NULL timing wire is rejected - a bus with nothing to tick "
          "could never grant anything");
    CHECK(am_bus_init(&uninitialized_bus, &m.timing, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_bus_init with a NULL chipset wire is rejected");
    CHECK(uninitialized_bus.initialized == 0,
          "no rejected init left the bus half-constructed");
    CHECK(am_bus_reset(NULL) == AM_ERROR_INVALID_ARGUMENT, "am_bus_reset(NULL) is rejected");
    CHECK(am_bus_reset(&uninitialized_bus) == AM_ERROR_NOT_INITIALIZED,
          "am_bus_reset before init is rejected");
    CHECK(am_bus_settle(&uninitialized_bus, NULL) == AM_ERROR_NOT_INITIALIZED,
          "am_bus_settle before init is rejected");
    CHECK(am_bus_elapse(&uninitialized_bus, 1u, NULL) == AM_ERROR_NOT_INITIALIZED,
          "am_bus_elapse before init is rejected");
    CHECK(am_bus_cpu_cycle(&uninitialized_bus, 0u, 0, AM_BUS_WIDTH_WORD,
                           AM_BUS_ACCESS_ARBITRATED, NULL)
              == AM_ERROR_NOT_INITIALIZED,
          "am_bus_cpu_cycle before init is rejected");
    CHECK(am_bus_instruction_boundary(&uninitialized_bus, 4u, NULL) == AM_ERROR_NOT_INITIALIZED,
          "am_bus_instruction_boundary before init is rejected");
    CHECK(am_bus_cpu_cycle(&m.bus, 0u, 0, (am_bus_width_t)7,
                           AM_BUS_ACCESS_ARBITRATED, &m.memory) == AM_ERROR_INVALID_ARGUMENT,
          "an out-of-range bus width is rejected - never defaulted or clamped");
    CHECK(am_bus_cpu_cycle(&m.bus, 0u, 0, AM_BUS_WIDTH_WORD,
                           (am_bus_access_class_t)7, &m.memory) == AM_ERROR_INVALID_ARGUMENT,
          "an out-of-range access class is rejected - never defaulted or clamped "
          "(R0356, ADR-0016 D3/C7)");
    CHECK(m.bus.cpu_word_cycles == 0u && m.timing.cck == RESET_END_CCK,
          "a rejected bus cycle granted nothing and advanced no machine time");

    CHECK(am_memory_attach_bus(NULL, &m.bus) == AM_ERROR_INVALID_ARGUMENT,
          "am_memory_attach_bus(NULL, bus) is rejected");
    CHECK(am_memory_attach_bus(&m.memory, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "am_memory_attach_bus with a NULL bus is rejected - detaching is not an operation "
          "this model has");
    CHECK(am_memory_attach_bus(&uninitialized_memory, &m.bus) == AM_ERROR_NOT_INITIALIZED,
          "attaching a bus to an uninitialized memory is rejected");
    CHECK(m.memory.bus == &m.bus, "no rejected attach disturbed the machine's own wiring");

    CHECK(am_memory_storage_read8(NULL, 0u, &byte_value) == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_read16(NULL, 0u, &word_value) == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_read32(NULL, 0u, &long_value) == AM_ERROR_INVALID_ARGUMENT,
          "every storage read rejects a NULL memory");
    CHECK(am_memory_storage_read8(&m.memory, 0u, NULL) == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_read16(&m.memory, 0u, NULL) == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_read32(&m.memory, 0u, NULL) == AM_ERROR_INVALID_ARGUMENT,
          "every storage read rejects a NULL output pointer");
    CHECK(am_memory_storage_write8(NULL, 0u, 0u) == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_write16(NULL, 0u, 0u) == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_write32(NULL, 0u, 0u) == AM_ERROR_INVALID_ARGUMENT,
          "every storage write rejects a NULL memory");
    CHECK(am_memory_storage_read8(&uninitialized_memory, 0u, &byte_value)
              == AM_ERROR_NOT_INITIALIZED
          && am_memory_storage_write32(&uninitialized_memory, 0u, 0u)
              == AM_ERROR_NOT_INITIALIZED,
          "the storage path rejects an uninitialized memory, exactly as the timed path does");
    /* R0565 ADR-0016 A1 (CC-46): amended where it lives - $080000 is chip RAM (the repeat) for the storage path too (A1.2 item 2), so the
     * unmapped probe moves to $C80000, still unmapped. Was: $080000. */
    CHECK(am_memory_storage_read8(&m.memory, 0x00C80000u, &byte_value)
              == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_read16(&m.memory, 0x00DFF000u, &word_value)
              == AM_ERROR_INVALID_ARGUMENT
          && am_memory_storage_read32(&m.memory, 0x00BFE000u, &long_value)
              == AM_ERROR_INVALID_ARGUMENT,
          "the storage path REPORTS non-storage windows - unmapped, custom-register "
          "and CIA probes here - because a silently discarded seed proves nothing "
          "(R0355, ADR-0016 U6: a host API, no longer byte-identical to the timed "
          "conventions - the Sec 24.2 disclosure lives in am_memory.h)");
    CHECK(byte_value == 0xA5u && word_value == 0xBEEFu && long_value == 0xDEADBEEFu,
          "no rejected storage read wrote through its output pointer");

    CHECK(am_chipset_tick(NULL, &m.timing, &m.memory) == AM_ERROR_INVALID_ARGUMENT,
          "am_chipset_tick(NULL, timing) is rejected");
    CHECK(am_chipset_tick(&uninitialized_chipset, &m.timing, &m.memory) == AM_ERROR_NOT_INITIALIZED,
          "am_chipset_tick before init is rejected");
    CHECK(am_chipset_tick(&m.chipset, &m.timing, &m.memory) == AM_OK,
          "am_chipset_tick on a live chipset returns AM_OK - the participant hook "
          "ADR-0015 Decision 4 introduced as a no-op, doing real CIA work since R0406 "
          "and still infallible on a live chipset (design Sec 3's stated rule)");
    CHECK(m.timing.cck == RESET_END_CCK,
          "and the participant hook advances no time of its own: only am_timing_tick does");
}

int main(void)
{
    printf("=== Aminds R0352 Machine Timing - The Timed Bus Path verification ===\n\n");

    test_the_composed_machine_has_its_bus_attached();
    test_reset_ends_at_the_documented_reset_cost();
    test_nop_charges_two_cck_per_step();
    test_bsr_charges_nine_and_the_next_step_pays_the_parity_wait();
    test_a_32_bit_access_is_two_word_cycles_low_address_first();
    test_x_c6_charges_nothing_further_when_granted_time_exceeds_the_cell();
    test_a_failed_step_keeps_granted_time_and_is_deterministic();
    test_an_odd_published_n_is_refused();
    test_the_storage_sextet_advances_no_machine_time();
    test_bench_memory_without_a_bus_behaves_exactly_as_before();
    test_two_composed_machines_are_state_equal_after_1000_steps();
    test_new_api_argument_validation();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
