/*
 * test_iack_esync.c
 *
 * Host-Side Automated Validation for R0451 - the autovectored interrupt
 * acknowledge as an E-synchronized bus cycle (ADR-0024 Amendment A1,
 * RATIFIED by Francesco 2026-09-11). Same tiny, dependency-free
 * [PASS]/[FAIL] style as every other test file in this project.
 *
 * These tests were written BEFORE the implementation existed (Manifest
 * Sec 5.1/5.5), against ADR-0024 A1.5 - the amendment's own acceptance
 * list - and the Gate 3 brief
 * (releases/R0451_IACK_ESYNC/docs/gate3_brief.md). Each section below is
 * one A1.5 item, numbered as the amendment numbers it:
 *
 *    1. the entry total at all five boundary phases (20 + dur + slot wait)
 *    2. both anchor parities (no parity CCK after either anchor since R0506)
 *    3. an UNCONDITIONED vector read (overlay asserted): no parity CCK
 *    4. under a saturated chip bus the acknowledge costs exactly dur
 *    5. the trace record: address, class, e_wait, cck, one per entry
 *    6. the bench no-op
 *    7. level validation
 *    8. a participant failure during the E wait
 *    9. a vector-read failure after a successful acknowledge
 *   10. X-P16's real count, (3/3) against the published (5/3)
 *   11. the Interrupt cell 44(5/3) published EXACT, bench and wired
 *
 * Item 12 (the re-derivation clause) is the revision of the two live
 * suites, tests/machine/test_machine_boundary_poll.c and
 * tests/machine/test_cpu_timing_exposure.c, where it is carried out;
 * item 13 (tests/check_bus_discipline.sh's two guards, proved by
 * mutation on a scratch copy) is run by
 * releases/R0451_IACK_ESYNC/tests/host/mutate_bus_discipline.sh and
 * recorded at Gate 4. Item 14 is Gate 4's Kickstart re-run.
 *
 * WHAT IS UNDER TEST. At an autovectored entry the CPU now performs ONE
 * CPU-space word read, class ESYNC, at $FFFFF0 | level << 1 (UM p. 5-10),
 * at the entry's START (convention C-IA1, placement P0), through
 * am_memory_iack_cycle. ADR-0024 D4's accounting then charges the
 * entry's documented 22 CCK with the acknowledge's (dur - 2) on top,
 * plus whatever slot wait the chip-RAM vector read pays after the
 * anchor: 20 + dur + slot wait, the manual's 40 + L under CC-11.
 *
 * HOW THE EXPECTED VALUES ARE DERIVED - from the rules, never from
 * observed output:
 *   - dur is ADR-0024 D2's per-phase table, written out as a LITERAL
 *     ({5, 9, 8, 7, 6} by E phase), exactly as test_esync_access.c
 *     writes it and for its reason: an expected value computed with the
 *     implementation's own expression asserts only that the code equals
 *     itself.
 *   - the slot wait is H-3's rule - a slot is CPU-eligible iff its hpos
 *     is EVEN - applied to the ANCHOR's hpos, which is the boundary's
 *     hpos plus dur on the current line. It is never taken from cck
 *     parity: a PAL line is 227 CCK, so the two differ on every odd line.
 *
 * NO ORACLE COVERS ANY OF THIS: SingleStepTests and MCL68 are CPU-only
 * and never take an interrupt through a bus, and no bus trace of an
 * A500 interrupt entry exists in this project. The evidence is these
 * purpose-built assertions against ADR-0024 A1 and the sources it
 * quotes (disclosed per R0402 S-6's precedent, as test_esync_access.c
 * discloses it).
 */
#include "aminds/am_machine.h"
#include "aminds/am_bus.h"
#include "aminds/am_memory.h"
#include "aminds/am_timing.h"
#include "aminds/am_audio_sink.h"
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

/* The machine's documented reset end state (ADR-0015 Decision 9):
 * Table 8-14's RESET 40(6/0) = 20 CCK. 20 is a multiple of the E
 * period, so a reset leaves the machine at E PHASE 0, on hpos 20 of
 * line 0 - an even, CPU-eligible slot. */
#define RESET_END_CCK   20u

#define PROGRAM_BASE    0x00000100u
#define INITIAL_SSP     0x00000300u
#define HANDLER_BASE    0x00000280u

/* One 16-bit bus cycle is four 68000 clock periods (F-9) = 2 CCK: the
 * NOMINAL quantity am_bus_instruction_boundary subtracts per granted
 * cycle. Private to am_bus.c, so spelled here from its source. */
#define NOMINAL_CYCLE_CCK  2u

/* The Interrupt row of the User's Manual's Table 8-14 (Sec 8.12,
 * p. 8-11), 44(5/3) - the cell X-C7 used to name. 44 clocks = 22 CCK. */
#define INTERRUPT_CELL_N   44u
#define INTERRUPT_CELL_R   5u
#define INTERRUPT_CELL_W   3u
#define DOCUMENTED_ENTRY_CCK  22u

/* A1.2.1: A23-A4 high, A3-A1 the level, bit 0 zero by representation. */
#define IACK_ADDRESS(level) (0x00FFFFF0u | ((uint32_t)(level) << 1))

/*
 * ADR-0024 Decision 2's per-phase table, WRITTEN OUT (not computed):
 * an ESYNC cycle starting at E phase p (= cck mod 5) costs
 *   p = 0 -> 5 CCK, 1 -> 9, 2 -> 8, 3 -> 7, 4 -> 6.
 */
static const uint64_t k_iack_cost[AM_TIMING_E_PERIOD_CCK] = { 5u, 9u, 8u, 7u, 6u };

static uint64_t iack_cost_at(uint64_t cck)
{
    return k_iack_cost[cck % AM_TIMING_E_PERIOD_CCK];
}

/* The anchor's hpos: the boundary's hpos plus dur, on the current line
 * (a PAL line is 227 CCK; at most one wrap for a dur of 5..9). */
static uint32_t anchor_hpos(const am_timing_t *t, uint64_t dur)
{
    uint16_t line = AM_TIMING_LINE_CCK_SHORT;

    (void)am_timing_line_length(t, &line);
    return ((uint32_t)t->hpos + (uint32_t)dur) % (uint32_t)line;
}

/* H-3: a slot is CPU-eligible iff its hpos is EVEN. A chip-RAM vector
 * read arriving at an ODD anchor therefore pays exactly one parity CCK;
 * at an even anchor it pays none (with no DMA claimant on the bus). */
