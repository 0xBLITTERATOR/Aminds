/*
 * test_irq_level.c - R0530 T-LEVEL (spec specs/irq_level.md section 3.1): PORTS and EXTER follow the LEVEL of the CIA /IRQ
 * lines (ADR-0023 Amendment A1, interpretation I-5), including the same-colour-clock re-assert (A1.D2).
 *
 * ONE SOURCE, BUILT TWICE: test_irq_level links aminds_machine, test_irq_level_ref links aminds_reference (the corrected Frozen
 * Reference). Both must pass every case - the correction is the same in the two trees.
 *
 * EXPECTATIONS ARE DERIVED FROM A1, NEVER FROM A RUN (the precedent of R0529's absolute expectations), and each case also
 * asserts that the situation it describes was actually produced (no vacuous pass): "/IRQ low and the bit set" is checked in the
 * chipset's own state before the thing under test is done.
 *
 * L12 (the controls) is not in this program: it is run once at Gate 3 against scratch copies of the unchanged sources and of the
 * next-colour-clock build, and recorded in docs/gate3_implementation_notes.md, so that these cases are shown able to fail.
 */
#include "r0530_common.h"

#define UNDONE_REPEATS 5u

static void put16(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static void put32(am_machine_t *m, uint32_t address, uint32_t value)
{
    (void)am_memory_storage_write32(&m->memory, address, value);
}

/* Timer B underflows and the line falls: the chain of ADR-0023's Consequences, brought to the state "line low, bit set". */
static int produce_event(am_machine_t *m, const side_t *s, const char *what)
{
    int ok = 1;

    arm_tb(m, s, 2u);
    ok = run_until_line(m, s, 400u) != 0u;
    (void)elapse(m, 2u);
    CHECK(ok && line_of(m, s) == 1u && bit_set(m, s), what);
    return ok;
}

/* ------------------------------------------------------------------ */
/* L1 - L3, L9, L10                                                   */
/* ------------------------------------------------------------------ */

static void l1_event(const side_t *s)
{
    static am_machine_t m;

    printf("L1 timer B underflows [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500, INTENA set to INTEN + the bit");
    CHECK(level_of(&m) == 0u && m.chipset.intreq == 0u && line_of(&m, s) == 0u,
          "before the event: /IRQ released, INTREQ empty, level 0");
    CHECK(produce_event(&m, s, "timer B underflowed: /IRQ is asserted and the INTREQ bit is set"),
          "the situation was produced");
    CHECK(level_of(&m) == s->level, "...and Paula presents the bit's level (unchanged behaviour: the chain of ADR-0023)");
}

static void l2_clear_while_low(const side_t *s)
{
    static am_machine_t m;
    unsigned i;

    printf("L2 clear while the line is low, no ICR read [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(produce_event(&m, s, "the line is low and the bit is set (the state a clear is written into)"), "produced");
    for (i = 0u; i < UNDONE_REPEATS; i++) {
        uint8_t line_before = line_of(&m, s);

        wr16(&m, INTREQ, s->bit);          /* SET/CLR clear of the bit, no elapse after it */
        CHECK(line_before == 1u && line_of(&m, s) == 1u,
              "the situation: the line was low before the write and is still low after it (only an ICR read releases it)");
        CHECK(bit_set(&m, s),
              "*** IN THE SAME COLOUR CLOCK (A1.D2): straight after the write, with no elapse, the chipset holds the bit set");
        CHECK(level_of(&m) == s->level,
              "*** ...and am_chipset_ipl still reports the bit's level: the level never dips");
        CHECK(rd16(&m, INTREQR) == s->bit, "*** ...and an INTREQR read through the bus returns the bit alone");
    }
    CHECK(UNDONE_REPEATS >= 3u, "the clear was repeated three or more times and was undone every time (the same each time)");
}

static void l3_icr_first(const side_t *s)
{
    static am_machine_t m;
    uint8_t icr;

    printf("L3 ICR first, then clear: the documented discipline [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(produce_event(&m, s, "line low, bit set"), "produced");
    icr = rd8(&m, side_reg(s, AM_CIA_REG_ICR));
    CHECK((icr & AM_CIA_ICR_IR) != 0u && (icr & AM_CIA_ICR_TB) != 0u,
          "the ICR read reports IR and the timer B source (node0142)");
    CHECK(line_of(&m, s) == 0u, "the ICR read RELEASES /IRQ (\"the IRQ line returns to a high state\")");
    CHECK(bit_set(&m, s) && level_of(&m) == s->level,
          "*** a releasing line clears NOTHING: the bit is still set and the level still presented (INTREQ is a latch, F-II1)");
    wr16(&m, INTREQ, s->bit);
    CHECK(!bit_set(&m, s) && level_of(&m) == 0u && rd16(&m, INTREQR) == 0u,
          "the clear written after the release takes effect at once");
    (void)elapse(&m, 200u);
    CHECK(!bit_set(&m, s) && level_of(&m) == 0u,
          "*** and it STICKS: after elapse(200) the bit is still clear and the level 0");
}

static void l9_intena_independent(const side_t *s)
{
    static am_machine_t m;

    printf("L9 visibility independent of INTENA [%s]\n", s->name);
    CHECK(compose(&m, &am_machine_profile_a500_pal), "a composed PAL A500");
    wr16(&m, INTENA, 0xC000u);                 /* INTEN only: the bit's own enable is NOT set */
    CHECK(produce_event(&m, s, "line low, bit set, with the bit's enable clear"), "produced");
    CHECK(rd16(&m, INTREQR) == s->bit,
          "*** the bit shows in INTREQR: the rule sets the bit, INTENA only gates the LEVEL");
    CHECK(level_of(&m) == 0u, "...and the presented level is 0");
}

static void l10_prev_retained(const side_t *s)
{
    static am_machine_t m;

    printf("L10 irq_prev_* retained as observed state [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(prev_of(&m, s) == 0u, "released: the previous-level memory is 0");
    CHECK(produce_event(&m, s, "line low, bit set"), "produced");
    CHECK(prev_of(&m, s) == 1u,
          "irq_prev_* is 1 while the line is asserted (the six assertions of test_machine_interrupts.c that read it stay true)");
    (void)rd8(&m, side_reg(s, AM_CIA_REG_ICR));
    (void)elapse(&m, 10u);
    CHECK(line_of(&m, s) == 0u && prev_of(&m, s) == 0u,
          "...and 0 after the ICR read and an elapse: written every colour clock, as before (A1.D4)");
}

/* ------------------------------------------------------------------ */
/* L4 - the race in miniature (Gate 0's S2)                           */
/* ------------------------------------------------------------------ */

static int race(am_machine_t *m, const side_t *s, int verbose)
{
    int ok = 1;

    if (!fixture(m, s)) { return 0; }
    if (!produce_event(m, s, "event 1: line low, bit set")) { return 0; }
    (void)rd8(m, side_reg(s, AM_CIA_REG_ICR));                          /* the server reads the ICR */
    if (verbose) {
        CHECK(line_of(m, s) == 0u && bit_set(m, s), "the server read the ICR: /IRQ released, the bit still set");
    }
    restart_tb(m, s, 2u);                                              /* the handler it dispatches starts a one-shot */
    ok = run_until_line(m, s, 400u) != 0u;
    if (verbose) {
        CHECK(ok && line_of(m, s) == 1u && bit_set(m, s),
              "*** the race: the one-shot underflowed while the bit was STILL SET (the line fell while the bit was set)");
    }
    wr16(m, INTREQ, s->bit);                                           /* the system's clear after the chain */
    if (verbose) {
        CHECK(bit_set(m, s) && level_of(m) == s->level,
              "*** immediately after the clear (no elapse): the bit is set again and the level is still presented");
    }
    ok = ok && bit_set(m, s) && level_of(m) == s->level;
    (void)rd8(m, side_reg(s, AM_CIA_REG_ICR));                         /* the second pass reads the ICR ... */
    wr16(m, INTREQ, s->bit);                                           /* ... and clears */
    (void)elapse(m, 200u);
    if (verbose) {
        CHECK(!bit_set(m, s) && level_of(m) == 0u && line_of(m, s) == 0u,
              "then ICR read and clear: the clear sticks (bit clear, level 0, line released)");
    }
    return ok && !bit_set(m, s);
}

static void l4_race(const side_t *s)
{
    static am_machine_t m;

    printf("L4 the race, in miniature [%s]\n", s->name);
    CHECK(race(&m, s, 1), "the whole sequence ran as specified");
}

static void l11_determinism(void)
{
    static am_machine_t a, b;

    printf("L11 determinism: two identical runs of L4 end byte-equal\n");
    CHECK(race(&a, &SIDE_A, 0) && race(&b, &SIDE_A, 0), "both runs of the CIA-A race completed");
    CHECK(machine_equal(&a, &b), "the two machines are equal (cpu, memory, timing, chipset, bus): CIA-A");
    CHECK(race(&a, &SIDE_B, 0) && race(&b, &SIDE_B, 0), "both runs of the CIA-B race completed");
    CHECK(machine_equal(&a, &b), "the two machines are equal: CIA-B");
}

/* ------------------------------------------------------------------ */
/* L6 - I-4's path (ii): the CIA mask cleared while /IRQ is asserted    */
/* ------------------------------------------------------------------ */

static void l6_mask_cleared(const side_t *s)
{
    static am_machine_t m;

    printf("L6 the CIA mask cleared while /IRQ is asserted [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(produce_event(&m, s, "line low, bit set"), "produced");
    wr8(&m, side_reg(s, AM_CIA_REG_ICR), AM_CIA_ICR_TB);               /* SETCLR = 0: clear the timer B mask */
    CHECK(line_of(&m, s) == 1u,
          "the line STAYS low after the mask write (node0142: only an ICR read releases it)");
    wr16(&m, INTREQ, s->bit);
    CHECK(bit_set(&m, s) && level_of(&m) == s->level,
          "*** a following INTREQ clear is undone in the same colour clock: nothing is lost (I-4's path (ii) cannot occur)");
    (void)rd8(&m, side_reg(s, AM_CIA_REG_ICR));
    wr16(&m, INTREQ, s->bit);
    (void)elapse(&m, 200u);
    CHECK(!bit_set(&m, s) && level_of(&m) == 0u, "ICR read then clear: it sticks");
}

/* ------------------------------------------------------------------ */
/* L7 - the SET/CLR protocol, untouched                               */
/* ------------------------------------------------------------------ */

static void l7_setclr(const side_t *s)
{
    static am_machine_t m;

    printf("L7 SET/CLR protocol untouched [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500 with no CIA event");
    CHECK(line_of(&m, s) == 0u && !bit_set(&m, s), "the line is released");
    wr16(&m, INTREQ, (uint16_t)(0x8000u | s->bit));
    CHECK(bit_set(&m, s) && rd16(&m, INTREQR) == s->bit && level_of(&m) == s->level,
          "INTREQ := SET|bit sets the bit whatever the line");
    wr16(&m, INTREQ, 0x0004u);
    CHECK(bit_set(&m, s) && rd16(&m, INTREQR) == s->bit,
          "clearing ANOTHER bit leaves the bit alone (the 0-bits of a write are never touched)");
    wr16(&m, INTENA, s->bit);                                          /* clear the bit's enable */
    CHECK(bit_set(&m, s) && level_of(&m) == 0u, "INTENA gating untouched: the enable cleared, the bit stays, the level is 0");
    wr16(&m, INTENA, (uint16_t)(0x8000u | s->bit));
    CHECK(level_of(&m) == s->level, "...and the enable set again presents the level");
    wr16(&m, INTREQ, s->bit);
    CHECK(!bit_set(&m, s) && level_of(&m) == 0u, "a clear with the line released sticks (nothing re-sets it)");
}

/* ------------------------------------------------------------------ */
/* L8 - RESET with the line low and the bit set                       */
/* ------------------------------------------------------------------ */

static void l8_reset(const side_t *s)
{
    static am_machine_t m;

    printf("L8 RESET with the line low and the bit set [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(produce_event(&m, s, "line low, bit set"), "produced (am_machine_reset path)");
    CHECK(am_machine_reset(&m) == AM_OK, "am_machine_reset returns AM_OK");
    CHECK(m.chipset.intreq == 0u && m.chipset.cia_a.irq_line == 0u && m.chipset.cia_b.irq_line == 0u,
          "INTREQ is zero and both CIAs are reset (the line released)");
    (void)elapse(&m, 200u);
    CHECK(m.chipset.intreq == 0u && level_of(&m) == 0u,
          "*** after elapse(200) the bit is STILL clear: no spurious re-assert after a reset");
    CHECK(m.chipset.irq_prev_a == 0u && m.chipset.irq_prev_b == 0u, "irq_prev_a == irq_prev_b == 0");

    CHECK(fixture(&m, s), "a fresh machine for the RESET instruction");
    CHECK(produce_event(&m, s, "line low, bit set"), "produced (RESET instruction path)");
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK, "the overlay is down, so the seeded RESET is what the CPU fetches");
    put16(&m, 0x100u, 0x4E70u);                                         /* RESET */
    put16(&m, 0x102u, 0x4E71u);                                         /* NOP   */
    put16(&m, 0x104u, 0x4E71u);
    CHECK(am_machine_step(&m) == AM_OK, "one machine step executes the RESET instruction");
    CHECK(m.chipset.intreq == 0u && m.chipset.cia_a.irq_line == 0u && m.chipset.cia_b.irq_line == 0u,
          "INTREQ is zero and both CIAs are reset");
    (void)elapse(&m, 200u);
    CHECK(m.chipset.intreq == 0u && level_of(&m) == 0u,
          "*** after elapse(200) the bit is STILL clear");
    CHECK(m.chipset.irq_prev_a == 0u && m.chipset.irq_prev_b == 0u, "irq_prev_a == irq_prev_b == 0");
}

/* ------------------------------------------------------------------ */
/* L15 - the tick block's own rule, in isolation (found at Gate 3)     */
/* ------------------------------------------------------------------ */

/*
 * WHY THIS CASE EXISTS. With the write-path statements of A1.D2 in place, every guest-reachable clear of a bit while its line is low
 * is undone IN THE WRITE, so the tick block's level condition is observationally redundant for any state a guest program can reach:
 * L2, L4, L6 and T-CHAIN cannot tell it from the old edge condition. The tick rule is still part of A1 (A1.D1 (a)) and it is the
 * rule that sets the bit on the event itself, so it is pinned here WHITE-BOX, as seed_rotation pins the drive's phase: the bit is
 * cleared by a direct poke of the chipset's state - a clear no INTREQ write made, so no write path undid it - with the line still
 * low, and the next colour clock's PORTS/EXTER block must set it again and present the level.
 */
static void l15_tick_rule_alone(const side_t *s)
{
    static am_machine_t m;

    printf("L15 the tick block's rule in isolation, white-box [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(produce_event(&m, s, "line low, bit set"), "produced");
    CHECK(prev_of(&m, s) == 1u, "the previous-level memory holds the line asserted (so an edge rule would see no edge)");
    m.chipset.intreq = (uint16_t)(m.chipset.intreq & (uint16_t)~s->bit);          /* the poke: no write path involved */
    CHECK(!bit_set(&m, s) && line_of(&m, s) == 1u, "the bit is clear and the line is still low (the poke worked)");
    (void)elapse(&m, 1u);
    CHECK(bit_set(&m, s),
          "*** one colour clock later the PORTS/EXTER block has set the bit again: it follows the line's LEVEL, not its edge (A1.D1 (a))");
    CHECK(level_of(&m) == s->level, "...and the block presented the level (the derivation ran)");
}

/* ------------------------------------------------------------------ */
/* L13 - clear-then-read, the reverse of node030C's order (C5)        */
/* ------------------------------------------------------------------ */

#define L13_COUNTER   0x00000400u
#define L13_ICRBYTE   0x00000402u
#define L13_HANDLER   0x00000500u
#define L13_RUN_CCK   100000u

static void l13a_clear_then_read_pokes(const side_t *s)
{
    static am_machine_t m;

    printf("L13a clear-then-read as register accesses [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(produce_event(&m, s, "the handler is entered: line low, bit set, level presented"), "produced");
    wr16(&m, INTREQ, s->bit);                                                  /* the handler clears FIRST ... */
    CHECK(bit_set(&m, s) && level_of(&m) == s->level && line_of(&m, s) == 1u,
          "*** the clear is UNDONE IN THE SAME COLOUR CLOCK (the chipset's own state: bit set, level presented, line still low)");
    (void)rd8(&m, side_reg(s, AM_CIA_REG_ICR));                                /* ... and reads the ICR AFTER */
    CHECK(line_of(&m, s) == 0u && bit_set(&m, s) && level_of(&m) == s->level,
          "the ICR read releases the line and the bit STAYS set (a releasing line clears nothing): the level is still presented, so "
          "the CPU is re-entered once");
    wr16(&m, INTREQ, s->bit);                                                  /* the second pass clears */
    CHECK(!bit_set(&m, s) && level_of(&m) == 0u, "the second pass's clear sticks at once");
    (void)elapse(&m, 200u);
    CHECK(!bit_set(&m, s) && level_of(&m) == 0u, "...and stays clear after elapse(200)");
}

static void l13_clear_then_read(const side_t *s)
{
    static am_machine_t m;
    uint32_t icr_addr = side_reg(s, AM_CIA_REG_ICR);
    uint32_t h = L13_HANDLER;
    uint16_t counter = 0u;
    uint8_t first_icr = 0xEEu;
    uint8_t last_icr = 0xEEu;
    uint64_t start;
    int seen_first = 0;
    int bad_step = 0;

    printf("L13 clear-then-read, the reverse of node030C's order [%s]\n", s->name);
    CHECK(fixture(&m, s), "a composed PAL A500");
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK, "the overlay is down");
    /* main: MOVE #$2000,SR (mask 0), then BRA.S * */
    put16(&m, 0x100u, 0x46FCu); put16(&m, 0x102u, 0x2000u); put16(&m, 0x104u, 0x60FEu);
    /* the level's autovector: vector 24 + level */
    put32(&m, (uint32_t)(24u + s->level) * 4u, L13_HANDLER);
    /* the handler: clear FIRST, read the ICR AFTER, store the ICR, count, RTE */
    put16(&m, h, 0x33FCu);          h += 2u;                      /* MOVE.W #bit,$DFF09C  */
    put16(&m, h, s->bit);           h += 2u;
    put16(&m, h, 0x00DFu);          h += 2u;
    put16(&m, h, 0xF09Cu);          h += 2u;
    put16(&m, h, 0x1039u);          h += 2u;                      /* MOVE.B icr,D0        */
    put16(&m, h, (uint16_t)(icr_addr >> 16)); h += 2u;
    put16(&m, h, (uint16_t)(icr_addr & 0xFFFFu)); h += 2u;
    put16(&m, h, 0x13C0u);          h += 2u;                      /* MOVE.B D0,$402       */
    put16(&m, h, 0x0000u);          h += 2u;
    put16(&m, h, (uint16_t)L13_ICRBYTE); h += 2u;
    put16(&m, h, 0x5279u);          h += 2u;                      /* ADDQ.W #1,$400       */
    put16(&m, h, 0x0000u);          h += 2u;
    put16(&m, h, (uint16_t)L13_COUNTER); h += 2u;
    put16(&m, h, 0x4E73u);                                        /* RTE                  */
    put16(&m, L13_COUNTER, 0u);

    arm_tb(&m, s, 2u);
    start = m.timing.cck;
    while (m.timing.cck < start + L13_RUN_CCK) {
        uint16_t v = 0u;
        uint8_t b = 0u;

        if (am_machine_step(&m) != AM_OK) { bad_step = 1; break; }
        (void)am_memory_storage_read16(&m.memory, L13_COUNTER, &v);
        (void)am_memory_storage_read8(&m.memory, L13_ICRBYTE, &b);
        if (v == 1u && !seen_first) {
            seen_first = 1;
            first_icr = b;
        }
        counter = v;
        last_icr = b;
    }
    CHECK(!bad_step, "the machine stepped 100,000 colour clocks without an error");
    CHECK(seen_first && (first_icr & AM_CIA_ICR_IR) != 0u && (first_icr & AM_CIA_ICR_TB) != 0u,
          "the FIRST pass: the handler was entered with the event pending, and its ICR read returned IR and timer B");
    CHECK(counter == 2u,
          "*** the CPU is re-entered EXACTLY ONCE more: the count of level entries over 100,000 colour clocks is 2, never 3 "
          "(A1.D1 cost (iii): clear-then-read costs one extra entry)");
    CHECK(last_icr == 0x00u, "*** the SECOND pass's ICR read returned an EMPTY ICR (no event bits)");
    CHECK(!bit_set(&m, s) && level_of(&m) == 0u && line_of(&m, s) == 0u,
          "*** and the second pass's clear STUCK: the bit is clear, the level 0 and the line released after the run");
}

/* ------------------------------------------------------------------ */
/* L14 - a single $2008 clear with both lines low (C5)                */
/* ------------------------------------------------------------------ */

static void l14_both_lines(void)
{
    static am_machine_t m;
    uint32_t spent;
    int both = 0;

    printf("L14 a single $2008 clear with both lines low\n");
    CHECK(compose(&m, &am_machine_profile_a500_pal), "a composed PAL A500");
    wr16(&m, INTENA, 0xE008u);                 /* INTEN + EXTER + PORTS */
    arm_tb(&m, &SIDE_A, 2u);
    arm_tb(&m, &SIDE_B, 2u);
    for (spent = 0u; spent < 400u; spent++) {
        (void)elapse(&m, 1u);
        if (m.chipset.cia_a.irq_line != 0u && m.chipset.cia_b.irq_line != 0u) { both = 1; break; }
    }
    (void)elapse(&m, 2u);
    CHECK(both && (m.chipset.intreq & 0x2008u) == 0x2008u && level_of(&m) == 6u,
          "both lines are low and PORTS and EXTER are both set (the level is 6, the higher)");

    wr16(&m, INTREQ, 0x2008u);                 /* clears both bits in one write */
    /* the chipset's own state is read BEFORE the bus read: an INTREQR read through the bus settles the previous grant's colour clocks
     * first (am_bus.c), so it would hide a re-set that came one colour clock late */
    CHECK((m.chipset.intreq & 0x2008u) == 0x2008u && level_of(&m) == 6u,
          "*** (a) immediately after the write (no elapse), in the chipset's own state: both bits are set again and the level is 6");
    CHECK(rd16(&m, INTREQR) == 0x2008u, "...and an INTREQR read through the bus returns $2008");

    (void)rd8(&m, CIAB_ICR);                   /* release CIA-B only */
    CHECK(m.chipset.cia_b.irq_line == 0u && m.chipset.cia_a.irq_line == 1u, "(b) CIA-B released, CIA-A still low");
    wr16(&m, INTREQ, 0x2008u);
    CHECK((m.chipset.intreq & 0x2008u) == 0x0008u && level_of(&m) == 2u,
          "*** (b) PORTS is set again (CIA-A still low) and EXTER STAYS CLEAR (its line is released): level 2, in the chipset's own state");
    CHECK(rd16(&m, INTREQR) == 0x0008u, "...INTREQR reads $0008");

    (void)rd8(&m, CIAA_REG(AM_CIA_REG_ICR));   /* release CIA-A */
    wr16(&m, INTREQ, 0x0008u);
    CHECK(rd16(&m, INTREQR) == 0x0000u && level_of(&m) == 0u,
          "(c) with both released, the clear sticks: INTREQR reads 0 and the level is 0");
    (void)elapse(&m, 200u);
    CHECK(rd16(&m, INTREQR) == 0x0000u && level_of(&m) == 0u, "...and it stays so after elapse(200): each bit follows its own line");
}

int main(void)
{
    const side_t *sides[2];
    unsigned i;

    sides[0] = &SIDE_A;
    sides[1] = &SIDE_B;
    printf("R0530 T-LEVEL on the %s\n", R0530_TREE);
    for (i = 0u; i < 2u; i++) {
        l1_event(sides[i]);
        l2_clear_while_low(sides[i]);
        l3_icr_first(sides[i]);
        l4_race(sides[i]);
        l6_mask_cleared(sides[i]);
        l7_setclr(sides[i]);
        l8_reset(sides[i]);
        l9_intena_independent(sides[i]);
        l10_prev_retained(sides[i]);
        l13a_clear_then_read_pokes(sides[i]);
        l13_clear_then_read(sides[i]);
        l15_tick_rule_alone(sides[i]);
    }
    l11_determinism();
    l14_both_lines();
    printf("T-LEVEL (%s): %d checks, %d failures\n", R0530_TREE, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
