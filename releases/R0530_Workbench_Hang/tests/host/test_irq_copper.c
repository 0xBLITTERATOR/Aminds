/*
 * test_irq_copper.c - R0530 T-COP (spec specs/irq_level.md section 3.3, Gate 2 condition C2): pins the SAME-COLOUR-CLOCK form
 * of the re-assert (ADR-0023 Amendment A1, A1.D2) against the one window the model's engine order could open.
 *
 * The window: the Copper runs AFTER the PORTS/EXTER block in am_chipset_tick, and a Copper MOVE to INTREQ arrives through
 * am_chipset_custom_write_offset, where the write's own tail derives the level. If the bit were re-set only at the NEXT colour
 * clock's block, a clear written by the Copper while a CIA /IRQ line is low would present the LOWER level for one colour clock,
 * and when that colour clock is the last one settled before an instruction boundary the interrupt poll reads it: the interrupt
 * is taken one instruction late, or a lower-level interrupt wins the poll. That is an artefact of the order in which the model
 * runs its parts (Manifest 7.3), not of anything the hardware does.
 *
 * Shape (the Gate 2 reviewer's probe, A1 Context 6, made permanent): the PAL A500, INTENA := INTEN + PORTS, the CPU's interrupt
 * mask at 7 (so no handler runs: the test reads the level, it does not take the interrupt), CIA-A's ICR mask := timer B with a
 * one-shot so /IRQ is asserted and HELD LOW for the whole run (the ICR is never read), a NOP/BRA loop, and a Copper list of WAIT
 * and MOVE #$0008,INTREQ pairs spread across the line, looping through a MOVE to COPJMP1. The reviewer measured, over 40,000
 * polls, 2,264 off level 2 in the next-colour-clock form, 0 in the same-colour-clock form and 36,958 on the unchanged HEAD.
 *
 * EXPECTED, FROM A1.D2 AND NOT FROM A RUN: every one of the 40,000 polls reads level 2 - zero exceptions.
 *
 * NOT VACUOUS (asserted): /IRQ low at every counted poll; the Copper executed at least 1,000 MOVEs to INTREQ (list passes,
 * counted as the Copper's program counter returning to the list's first address, times the MOVEs per pass the test wrote).
 *
 * ONE SOURCE, BUILT TWICE (aminds_machine and the corrected aminds_reference).
 */
#include "r0530_common.h"

#define LIST_BASE     0x00002000u
#define POLLS         40000u
#define MIN_MOVES     1000u

#define COP1LCH   CUSTOM(0x080u)
#define COP1LCL   CUSTOM(0x082u)
#define COPJMP1   CUSTOM(0x088u)

static void put16(am_machine_t *m, uint32_t address, uint16_t value)
{
    (void)am_memory_storage_write16(&m->memory, address, value);
}

int main(void)
{
    static am_machine_t m;
    /* WAIT positions (HP in bits 7..1 of the first word), spread across the line so the MOVEs fall at different colour clocks */
    static const uint16_t hp[] = { 0x0011u, 0x002Bu, 0x0041u, 0x0057u, 0x006Du, 0x0083u, 0x0099u, 0x00AFu };
    const unsigned pairs = (unsigned)(sizeof(hp) / sizeof(hp[0]));
    uint32_t a = LIST_BASE;
    unsigned i;
    uint32_t polls = 0u, off_level = 0u, line_low = 0u, passes = 0u;
    uint32_t prev_cop_pc = 0xFFFFFFFFu;
    int armed = 0;
    int bad_step = 0;

    printf("R0530 T-COP on the %s\n", R0530_TREE);
    CHECK(fixture(&m, &SIDE_A), "a composed PAL A500, INTENA := INTEN + PORTS ($C008)");
    CHECK(am_memory_set_overlay(&m.memory, 0) == AM_OK, "the overlay is down");
    CHECK(((m.cpu.sr & AM_CPU_SR_IPL_MASK) >> AM_CPU_SR_IPL_SHIFT) == 7u,
          "the CPU's interrupt mask is 7 after the reset: no handler can run, the test reads the level the poll would read");

    /* the CPU: four NOPs and a BRA.S back to the start, forever */
    for (i = 0u; i < 4u; i++) { put16(&m, 0x100u + 2u * i, 0x4E71u); }
    put16(&m, 0x108u, 0x60F6u);
    /* the Copper list: WAIT hp (vertical compare masked off); MOVE #$0008,INTREQ; ... ; MOVE x,COPJMP1 */
    for (i = 0u; i < pairs; i++) {
        put16(&m, a, hp[i]);   a += 2u;
        put16(&m, a, 0x80FEu); a += 2u;                   /* BFD set, VE = 0 (no vertical compare), HE = $7F */
        put16(&m, a, 0x009Cu); a += 2u;                   /* MOVE ..., INTREQ ($09C)  */
        put16(&m, a, 0x0008u); a += 2u;                   /* ... #$0008: a SET/CLR clear of PORTS by construction */
    }
    put16(&m, a, 0x0088u); a += 2u;                       /* MOVE ..., COPJMP1: the list's own jump */
    put16(&m, a, 0x0000u);

    wr16(&m, COP1LCH, 0x0000u);
    wr16(&m, COP1LCL, (uint16_t)LIST_BASE);
    wr16(&m, COPJMP1, 0x0000u);
    wr16(&m, DMACON, (uint16_t)(DMACON_SET | DMACON_DMAEN | 0x0080u));      /* DMAEN + COPEN */
    arm_tb(&m, &SIDE_A, 2u);
    CHECK(run_until_line(&m, &SIDE_A, 400u) != 0u,
          "CIA-A's /IRQ is asserted (timer B one-shot); it is held low for the whole run because its ICR is never read");

    while (polls < POLLS) {
        uint8_t lvl;

        if (!armed && (m.chipset.intreq & BIT_PORTS) != 0u) { armed = 1; }   /* poll only once PORTS has first been set */
        if (armed) {
            lvl = level_of(&m);                                               /* exactly what am_machine_step's poll reads */
            polls++;
            if (m.chipset.cia_a.irq_line != 0u) { line_low++; }
            if (lvl != 2u) { off_level++; }
            if (m.chipset.cop_pc == LIST_BASE && prev_cop_pc != LIST_BASE) { passes++; }
            prev_cop_pc = m.chipset.cop_pc;
        }
        if (am_machine_step(&m) != AM_OK) { bad_step = 1; break; }
    }
    CHECK(!bad_step && polls == POLLS, "40,000 boundary polls were taken");
    CHECK(line_low == polls, "/IRQ was low at EVERY counted poll (the situation a clear is written into)");
    CHECK(passes * pairs >= MIN_MOVES,
          "the Copper executed at least 1,000 MOVEs to INTREQ (list passes x the MOVEs per pass, each a $0008 PORTS clear)");
    printf("  (measured, not a criterion: %u list passes, %u MOVEs, %u polls off level 2)\n",
           (unsigned)passes, (unsigned)(passes * pairs), (unsigned)off_level);
    CHECK(off_level == 0u,
          "*** EVERY ONE of the 40,000 polls reads level 2 - zero exceptions (A1.D2: the clear is undone in the same colour "
          "clock, so the level never dips; the next-colour-clock form gave 2,264 off-level polls)");
    printf("T-COP (%s): %d checks, %d failures\n", R0530_TREE, g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