static uint64_t slot_wait_after_anchor(const am_timing_t *t, uint64_t dur)
{
    /* R0506 (ratified 2026-09-30): the 68000 takes the first open slot of
     * either parity; on an uncontended bus the vector read waits nothing
     * after either anchor. H-3's term is retired, the derivation's shape kept. */
    (void)t; (void)dur;
    return 0u;
}

/*
 * The entry's whole charge from a boundary the clock `t` stands on, for
 * an uncontended entry whose vector read and pushes go to chip RAM and
 * which does not cross a line end: the documented 22 CCK with the
 * acknowledge's nominal 2 replaced by its real dur, plus the vector
 * read's slot wait - 20 + dur + slot, ADR-0024 A1.2.3.
 */
static uint64_t entry_cck(const am_timing_t *t)
{
    uint64_t dur = iack_cost_at(t->cck);

    return (DOCUMENTED_ENTRY_CCK - NOMINAL_CYCLE_CCK) + dur
         + slot_wait_after_anchor(t, dur);
}

/* The machines are ~1.3 MiB each (R0358's frame-guard note): static. */
static am_machine_t g_m;
static am_machine_t g_twin;
static am_bus_trace_record_t g_rec[64];
static am_bus_trace_record_t g_twin_rec[64];

static void seed_word(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

/* Composes a machine and points every autovector (levels 1-7 -> vectors
 * 25-31, Table 6-2) at one handler in chip RAM. Does NOT reset. */
static void seed_machine(am_machine_t *m)
{
    uint8_t level;

    memset(m, 0, sizeof(*m));
    (void)am_machine_init(m);
    for (level = 1u; level <= 7u; level++) {
        (void)am_memory_storage_write32(&m->memory, (uint32_t)(24u + level) * 4u,
                                        HANDLER_BASE);
    }
    seed_word(m, HANDLER_BASE, AM_CPU_OPCODE_NOP);
}

/* The reset wrapper the R0353 suite uses (R0357): a synthetic ROM image
 * with the SSP/PC pair, the composed reset, then the overlay dismissed
 * so the chip-seeded vectors and program are what the CPU sees. When
 * `dismiss` is 0 the overlay stays asserted (item 3). */
static am_status_t reset_machine(am_machine_t *m, const unsigned char *image,
                                 uint32_t image_size, int dismiss)
{
    am_status_t status;

    status = am_memory_load_rom(&m->memory, image, image_size);
    if (status != AM_OK) {
        return status;
    }
    status = am_machine_reset(m);
    if (status != AM_OK) {
        return status;
    }
    return dismiss ? am_memory_set_overlay(&m->memory, 0) : AM_OK;
}

static const unsigned char k_reset_image[8] = {
    0x00u, 0x00u, 0x03u, 0x00u,   /* $0: SSP = $00000300 */
    0x00u, 0x00u, 0x01u, 0x00u    /* $4: PC  = $00000100 */
};

static am_status_t reset_dismissing_overlay(am_machine_t *m)
{
    return reset_machine(m, k_reset_image, (uint32_t)sizeof(k_reset_image), 1);
}

/* MOVE #new_sr,SR at PROGRAM_BASE: the CPU lowers its own mask. */
static void seed_move_to_sr(am_machine_t *m, uint16_t new_sr)
{
    seed_word(m, PROGRAM_BASE, AM_CPU_OPCODE_MOVE_SR_IMM_MATCH);
    seed_word(m, PROGRAM_BASE + 2u, new_sr);
    seed_word(m, PROGRAM_BASE + 4u, AM_CPU_OPCODE_NOP);
}

static int is_iack_record(const am_bus_trace_record_t *r)
{
    return r->kind == (uint8_t)AM_BUS_TRACE_CYCLE
        && r->cls == (uint8_t)AM_BUS_ACCESS_ESYNC
        && (r->address & 0x00FFFFF0u) == 0x00FFFFF0u;
}

static unsigned count_iack_records(const am_bus_trace_t *tr)
{
    unsigned i;
    unsigned n = 0u;

    for (i = 0u; i < tr->count; i++) {
        if (is_iack_record(&tr->records[i])) {
            n++;
        }
    }
    return n;
}

/* ------------------------------------------------------------------ */
/* 1. The entry total at all five boundary phases                       */
/* ------------------------------------------------------------------ */

static void test_1_the_entry_total_at_all_five_boundary_phases(void)
{
    uint32_t phase;

    printf("test_1_the_entry_total_at_all_five_boundary_phases\n");

    for (phase = 0u; phase < AM_TIMING_E_PERIOD_CCK; phase++) {
        am_machine_t *m = &g_m;
        uint64_t before;
        uint64_t expected;
        uint64_t dur;
        uint32_t anchor;
        uint16_t boundary_hpos;
        uint16_t line = 0u;
        char message[320];

        seed_machine(m);
        CHECK(reset_dismissing_overlay(m) == AM_OK && m->timing.cck == RESET_END_CCK,
              "a machine resets to CCK 20, E phase 0, mask 7");
        CHECK(am_bus_elapse(&m->bus, phase, &m->memory) == AM_OK
                  && m->timing.cck % AM_TIMING_E_PERIOD_CCK == (uint64_t)phase,
              "idle colour clocks drive the boundary to the E phase under test");
        CHECK(am_timing_line_length(&m->timing, &line) == AM_OK
                  && (uint32_t)m->timing.hpos + 30u < (uint32_t)line,
              "premise: the entry (at most 20 + 9 + 1 CCK) does not cross a line end, so "
              "the only slot wait is the vector read's after the anchor");

        before = m->timing.cck;
        boundary_hpos = m->timing.hpos;
        dur = iack_cost_at(before);
        anchor = anchor_hpos(&m->timing, dur);
        expected = entry_cck(&m->timing);
        m->bus.external_ipl = 7u; /* level 7 pierces the reset mask; 0 -> 7 is an edge */
        CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == HANDLER_BASE,
              "the level-7 entry is taken and is the whole step");
        snprintf(message, sizeof(message),
                 "*** a boundary at E phase %u (cck %u, hpos %u): the entry charges "
                 "20 + dur %u + slot wait %u = %u CCK - ADR-0024 A1.2.3, the anchor at "
                 "hpos %u is %s",
                 (unsigned)phase, (unsigned)before, (unsigned)boundary_hpos,
                 (unsigned)dur, (unsigned)(expected - 20u - dur), (unsigned)expected,
                 (unsigned)anchor,
                 (anchor & 1u) != 0u ? "ODD (no parity CCK since R0506)"
                                     : "EVEN (no parity CCK)");
        CHECK(m->timing.cck - before == expected, message);
        if (phase == 1u) {
            CHECK(dur == 9u && m->timing.cck - before == 29u,
                  "*** phase 1 - the model's worst acknowledge, 9 CCK = 18 clocks - is now "
                  "ASSERTED (the R0353 suite's determinism test takes it twice and never "
                  "asserted it, A1.5 item 1)");
        }
        CHECK(m->bus.cpu_word_cycles == 0u && m->bus.cycle_cck_debt == 0u,
              "the boundary closed the entry's accounting and left no debt");
    }
}

