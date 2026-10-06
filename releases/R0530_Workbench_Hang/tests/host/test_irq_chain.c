/*
 * test_irq_chain.c - R0530 T-CHAIN (spec specs/irq_level.md section 3.2): the race as a PROGRAM, not as register pokes.
 *
 * A hand-assembled 68000 level-2 handler (autovector 26, address $68) does what Kickstart 1.3's CIA-A server chain did at
 * field 2,502 of the hang (Gate 0 S2): (1) it reads CIA-A's ICR, (2) the first time only, it restarts timer B as a one-shot with
 * a count N, (3) it spins long enough for that timer to underflow while the handler is still running, (4) it clears INTREQ's
 * PORTS (as Exec does after the chain, RKM node030C), (5) it counts itself in RAM and RTEs.
 *
 * Single-stepped with am_machine_step. Asserted BEFORE step (4) executes: /IRQ is asserted and PORTS is set (the race happened:
 * the line fell while the bit was set). AFTER the run: the counter is 2 - the clear was undone because the line was still low,
 * the handler was entered again, read the ICR (releasing the line) and its clear stuck - and it stays 2 over 100,000 colour
 * clocks (no livelock once the ICR discipline is observed: the second pass does not restart the timer).
 *
 * The control (the unchanged sources) ends at counter 1: the second event is lost for good. The next-colour-clock build also
 * ends at 2 (the guest's RTE follows the clear by more than one colour clock), so T-CHAIN does not tell the two timings apart;
 * T-COP does.
 *
 * K and N are DERIVED from the model's constants and asserted, not tuned until it passes: the E period is
 * AM_TIMING_E_PERIOD_CCK (5) colour clocks; a taken DBRA is 10 CPU clocks and a colour clock is 2 CPU clocks, so one iteration
 * of the spin is also 5 colour clocks.
 *
 * ONE SOURCE, BUILT TWICE (aminds_machine and the corrected aminds_reference).
 */
#include "r0530_common.h"

#define COUNTER       0x00000400u
#define HANDLER       0x00000500u
#define H_CLEAR_PC    (HANDLER + 0x26u)        /* the MOVE.W #8,$DFF09C - step (4) */
#define N_ONESHOT     20u                      /* the count the handler restarts timer B with */
#define SPIN_K        (N_ONESHOT + 10u)        /* DBRA iterations - 1 */
#define RUN_CCK       100000u