/* ------------------------------------------------------------------ */
/* 2. Both anchor parities                                              */
/* ------------------------------------------------------------------ */

static void test_2_both_anchor_parities(void)
{
    uint32_t idle;
    int saw_odd = 0;
    int saw_even = 0;

    printf("test_2_both_anchor_parities\n");

    /* From the reset boundary (hpos 20): 0 idle CCK puts the anchor at
     * 20 + 5 = 25 (odd); 1 idle CCK puts it at 21 + 9 = 30 (even). The
     * parity is derived below from the rule, not assumed here. */
    for (idle = 0u; idle < 2u; idle++) {
        am_machine_t *m = &g_m;
        am_bus_trace_t tr;
        uint64_t dur;
        uint64_t expected_waits;
        uint32_t anchor;
        char message[320];

        seed_machine(m);
        (void)reset_dismissing_overlay(m);
        (void)am_bus_elapse(&m->bus, idle, &m->memory);
        dur = iack_cost_at(m->timing.cck);
        anchor = anchor_hpos(&m->timing, dur);
        expected_waits = slot_wait_after_anchor(&m->timing, dur);   /* 0 at either parity since R0506 */
        if ((anchor & 1u) != 0u) {
            saw_odd = 1;
        } else {
            saw_even = 1;
        }
        CHECK(am_bus_trace_attach(&m->bus, &tr, g_rec, 64u) == AM_OK, "a trace attaches");
        m->bus.external_ipl = 7u;
        CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == HANDLER_BASE,
              "the entry is taken");
        CHECK(tr.count >= 2u && is_iack_record(&g_rec[0])
                  && g_rec[1].kind == (uint8_t)AM_BUS_TRACE_CYCLE
                  && g_rec[1].cls == (uint8_t)AM_BUS_ACCESS_ARBITRATED
                  && g_rec[1].address == (uint32_t)(24u + 7u) * 4u,
              "the first record is the acknowledge, the second the chip-RAM vector read "
              "(vector 31 at $07C) - C-IA1, the acknowledge at the entry's start");
        snprintf(message, sizeof(message),
                 "*** anchor at hpos %u (%s): the chip-RAM vector read paid %u parity "
                 "CCK before its grant - H-3's rule applied to the ANCHOR, never to the "
                 "boundary (the ESYNC acknowledge itself takes no slot)",
                 (unsigned)anchor,
                 (anchor & 1u) != 0u ? "odd" : "even", (unsigned)expected_waits);
        CHECK(tr.count >= 2u && (uint64_t)g_rec[1].waits == expected_waits
                  && g_rec[1].steal_wait == 0u, message);
        CHECK(g_rec[0].waits == 0u && g_rec[0].steal_wait == 0u,
              "and the acknowledge's own record shows no wait of either kind");
        (void)am_bus_trace_detach(&m->bus);
    }
    CHECK(saw_odd && saw_even,
          "both parities were really exercised - one odd anchor, one even");
}

/* ------------------------------------------------------------------ */
/* 3. An UNCONDITIONED vector read (overlay asserted): no parity CCK    */
/* ------------------------------------------------------------------ */

static void test_3_an_unconditioned_vector_read_pays_no_parity_cck(void)
{
    /* A 128-byte ROM image: the reset pair, and vector 31 ($07C) naming a
     * handler. With the overlay asserted, $000000-$03FFFF IS this image on
     * the timed path, class UNCONDITIONED (R0357) - so the vector read AND
     * the frame pushes (SSP $300 lies inside the overlay; the writes are
     * ignored, H-M5) are all UNCONDITIONED cycles that never wait. */
    static unsigned char image[128];
    am_machine_t *m = &g_m;
    am_bus_trace_t tr;
    uint64_t before;
    uint64_t dur;
    unsigned i;
    int all_unconditioned = 1;

    printf("test_3_an_unconditioned_vector_read_pays_no_parity_cck\n");
    memset(image, 0, sizeof(image));
    memcpy(image, k_reset_image, sizeof(k_reset_image));
    image[0x7Cu] = 0x00u; image[0x7Du] = 0xFCu; image[0x7Eu] = 0x01u; image[0x7Fu] = 0x00u;

    seed_machine(m);
    CHECK(reset_machine(m, image, (uint32_t)sizeof(image), 0) == AM_OK
              && m->memory.overlay == 1 && m->timing.cck == RESET_END_CCK,
          "a machine resets with the ROM overlay still asserted, at CCK 20");
    before = m->timing.cck;
    dur = iack_cost_at(before);
    CHECK((anchor_hpos(&m->timing, dur) & 1u) == 1u,
          "premise: the anchor falls at an ODD hpos (20 + 5 = 25) - the case where, before "
          "R0506, a chip-RAM vector read paid one parity CCK; an UNCONDITIONED read paid "
          "none then and none now");
    CHECK(am_bus_trace_attach(&m->bus, &tr, g_rec, 64u) == AM_OK, "a trace attaches");
    m->bus.external_ipl = 7u;
    CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == 0x00FC0100u,
          "the entry is taken, and the handler address came from the ROM image through "
          "the overlay");
    for (i = 1u; i < tr.count; i++) {
        if (g_rec[i].kind == (uint8_t)AM_BUS_TRACE_CYCLE
                && (g_rec[i].cls != (uint8_t)AM_BUS_ACCESS_UNCONDITIONED
                    || g_rec[i].waits != 0u)) {
            all_unconditioned = 0;
        }
    }
    CHECK(tr.count == 7u && is_iack_record(&g_rec[0]) && all_unconditioned,
          "after the acknowledge, all five cycles (vector read 2, pushes 3) are "
          "UNCONDITIONED and none of them waited");
    CHECK(m->timing.cck - before
              == (DOCUMENTED_ENTRY_CCK - NOMINAL_CYCLE_CCK) + dur,
          "*** an acknowledge followed by an UNCONDITIONED vector read charges exactly "
          "20 + dur = 25 CCK - NO parity CCK, although the anchor is odd: the slot wait "
          "belongs to an ARBITRATED cycle after the anchor, never to the acknowledge");
    (void)am_bus_trace_detach(&m->bus);
}

/* ------------------------------------------------------------------ */
/* 4. Under a saturated chip bus the acknowledge costs exactly dur      */
/* ------------------------------------------------------------------ */

#define LIST_BASE        0x00002000u
#define LIST_MOVES       40u          /* 80 claimed even slots = 160 CCK */
#define OFF_UNCLAIMED    0x01F6u      /* test_copper.c's: >= $80, RESERVED, vanishes */
#define DMACON_SET       0x8000u
#define DMACON_DMAEN     0x0200u
#define DMACON_COPEN     0x0080u
#define CHIP_PROBE       0x00040000u

static void arm_copper_move_run(am_machine_t *m)
{
    unsigned i;

    for (i = 0u; i < LIST_MOVES; i++) {
        seed_word(m, LIST_BASE + i * 4u, OFF_UNCLAIMED);
        seed_word(m, LIST_BASE + i * 4u + 2u, (uint16_t)(0x0100u + i));
    }
    seed_word(m, LIST_BASE + LIST_MOVES * 4u, 0xFFFFu);       /* the stop idiom */
    seed_word(m, LIST_BASE + LIST_MOVES * 4u + 2u, 0xFFFEu);
    /* node0056's startup order, as test_copper.c's arm() spells it. */
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_COP1LCH,
                                  (uint16_t)((LIST_BASE >> 16) & 0x0007u));
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_COP1LCL,
                                  (uint16_t)(LIST_BASE & 0xFFFEu));
    (void)am_chipset_custom_strobe(&m->chipset, AM_CHIPSET_CUSTOM_COPJMP1);
    (void)am_chipset_custom_write(&m->chipset, AM_CHIPSET_CUSTOM_DMACON,
                                  (uint16_t)(DMACON_SET | DMACON_DMAEN | DMACON_COPEN));
}

static void test_4_the_acknowledge_never_contends(void)
{
    am_machine_t *m = &g_m;
    am_machine_t *twin = &g_twin;
    am_bus_trace_t tr;
    am_bus_trace_t twin_tr;
    uint64_t boundary;
    uint64_t dur;
    uint16_t probe = 0u;

    printf("test_4_the_acknowledge_never_contends\n");

    /* Two identical machines: a Copper MOVE run armed at the reset
     * boundary, then two idle CCK so the Copper is on the bus (it starts
     * two colour clocks after the arm, test_copper.c group 9). */
    seed_machine(m);
    seed_machine(twin);
    (void)reset_dismissing_overlay(m);
    (void)reset_dismissing_overlay(twin);
    arm_copper_move_run(m);
    arm_copper_move_run(twin);
    (void)am_bus_elapse(&m->bus, 2u, &m->memory);
    (void)am_bus_elapse(&twin->bus, 2u, &twin->memory);
    boundary = m->timing.cck;
    dur = iack_cost_at(boundary);
    CHECK(twin->timing.cck == boundary, "both machines stand on the same boundary");

    /* The twin measures the bus: an ARBITRATED chip read issued at the
     * boundary is starved by the MOVE run. */
    CHECK(am_bus_trace_attach(&twin->bus, &twin_tr, g_twin_rec, 64u) == AM_OK,
          "the twin's trace attaches");
    CHECK(am_memory_read16(&twin->memory, CHIP_PROBE, &probe) == AM_OK
              && twin_tr.count == 1u && g_twin_rec[0].steal_wait <= 1u
              && g_twin_rec[0].cck <= boundary + 1u,
          "premise, measured on the twin (R0506): the Copper's MOVE run holds the EVEN "
          "slots, so an ARBITRATED chip-RAM read issued at this boundary is granted within "
          "one colour clock on an odd slot - the run no longer saturates the bus for the 68000");

    CHECK(am_bus_trace_attach(&m->bus, &tr, g_rec, 64u) == AM_OK, "a trace attaches");
    m->bus.external_ipl = 7u;
    CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == HANDLER_BASE,
          "the entry is taken under the saturated bus");
    CHECK(tr.count >= 2u && is_iack_record(&g_rec[0])
              && g_rec[0].cck - g_rec[0].e_wait == boundary
              && g_rec[0].cck - boundary == dur && (uint64_t)g_rec[0].e_wait == dur,
          "*** the acknowledge started AT the boundary and cost EXACTLY dur (the E-phase "
          "table's figure for this boundary) - ESYNC never contends, whatever Agnus holds");
    CHECK(g_rec[0].waits == 0u && g_rec[0].steal_wait == 0u,
          "its record shows no mis-phase and no theft");
    CHECK(tr.count >= 2u && g_rec[1].address == (uint32_t)(24u + 7u) * 4u
              && g_rec[1].steal_wait <= 1u && g_rec[1].waits == 0u,
          "*** the vector read is the only cycle that can be denied, and by at most one "
          "theft (the Copper's even slot; the odd one is the 68000's - R0506)");
    (void)am_bus_trace_detach(&m->bus);
    (void)am_bus_trace_detach(&twin->bus);
}

/* ------------------------------------------------------------------ */
/* 5. The trace record                                                  */
/* ------------------------------------------------------------------ */