static void put16(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

static void put32(am_machine_t *m, uint32_t address, uint32_t value)
{
    (void)am_memory_storage_write32(&m->memory, address, value);
}

static uint16_t get16(am_machine_t *m, uint32_t address)
{
    uint16_t v = 0xEEEEu;

    (void)am_memory_storage_read16(&m->memory, address, &v);
    return v;
}

int main(void)
{
    static am_machine_t m;
    uint32_t h = HANDLER;
    uint16_t counter = 0u;
    uint64_t start;
    int reached_clear = 0;
    int race_at_clear = 0;
    int bad_step = 0;
    const uint32_t spin_cck = 5u * SPIN_K + 7u;                   /* K DBRA taken (10 clocks) + the last one (14), 2 clocks per colour clock */
    const uint32_t timer_cck = (N_ONESHOT + 1u) * AM_TIMING_E_PERIOD_CCK + AM_TIMING_E_PERIOD_CCK;  /* N+1 E clocks and a phase */

    printf("R0530 T-CHAIN on the %s\n", R0530_TREE);
    CHECK(spin_cck >= timer_cck + 20u,
          "K and N are derived, not tuned: the spin (5K+7 colour clocks) outlasts timer B's one-shot ((N+1)*E + E colour clocks) "
          "by at least 20 colour clocks");
    CHECK(fixture(&m, &SIDE_A), "a composed PAL A500, INTENA := INTEN + PORTS");
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK, "the overlay is down");

    /* main: MOVE #$2000,SR (mask 0); BRA.S * */
    put16(&m, 0x100u, 0x46FCu); put16(&m, 0x102u, 0x2000u); put16(&m, 0x104u, 0x60FEu);
    put32(&m, 26u * 4u, HANDLER);                                 /* level 2 = vector 26 */

    put16(&m, h, 0x1039u); h += 2u; put16(&m, h, 0x00BFu); h += 2u; put16(&m, h, 0xED01u); h += 2u;   /* 00 MOVE.B $BFED01,D0 (1) */
    put16(&m, h, 0x4A79u); h += 2u; put16(&m, h, 0x0000u); h += 2u; put16(&m, h, 0x0400u); h += 2u;   /* 06 TST.W $400            */
    put16(&m, h, 0x6610u); h += 2u;                                                                    /* 0C BNE.S skip            */
    put16(&m, h, 0x13FCu); h += 2u; put16(&m, h, N_ONESHOT); h += 2u; put16(&m, h, 0x00BFu); h += 2u; put16(&m, h, 0xE601u); h += 2u;  /* 0E MOVE.B #N,$BFE601 (2) */
    put16(&m, h, 0x13FCu); h += 2u; put16(&m, h, 0x0000u); h += 2u;   put16(&m, h, 0x00BFu); h += 2u; put16(&m, h, 0xE701u); h += 2u;  /* 16 MOVE.B #0,$BFE701 (2) */
    put16(&m, h, 0x323Cu); h += 2u; put16(&m, h, SPIN_K); h += 2u;                                     /* 1E MOVE.W #K,D1   (3)    */
    put16(&m, h, 0x51C9u); h += 2u; put16(&m, h, 0xFFFEu); h += 2u;                                    /* 22 DBRA D1,*             */
    put16(&m, h, 0x33FCu); h += 2u; put16(&m, h, 0x0008u); h += 2u; put16(&m, h, 0x00DFu); h += 2u; put16(&m, h, 0xF09Cu); h += 2u;   /* 26 MOVE.W #8,$DFF09C (4) */
    put16(&m, h, 0x5279u); h += 2u; put16(&m, h, 0x0000u); h += 2u; put16(&m, h, 0x0400u); h += 2u;   /* 2E ADDQ.W #1,$400  (5)   */
    put16(&m, h, 0x4E73u); h += 2u;                                                                    /* 34 RTE                   */
    CHECK(h == HANDLER + 0x36u, "the handler assembled to 54 bytes, so BNE.S skip (+$10) lands on the spin and H_CLEAR_PC is the clear");
    put16(&m, COUNTER, 0u);

    arm_tb(&m, &SIDE_A, 2u);                                      /* event 1: a short one-shot */
    start = m.timing.cck;
    while (m.timing.cck < start + RUN_CCK) {
        uint16_t before = get16(&m, COUNTER);

        if (m.cpu.pc == H_CLEAR_PC && before == 0u && !reached_clear) {
            reached_clear = 1;
            race_at_clear = m.chipset.cia_a.irq_line == 1u && (m.chipset.intreq & BIT_PORTS) != 0u;
        }
        if (am_machine_step(&m) != AM_OK) { bad_step = 1; break; }
        counter = get16(&m, COUNTER);
    }
    CHECK(!bad_step, "the machine stepped 100,000 colour clocks without an error");
    CHECK(reached_clear, "the first pass reached step (4), the INTREQ clear (not vacuous)");
    CHECK(race_at_clear,
          "*** BEFORE step (4) executed, /IRQ was asserted AND PORTS was set: the race happened - the one-shot underflowed "
          "while the bit was still set (the line fell while the bit was set)");
    CHECK(counter == 2u,
          "*** AFTER the run the handler was entered TWICE: the first clear was undone (the line was still low), the second pass "
          "read the ICR and its clear stuck; the unchanged sources end at 1");
    CHECK((m.chipset.intreq & BIT_PORTS) == 0u && level_of(&m) == 0u && m.chipset.cia_a.irq_line == 0u,
          "and the machine is quiescent: PORTS clear, level 0, /IRQ released - no livelock over 100,000 colour clocks");
    printf("T-CHAIN (%s): %d checks, %d failures\n", R0530_TREE, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