static void test_5_the_trace_record(void)
{
    uint8_t level;
    int every_level_ok = 1;
    am_machine_t *m = &g_m;
    am_bus_trace_t tr;
    uint16_t word = 0u;

    printf("test_5_the_trace_record\n");

    for (level = 1u; level <= 7u; level++) {
        uint64_t boundary;

        seed_machine(m);
        seed_move_to_sr(m, 0x2000u); /* mask 0: every level 1-7 is above it */
        (void)reset_dismissing_overlay(m);
        (void)am_machine_step(m);
        (void)am_bus_trace_attach(&m->bus, &tr, g_rec, 64u);
        boundary = m->timing.cck;
        m->bus.external_ipl = level;
        if (am_machine_step(m) != AM_OK || m->cpu.pc != HANDLER_BASE
                || tr.count < 1u
                || g_rec[0].kind != (uint8_t)AM_BUS_TRACE_CYCLE
                || g_rec[0].address != IACK_ADDRESS(level)
                || g_rec[0].cls != (uint8_t)AM_BUS_ACCESS_ESYNC
                || g_rec[0].is_write != 0u
                || g_rec[0].width != (uint8_t)AM_BUS_WIDTH_WORD
                || (uint64_t)g_rec[0].e_wait != iack_cost_at(boundary)
                || g_rec[0].cck != boundary + iack_cost_at(boundary)
                || count_iack_records(&tr) != 1u) {
            every_level_ok = 0;
            printf("    level %u: record address $%06X cls %u e_wait %u cck %llu, "
                   "%u acknowledge record(s)\n", (unsigned)level,
                   (unsigned)g_rec[0].address, (unsigned)g_rec[0].cls,
                   (unsigned)g_rec[0].e_wait, (unsigned long long)g_rec[0].cck,
                   count_iack_records(&tr));
        }
        (void)am_bus_trace_detach(&m->bus);
    }
    CHECK(every_level_ok,
          "*** for EACH level 1..7: exactly one acknowledge record per entry, a word READ "
          "at $FFFFF0 | L<<1 (A3-A1 = the level, A23-A4 high - UM p. 5-10), class ESYNC, "
          "e_wait = the full duration, cck AT THE ANCHOR (ADR-0024 D4's record-after-wait "
          "rule; A1.2.8)");

    /* A NOT-taken request: level 3 at mask 5. */
    seed_machine(m);
    seed_move_to_sr(m, 0x2500u);
    (void)reset_dismissing_overlay(m);
    (void)am_machine_step(m);
    (void)am_bus_trace_attach(&m->bus, &tr, g_rec, 64u);
    m->bus.external_ipl = 3u;
    CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == PROGRAM_BASE + 6u,
          "a level-3 request at mask 5 is declined and the NOP executes");
    CHECK(tr.count > 0u && count_iack_records(&tr) == 0u,
          "*** a NOT-taken request produces NO acknowledge record - the hardware "
          "acknowledges only what it takes");
    m->bus.external_ipl = 0u;
    (void)am_bus_trace_detach(&m->bus);

    /* A1.2.8: under ADR-0016's frozen map no MEMORY access can produce the
     * pair (address $FFFFFx, class ESYNC) - a timed read there is ROM. */
    (void)am_bus_trace_attach(&m->bus, &tr, g_rec, 64u);
    CHECK(am_memory_read16(&m->memory, IACK_ADDRESS(5u), &word) == AM_OK
              && tr.count == 1u
              && g_rec[0].cls == (uint8_t)AM_BUS_ACCESS_UNCONDITIONED
              && !is_iack_record(&g_rec[0]),
          "and a MEMORY read at $FFFFFA is a ROM cycle, class UNCONDITIONED - so the pair "
          "(address $FFFFFx, class ESYNC) identifies the acknowledge uniquely under the "
          "frozen map (A1.2.8)");
    (void)am_bus_trace_detach(&m->bus);
}

/* ------------------------------------------------------------------ */
/* 6. The bench no-op                                                   */
/* ------------------------------------------------------------------ */

static void test_6_the_bench_posture_is_a_no_op(void)
{
    static am_memory_t bench;
    static am_memory_t snapshot;
    am_machine_t *m = &g_m;
    am_bus_trace_t tr;
    struct am_bus *wired;
    uint64_t before;
    uint8_t level;
    int all_ok = 1;

    printf("test_6_the_bench_posture_is_a_no_op\n");

    memset(&bench, 0, sizeof(bench));
    CHECK(am_memory_init(&bench) == AM_OK && bench.bus == NULL,
          "a bench memory initializes with no bus attached");
    memcpy(&snapshot, &bench, sizeof(bench));
    for (level = 1u; level <= 7u; level++) {
        if (am_memory_iack_cycle(&bench, level) != AM_OK) {
            all_ok = 0;
        }
    }
    CHECK(all_ok, "with no bus attached the acknowledge returns AM_OK at every level");
    CHECK(memcmp(&snapshot, &bench, sizeof(bench)) == 0,
          "*** and leaves the memory byte-identical - no storage transfer, no state");

    /*
     * The same posture where the time and the trace would be OBSERVABLE:
     * a composed machine whose memory's bus pointer is set to NULL for the
     * duration of the calls. A deliberate bench-only manipulation of a
     * wiring field, done here and nowhere else (test_machine_timed_bus.c's
     * Part C is the precedent for manipulating a subsystem field), and
     * restored before the machine is used again.
     */
    seed_machine(m);
    (void)reset_dismissing_overlay(m);
    (void)am_bus_trace_attach(&m->bus, &tr, g_rec, 64u);
    wired = m->memory.bus;
    m->memory.bus = NULL;
    before = m->timing.cck;
    all_ok = 1;
    for (level = 1u; level <= 7u; level++) {
        if (am_memory_iack_cycle(&m->memory, level) != AM_OK) {
            all_ok = 0;
        }
    }
    m->memory.bus = wired;
    CHECK(all_ok && m->timing.cck == before && tr.count == 0u
              && m->bus.cpu_word_cycles == 0u && m->bus.cycle_cck_debt == 0u,
          "*** with no bus attached NO machine time moves, NO grant is counted and NO "
          "trace record is made - the bench posture every accessor has");
    (void)am_bus_trace_detach(&m->bus);
}

/* ------------------------------------------------------------------ */
/* 7. Level validation                                                  */
/* ------------------------------------------------------------------ */

static void test_7_level_validation(void)
{
    static am_memory_t uninitialized;
    am_machine_t *m = &g_m;
    am_bus_trace_t tr;
    uint64_t before;

    printf("test_7_level_validation\n");

    seed_machine(m);
    (void)reset_dismissing_overlay(m);
    (void)am_bus_trace_attach(&m->bus, &tr, g_rec, 64u);
    before = m->timing.cck;

    CHECK(am_memory_iack_cycle(&m->memory, 0u) == AM_ERROR_INVALID_ARGUMENT,
          "*** level 0 is rejected with AM_ERROR_INVALID_ARGUMENT - \"no interrupt "
          "request\" is never acknowledged");
    CHECK(am_memory_iack_cycle(&m->memory, 8u) == AM_ERROR_INVALID_ARGUMENT,
          "*** level 8 is rejected - three request lines cannot encode it, and it is "
          "never masked to 0 (ADR-0016 D3's posture: rejected, never clamped)");
    CHECK(am_memory_iack_cycle(&m->memory, 0xFFu) == AM_ERROR_INVALID_ARGUMENT,
          "level $FF is rejected - never masked to 7");
    CHECK(m->timing.cck == before && tr.count == 0u && m->bus.cpu_word_cycles == 0u
              && m->bus.cycle_cck_debt == 0u,
          "*** a rejected call moves NO machine time, counts NO grant and makes NO record: "
          "validation completes before time moves");

    CHECK(am_memory_iack_cycle(NULL, 5u) == AM_ERROR_INVALID_ARGUMENT,
          "a NULL memory is rejected with AM_ERROR_INVALID_ARGUMENT");
    memset(&uninitialized, 0, sizeof(uninitialized));
    CHECK(am_memory_iack_cycle(&uninitialized, 5u) == AM_ERROR_NOT_INITIALIZED,
          "an uninitialized memory is rejected with AM_ERROR_NOT_INITIALIZED");
    CHECK(am_memory_iack_cycle(&uninitialized, 0u) == AM_ERROR_NOT_INITIALIZED,
          "and the order is the accessors' (am_memory_load_rom's): NULL, then "
          "initialization, then the argument");

    CHECK(am_memory_iack_cycle(&m->memory, 1u) == AM_OK && tr.count == 1u
              && g_rec[0].address == IACK_ADDRESS(1u)
              && m->timing.cck == before + iack_cost_at(before),
          "and the same machine accepts a legal level at once - one record, dur CCK - so "
          "the rejections above were not vacuous");
    (void)am_bus_trace_detach(&m->bus);
}

/* ------------------------------------------------------------------ */
/* 8. A participant failure during the E wait                           */
/* ------------------------------------------------------------------ */

/*
 * THE INJECTION: the audio sink's tap (ADR-0046 D2) fires inside
 * enter_one_cck on every colour clock whose cck is a multiple of 64,
 * AFTER that clock's chipset tick succeeded. When armed, it marks the
 * chipset uninitialized, so the NEXT colour clock's chipset tick fails -
 * a participant failure at a chosen CCK, strictly inside the wait. A
 * bench-only manipulation of a subsystem field, disclosed like
 * test_machine_timed_bus.c's Part C; the machine is discarded afterwards.
 *
 * R0519 (ADR-0067 D3, R-PA2) MOVES THE INSTANT, NOT THE MECHANISM. The
 * sample is now computed by Paula's output process and delivered later:
 * inside enter_one_cck only at a LINE CLOSE (post-tick hpos 0, after that
 * clock's chipset tick and the drive, before the rows), carrying the line's
 * taps not yet delivered. So the fault sink is attached DISARMED before the
 * machine is driven to the boundary (an attach delivers what is pending to
 * the sink being replaced, ADR-0067 D3 (iii), which would otherwise take the
 * pending taps away), armed at the boundary, and fires at the first line
 * close after it - the same "after a successful tick, the next tick fails"
 * at a chosen CCK, now a multiple of 227 with a tap pending. The two
 * boundaries are re-derived below for it; every assertion is unchanged.
 */
typedef struct fault_ctx {
    am_machine_t *m;
    int armed;
    uint64_t fired_cck;
} fault_ctx_t;

static void fault_on_sample(void *ctx, int16_t left, int16_t right)
{
    fault_ctx_t *f = (fault_ctx_t *)ctx;

    (void)left;
    (void)right;
    if (f->armed) {
        f->m->chipset.initialized = 0;
        f->fired_cck = f->m->timing.cck;
        f->armed = 0;
    }
}

#define TAP_PERIOD_CCK 64u   /* ADR-0046 D2's K */
#define LINE_CCK_PAL 227u    /* R0519: samples reach the sink inside a clock only at a line close */

/* Seeds a machine to stand at `boundary` with mask 0, a sentinel in the
 * six stack bytes the frame would occupy, and the fault tap attached. */
static void setup_fault_machine(am_machine_t *m, uint64_t boundary,
                                fault_ctx_t *fault, am_audio_sink_t *sink,
                                am_bus_trace_t *tr)
{
    seed_machine(m);
    seed_move_to_sr(m, 0x2000u);
    (void)reset_dismissing_overlay(m);
    (void)am_machine_step(m);
    /* R0519: attached DISARMED before the drive, so the taps between the
     * last line close and the boundary stay pending for the armed sink */
    fault->m = m;
    fault->armed = 0;
    fault->fired_cck = 0u;
    sink->on_sample = fault_on_sample;
    sink->ctx = fault;
    (void)am_bus_audio_attach(&m->bus, sink);
    (void)am_bus_elapse(&m->bus, (uint32_t)(boundary - m->timing.cck), &m->memory);
    seed_word(m, INITIAL_SSP - 6u, 0xA5A5u);
    seed_word(m, INITIAL_SSP - 4u, 0xA5A5u);
    seed_word(m, INITIAL_SSP - 2u, 0xA5A5u);
    fault->armed = 1;
    (void)am_bus_trace_attach(&m->bus, tr, g_rec, 64u);
    m->bus.cpu_word_cycles = 0u;
}

static int stack_untouched(am_machine_t *m)
{
    uint16_t a = 0u;
    uint16_t b = 0u;
    uint16_t c = 0u;

    (void)am_memory_storage_read16(&m->memory, INITIAL_SSP - 6u, &a);
    (void)am_memory_storage_read16(&m->memory, INITIAL_SSP - 4u, &b);
    (void)am_memory_storage_read16(&m->memory, INITIAL_SSP - 2u, &c);
    return a == 0xA5A5u && b == 0xA5A5u && c == 0xA5A5u;
}

static void test_8_a_participant_failure_during_the_e_wait(void)
{
    /* A boundary at cck 61: E phase 1, dur 9, anchor 70 - and the tap at
     * 64 lies strictly inside (61, 70). All three derived below.
     * R0519: the injection instant is the first LINE CLOSE after the
     * boundary, with a tap pending: a boundary at cck 221 - E phase 1, dur 9,
     * anchor 230 - puts the close at 227 strictly inside (221, 230) with its
     * failing clock 228 still short of the anchor, and line 0's taps at 64,
     * 128 and 192 pending since the drive. */
    const uint64_t boundary = 221u;
    static am_cpu_t cpu_before;
    am_machine_t *m = &g_m;
    am_bus_trace_t tr;
    am_audio_sink_t sink;
    fault_ctx_t fault;
    uint64_t dur = iack_cost_at(boundary);
    uint64_t tap = ((boundary / LINE_CCK_PAL) + 1u) * LINE_CCK_PAL;   /* R0519: the delivering close */
    am_status_t status;
    int taken = 7;

    printf("test_8_a_participant_failure_during_the_e_wait\n");
    CHECK(boundary < tap && tap + 1u < boundary + dur
              && (tap - LINE_CCK_PAL) / TAP_PERIOD_CCK < boundary / TAP_PERIOD_CCK,
          "premise (R0519): the delivering line close (the first multiple of 227 after "
          "the boundary) lies strictly inside the acknowledge's E wait, its failing "
          "clock still short of the anchor, with a tap of that line pending");

    /* (a) The CPU primitive, called directly. */
    setup_fault_machine(m, boundary, &fault, &sink, &tr);
    CHECK(m->timing.cck == boundary && ((m->cpu.sr >> 8) & 7u) == 0u,
          "the machine stands at the boundary with mask 0");
    memcpy(&cpu_before, &m->cpu, sizeof(cpu_before));
    status = am_cpu_request_autovector_interrupt(&m->cpu, &m->memory, 5u, &taken);
    CHECK(fault.fired_cck == tap, "the chipset was failed at the tap, mid-wait");
    CHECK(status == AM_ERROR_NOT_INITIALIZED,
          "*** the participant's failure is returned unchanged through the acknowledge "
          "and the entry primitive");
    CHECK(taken == 0, "*** taken stays 0");
    CHECK(memcmp(&cpu_before, &m->cpu, sizeof(cpu_before)) == 0,
          "*** the CPU is BYTE-IDENTICAL: no mask update, no publication (the field "
          "still holds MOVE #imm,SR's cell), pc, ssp and stopped unchanged - ADR-0012's "
          "invariant untouched");
    CHECK(stack_untouched(m), "and nothing was pushed");
    CHECK(m->bus.cpu_word_cycles == 1u,
          "*** the grant STAYS CHARGED: cpu_word_cycles was counted before the wait "
          "(ADR-0015 D6: a grant that happened cannot be uncharged)");
    CHECK(tr.count == 0u,
          "*** NO trace record: the record is written after the wait, which never ended");
    CHECK(m->timing.cck < boundary + dur && m->bus.cycle_cck_debt > 0u,
          "the failure came before the anchor, and the rest of the wait is left "
          "outstanding rather than silently forgiven");
    /*
     * GATE 4 ADDITION (mutation M2, recorded in docs/gate4_result.md):
     * the check above only BOUNDED the instant, and a mutant that ignored
     * the acknowledge's status survived it - the injected failure is
     * sticky, so the vector read re-raised it one colour clock later with
     * every other observable identical. The instant is pinned instead,
     * from ADR-0015 D4's per-CCK order: the clock ticks, THEN the
     * participant, so the colour clock after the tap is entered (tap + 1)
     * and its chipset tick fails; returned AT ONCE, nothing further is
     * attempted - no vector read, no second colour clock.
     */
    CHECK(m->timing.cck == tap + 1u,
          "*** and it is returned AT ONCE: machine time stops at tap + 1, the colour clock "
          "whose chipset tick failed - no vector read is attempted after a failed "
          "acknowledge (A1.2.2: a bus failure is returned unchanged)");

    /* (b) Through the machine step, where the boundary remainder lives. */
    setup_fault_machine(m, boundary, &fault, &sink, &tr);
    memcpy(&cpu_before, &m->cpu, sizeof(cpu_before));
    m->bus.external_ipl = 5u;
    status = am_machine_step(m);
    CHECK(status == AM_ERROR_NOT_INITIALIZED && fault.fired_cck == tap,
          "the step returns the participant's failure");
    CHECK(memcmp(&cpu_before, &m->cpu, sizeof(cpu_before)) == 0 && stack_untouched(m),
          "the CPU and the stack are untouched through the step too");
    CHECK(tr.count == 0u && m->bus.cpu_word_cycles == 1u
              && m->timing.cck < boundary + dur,
          "*** NO boundary remainder is charged: no BOUNDARY record, the granted count "
          "never reset by a boundary, and machine time short even of the acknowledge's "
          "own anchor - let alone the 20 CCK of the documented remainder");
}

/* ------------------------------------------------------------------ */
/* 9. A vector-read failure after a successful acknowledge              */
/* ------------------------------------------------------------------ */

static void test_9_a_vector_read_failure_after_the_acknowledge(void)
{
    /* A boundary at cck 311: E phase 1, dur 9, anchor 320 = 5 x 64 - the
     * tap fires AT the anchor, after its tick, so the acknowledge
     * completes and the next colour clock - the vector read's - fails.
     * R0519: the injection instant is a LINE CLOSE; the first close that is
     * also an E anchor is 1135 = 5 x 227 = 227 x 5, reached from a boundary
     * at 1126 (E phase 1, dur 9), with line 4's taps at 960, 1024 and 1088
     * pending since the drive. */
    const uint64_t boundary = 1126u;
    static am_cpu_t cpu_before;
    am_machine_t *m = &g_m;
    am_bus_trace_t tr;
    am_audio_sink_t sink;
    fault_ctx_t fault;
    uint64_t dur = iack_cost_at(boundary);
    am_status_t status;
    int taken = 7;

    printf("test_9_a_vector_read_failure_after_the_acknowledge\n");
    CHECK((boundary + dur) % LINE_CCK_PAL == 0u
              && (boundary + dur - LINE_CCK_PAL) / TAP_PERIOD_CCK < boundary / TAP_PERIOD_CCK,
          "premise (R0519): the acknowledge's anchor is a line close with a tap of "
          "that line pending - the delivery instant inside enter_one_cck");

    setup_fault_machine(m, boundary, &fault, &sink, &tr);
    memcpy(&cpu_before, &m->cpu, sizeof(cpu_before));
    status = am_cpu_request_autovector_interrupt(&m->cpu, &m->memory, 5u, &taken);
    CHECK(fault.fired_cck == boundary + dur, "the chipset was failed at the anchor");
    CHECK(status == AM_ERROR_NOT_INITIALIZED && taken == 0,
          "the vector read's failure is returned, and taken stays 0");
    CHECK(tr.count >= 1u && is_iack_record(&g_rec[0])
              && g_rec[0].address == IACK_ADDRESS(5u)
              && (uint64_t)g_rec[0].e_wait == dur && g_rec[0].cck == boundary + dur,
          "*** the acknowledge COMPLETED: its record is there, at the anchor, with its "
          "full duration");
    CHECK(m->timing.cck >= boundary + dur && m->bus.cpu_word_cycles >= 1u,
          "*** and its time STAYS CHARGED - the machine does not rewind past the anchor, "
          "and the grant is still counted");
    CHECK(memcmp(&cpu_before, &m->cpu, sizeof(cpu_before)) == 0 && stack_untouched(m),
          "*** no mask update and no publication: the CPU is byte-identical and nothing "
          "was pushed - the vector read failed first, before any CPU state moved");
}

/* ------------------------------------------------------------------ */
/* 10. X-P16's real count                                               */
/* ------------------------------------------------------------------ */

static void test_10_x_p16_real_count(void)
{
    am_machine_t *m = &g_m;
    am_bus_trace_t tr;
    unsigned i;
    unsigned reads = 0u;
    unsigned writes = 0u;
    unsigned boundaries = 0u;

    printf("test_10_x_p16_real_count\n");
    seed_machine(m);
    seed_move_to_sr(m, 0x2000u);
    (void)reset_dismissing_overlay(m);
    (void)am_machine_step(m);
    (void)am_bus_trace_attach(&m->bus, &tr, g_rec, 64u);
    m->bus.external_ipl = 3u;
    CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == HANDLER_BASE, "a level-3 entry is taken");
    for (i = 0u; i < tr.count; i++) {
        if (g_rec[i].kind == (uint8_t)AM_BUS_TRACE_BOUNDARY) {
            boundaries++;
        } else if (g_rec[i].is_write != 0u) {
            writes++;
        } else {
            reads++;
        }
    }
    CHECK(boundaries == 1u && reads + writes == 6u,
          "the entry step performs six word cycles and one boundary");
    CHECK(reads == 3u && writes == 3u,
          "*** X-P16: the entry REALLY performs (3/3) - the acknowledge (1) and the vector "
          "read (2); pc push32 (2) and sr push16 (1)");
    CHECK(m->cpu.last_instruction_timing.r == INTERRUPT_CELL_R
              && m->cpu.last_instruction_timing.w == INTERRUPT_CELL_W
              && m->cpu.last_instruction_timing.r - reads == 2u
              && m->cpu.last_instruction_timing.w == writes,
          "*** against the published (5/3): the writes match and exactly TWO reads are "
          "missing - the handler-prefetch pair, X-P16's remainder (A1.2.7). The "
          "acknowledge half is discharged");
    (void)am_bus_trace_detach(&m->bus);
}

/* ------------------------------------------------------------------ */
/* 11. The Interrupt cell published EXACT, bench and wired              */
/* ------------------------------------------------------------------ */

static void test_11_the_interrupt_cell_is_published_exact(void)
{
    static am_cpu_t cpu;
    static am_memory_t memory;
    am_machine_t *m = &g_m;
    int taken = 0;

    printf("test_11_the_interrupt_cell_is_published_exact\n");

    /* The bench posture: a CPU and a memory with no bus. */
    memset(&cpu, 0, sizeof(cpu));
    memset(&memory, 0, sizeof(memory));
    (void)am_cpu_init(&cpu);
    (void)am_memory_init(&memory);
    (void)am_memory_write32(&memory, 31u * 4u, HANDLER_BASE);
    cpu.ssp = INITIAL_SSP;
    CHECK(am_cpu_request_autovector_interrupt(&cpu, &memory, 7u, &taken) == AM_OK
              && taken == 1 && cpu.pc == HANDLER_BASE,
          "at the bench posture a level-7 entry is taken (the acknowledge is a no-op)");
    CHECK(cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
              && cpu.last_instruction_timing.n == INTERRUPT_CELL_N
              && cpu.last_instruction_timing.r == INTERRUPT_CELL_R
              && cpu.last_instruction_timing.w == INTERRUPT_CELL_W,
          "*** BENCH: the entry publishes Table 8-14's Interrupt cell 44(5/3), kind EXACT - "
          "X-C7 is DISCHARGED (ADR-0024 A1.2.3): the footnote's condition is modelled");

    /* The wired posture: a composed machine's step. */
    seed_machine(m);
    (void)reset_dismissing_overlay(m);
    m->bus.external_ipl = 7u;
    CHECK(am_machine_step(m) == AM_OK && m->cpu.pc == HANDLER_BASE,
          "on a composed machine the level-7 entry is taken");
    CHECK(m->cpu.last_instruction_timing.kind == (uint16_t)AM_CPU_TIMING_KIND_EXACT
              && m->cpu.last_instruction_timing.n == INTERRUPT_CELL_N
              && m->cpu.last_instruction_timing.r == INTERRUPT_CELL_R
              && m->cpu.last_instruction_timing.w == INTERRUPT_CELL_W,
          "*** WIRED: the same cell, the same kind - one publication, whatever the posture");
}

int main(void)
{
    printf("=== Aminds R0451 - the autovectored interrupt acknowledge as an E-synchronized "
           "cycle (ADR-0024 A1) verification ===\n\n");

    test_1_the_entry_total_at_all_five_boundary_phases();
    test_2_both_anchor_parities();
    test_3_an_unconditioned_vector_read_pays_no_parity_cck();
    test_4_the_acknowledge_never_contends();
    test_5_the_trace_record();
    test_6_the_bench_posture_is_a_no_op();
    test_7_level_validation();
    test_8_a_participant_failure_during_the_e_wait();
    test_9_a_vector_read_failure_after_the_acknowledge();
    test_10_x_p16_real_count();
    test_11_the_interrupt_cell_is_published_exact();

    printf("\n");
    if (g_failures == 0) {
        printf("=== RESULT: ALL CHECKS PASSED ===\n");
        return 0;
    }
    printf("=== RESULT: %d CHECK(S) FAILED ===\n", g_failures);
    return 1;
}
