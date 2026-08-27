#include "aminds/am_chipset.h"
/* R0406: the tick now READS the clock, so this TU needs the type the
 * header only forward-declares. The HEADER still does not include
 * am_timing.h - ADR-0015 Alternative E3's structural discipline is
 * about the header's dependency edge, not this one. */
#include "aminds/am_timing.h"
#include <stddef.h>
#include <string.h>

/*
 * R0395 - THE FIXED DMA SLOT GRID, and the resolution of finding F-13.
 *
 * F-13 recorded that the AHRM labels the two parity classes
 * OPPOSITELY in two places: Chapter 6 says "The 68000 uses only the
 * even-numbered memory access cycles" (F-6), while Chapter 2's Copper
 * section names the other parity class for the fixed channels. The
 * structural fact - fixed channels on one parity class, CPU / Copper /
 * blitter competing for the other - is consistent everywhere; only the
 * labels disagree, and F-13 asked that it be resolved against the
 * primary source rather than by inheriting whichever label a record
 * happened to use.
 *
 * RESOLVED IN FAVOUR OF FIGURE 6-9 AND CHAPTER 6, which agree with
 * each other: the fixed channels sit on ODD positions and the 68000
 * takes the EVEN ones. Two primary statements agree, one disagrees.
 * That is a majority of the sources, not a preference, and it is also
 * the reading under which the AHRM's own explanation works - the CPU
 * "appears to have the memory all of the time" precisely because no
 * fixed channel ever lands on a cycle it could have used. The test
 * suite asserts that property directly, so the choice is checkable
 * rather than merely stated.
 *
 * Chapter 2's labelling is recorded as the outlier. If the Copper
 * Release finds hardware evidence for the opposite convention, this
 * table and that test flip together and nothing else has to move.
 *
 * WHAT THE PARITY RULE DETERMINES, AND WHAT IT DOES NOT. Figure 6-9
 * gives each region's slot COUNT but its resolution does not show
 * every individual index (that is hypothesis H-5). Combining the count
 * with the parity rule settles three regions outright:
 *
 *   refresh  four slots in $00-$07 -> the four odd positions exactly.
 *            H-5 is answered by arithmetic, not by reading the figure
 *            again: four slots, four odd positions, no freedom left.
 *   audio    four slots in $10-$17 -> the four odd positions exactly.
 *   sprite   sixteen slots in $18-$37 -> the sixteen odd positions.
 *
 * and leaves ONE genuinely open:
 *
 *   disk     THREE slots among FOUR odd positions in $08-$0F. Parity
 *            does not say which one is unused. CONVENTION H-M8: the
 *            three lowest odd positions, $09/$0B/$0D, leaving $0F
 *            free. Adopted so behaviour is deterministic and testable,
 *            NOT claimed as read from the figure. Trigger: a legible
 *            reading of Figure 6-9 at that region, or the Custom
 *            Chipset release that implements disk DMA.
 *
 * The honest shape of this is worth keeping: three regions fell out of
 * the sources, one did not, and the one that did not is labelled a
 * convention rather than quietly rounded into the pattern.
 */
am_status_t am_chipset_slot_class(uint16_t cck, am_slot_class_t *out_class)
{
    if (out_class == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    /* Every fixed channel sits on an odd position; an even one is never
     * claimed by the fixed grid. This single line is the parity rule. */
    if ((cck & 1u) == 0u) {
        *out_class = AM_SLOT_CLASS_FREE;
        return AM_OK;
    }

    if (cck <= 0x07u) {
        *out_class = AM_SLOT_CLASS_REFRESH;   /* $01 $03 $05 $07 */
    } else if (cck <= 0x0Fu) {
        /* CONVENTION H-M8: three of the four odd positions. */
        *out_class = (cck <= 0x0Du) ? AM_SLOT_CLASS_DISK : AM_SLOT_CLASS_FREE;
    } else if (cck <= 0x17u) {
        *out_class = AM_SLOT_CLASS_AUDIO;     /* $11 $13 $15 $17, channels 0-3 */
    } else if (cck <= 0x37u) {
        *out_class = AM_SLOT_CLASS_SPRITE;    /* sixteen slots, sprites 0-7 */
    } else {
        /* $38 and beyond: nothing is FIXED here. Conditional bitplane
         * DMA lives in this range and is Agnus's, not this table's. */
        *out_class = AM_SLOT_CLASS_FREE;
    }
    return AM_OK;
}

am_status_t am_chipset_slot_is_cpu_eligible(uint16_t cck, int *out_eligible)
{
    if (out_eligible == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /* AHRM Ch. 6 / finding F-6, one definition shared by everyone who
     * needs it, so nobody re-spells the parity test locally. */
    *out_eligible = AM_SLOT_CPU_ELIGIBLE(cck) ? 1 : 0;
    return AM_OK;
}

/*
 * R0407 - THE PAULA LEVEL, AND THE ONE PLACE IT IS COMPUTED
 * (ADR-0023 Decision 3).
 *
 * F-II5's bit -> level map, transcribed from node0036's own table. This
 * is DATA, and it is the whole of what the sources state:
 *
 *   level 1  bit  0 TBE     bit  1 DSKBLK  bit  2 SOFT
 *   level 2  bit  3 PORTS
 *   level 3  bit  4 COPER   bit  5 VERTB   bit  6 BLIT
 *   level 4  bits 7-10 AUD0-AUD3
 *   level 5  bit 11 RBF     bit 12 DSKSYN
 *   level 6  bit 13 EXTER
 *
 * Twelve of the fourteen have no source wired to them yet and are
 * reachable only by a software INTREQ write - deliberately (ADR-0023
 * D7: "sources not yet wired stay unwired"). They are in the table
 * because the table is the source's, not because this Release drives
 * them.
 */
static const uint8_t k_intreq_bit_level[14] = {
    1u, 1u, 1u,
    2u,
    3u, 3u, 3u,
    4u, 4u, 4u, 4u,
    5u, 5u,
    6u
};

/*
 * THE DERIVATION ITSELF, an INFERENCE and labelled as one (ADR-0023 D3
 * corrects revision 1, which wrongly called it a transcription). What
 * the sources state directly is the gate: rkm_030A's handler reads "the
 * 4703 INTENAR and INTREQR registers values AND'ed together", and F-II3
 * gives INTEN the power to disable "all interrupts". What is INFERRED is
 * that the answer is the HIGHEST pending level, from two statements
 * neither of which says "highest" in so many words: rkm_0303 describes
 * Paula "placing the priority level of the request" on three lines that
 * can only encode ONE level at a time, and rkm_0304 says interrupts "may
 * nest only in the direction of higher priority" - which requires the
 * lower request to stay latched and present afterwards, exactly what
 * F-II1's "not automatically reset" provides.
 *
 * The scan is an explicit maximum over the set bits rather than "the
 * level of the highest set bit". The table above happens to be
 * monotonic, so the two agree today - but relying on that would make
 * the code's correctness depend on a property of the DATA that nothing
 * states or checks, which is the shape Manifest Sec 7.2 exists to
 * prevent. Fourteen iterations at most, on a path that runs once per
 * colour clock only when something changed.
 *
 * EAGER, NEVER LAZY (Alternative B, rejected narrowly): the two callers
 * below are the only ones, and both run at a deterministic point. A
 * level derived inside am_chipset_ipl would make this field a cache and
 * would silently break what machine_state_equal's memcmp MEANS.
 */
static void derive_ipl(am_chipset_t *chipset)
{
    uint16_t pending;
    uint8_t level = 0u;
    unsigned bit;

    if ((chipset->intena & AM_CHIPSET_INT_INTEN) == 0u) {
        /* F-II3: the master enable off means no level at all, whatever
         * is latched underneath. Nothing is cleared - INTEN gates. */
        chipset->ipl = 0u;
        return;
    }
    pending = (uint16_t)(chipset->intreq & chipset->intena & AM_CHIPSET_INTREQ_MASK);
    for (bit = 0u; bit < 14u; bit++) {
        if ((pending & (uint16_t)(1u << bit)) != 0u
                && k_intreq_bit_level[bit] > level) {
            level = k_intreq_bit_level[bit];
        }
    }
    chipset->ipl = level;
}

am_status_t am_chipset_init(am_chipset_t *chipset)
{
    am_status_t status;

    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memset(chipset, 0, sizeof(*chipset));
    /*
     * R0406 (ADR-0022 D2): the chipset owns the two 8520 instances, so
     * it constructs them. The whole-struct memset above is what keeps
     * am_chipset_t's own PADDING zero, which is what makes the five
     * test files' cross-instance memcmp a legitimate determinism check;
     * am_cia_init memsets each instance for the same reason. (R0406
     * wrote "four" and its own new suite was the fifth; corrected in
     * place by R0407, which needs the same memcmp to cover Paula's two
     * registers and the two prev-line scalars.)
     *
     * R0407's four new fields - intena, intreq, irq_prev_a, irq_prev_b -
     * take their initial zero from that same memset and need no line of
     * their own here. am_chipset_reset zeroes them EXPLICITLY, because
     * it may not memset the whole struct: `initialized` has to survive
     * a reset.
     */
    status = am_cia_init(&chipset->cia_a);
    if (status != AM_OK) {
        return status;
    }
    status = am_cia_init(&chipset->cia_b);
    if (status != AM_OK) {
        return status;
    }
    chipset->initialized = 1;
    return AM_OK;
}

am_status_t am_chipset_reset(am_chipset_t *chipset)
{
    am_status_t status;

    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0353: a reset chipset presents nothing. Zeroed explicitly rather
     * than by a memset of the whole struct, because `initialized` must
     * survive reset - the same shape am_bus_reset uses for its own
     * bookkeeping.
     */
    chipset->ipl = 0u;
    /*
     * R0407 (ADR-0023 Decision 6): and so does the rest of the backbone.
     * "The 68000 RESET instruction works much like external reset or
     * power on" (node0171) - the same sentence that governs the CIA
     * clause below governs this one, so external reset resets the WHOLE
     * chipset and a post-RESET machine cannot hold INTENA=$C000 with a
     * latched request any more than a powered-on one can. The edge
     * detector's memory zeroes with them, so the first CIA assertion
     * after a reset is a genuine falling edge.
     *
     * am_bus_t.external_ipl deliberately does NOT reset here: it is the
     * expansion connector's, not the chipset's (Decision 4). It resets
     * with am_bus_reset, which is a different question with a different
     * answer, and this comment exists so the omission reads as a
     * decision rather than an oversight.
     */
    chipset->intena = 0u;
    chipset->intreq = 0u;
    chipset->irq_prev_a = 0u;
    chipset->irq_prev_b = 0u;
    /*
     * R0406: and both CIAs go to node0153's documented RES state -
     * "the port pins are set as inputs and port registers to zero ...
     * the timer control registers are set to zero and the timer latches
     * to all ones". ORDERING, written down because it was an
     * undocumented dependency (ADR-0022 D6): am_machine_reset resets the
     * chipset BEFORE memory, and am_memory_reset asserts the overlay on
     * its own authority (ADR-0016 D4) - so the two agree at reset by
     * SOURCED construction (DDRA=0 makes port A bit 0 read its pull-up,
     * which IS overlay asserted), and every subsequent change flows one
     * way, CIA write -> derived level -> memory.
     */
    status = am_cia_reset(&chipset->cia_a);
    if (status != AM_OK) {
        return status;
    }
    return am_cia_reset(&chipset->cia_b);
}

am_status_t am_chipset_ipl(const am_chipset_t *chipset, uint8_t *out_level)
{
    if (chipset == NULL || out_level == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    *out_level = chipset->ipl;
    return AM_OK;
}

am_status_t am_chipset_custom_read(const am_chipset_t *chipset, uint8_t reg,
                                   uint16_t *out_value)
{
    if (chipset == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * The stored value, whole. Bit 15 is already 0 in both registers
     * because the SET/CLR bit is protocol and never reaches storage -
     * convention CC-8 satisfied by the write's own mask rather than by a
     * second mask here, which keeps ONE place responsible for what a
     * register can hold.
     *
     * A select this direction does not own is the CALLER's routing
     * defect and is rejected, never masked or coerced into the nearest
     * legal one - am_cia_read's contract for a register select above 15,
     * applied to direction. The memory decode resolves a direction
     * mismatch to the window's placeholder and never calls with one.
     */
    switch (reg) {
    case AM_CHIPSET_CUSTOM_INTENAR:
        *out_value = chipset->intena;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_INTREQR:
        *out_value = chipset->intreq;
        return AM_OK;
    default:
        return AM_ERROR_INVALID_ARGUMENT;
    }
}

am_status_t am_chipset_custom_write(am_chipset_t *chipset, uint8_t reg, uint16_t value)
{
    uint16_t *target;
    uint16_t mask;

    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    switch (reg) {
    case AM_CHIPSET_CUSTOM_INTENA:
        target = &chipset->intena;
        mask = AM_CHIPSET_INTENA_MASK;
        break;
    case AM_CHIPSET_CUSTOM_INTREQ:
        target = &chipset->intreq;
        mask = AM_CHIPSET_INTREQ_MASK;
        break;
    default:
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * F-II2, transcribed: "if bit 15 is a 1, then the bits that are 1
     * are set; if bit 15 is a 0, then the bits that are 1 are cleared" -
     * and the 0-bits are untouched either way, which is what lets two
     * unrelated pieces of software share one register.
     *
     * The stored width is applied on the SET path only, because that is
     * the only path that can introduce a bit; clearing a bit the
     * register cannot hold is a no-op by arithmetic.
     */
    if ((value & AM_CHIPSET_INT_SETCLR) != 0u) {
        *target = (uint16_t)(*target | (uint16_t)(value & mask));
    } else {
        *target = (uint16_t)(*target & (uint16_t)~value);
    }
    /* Decision 3's second deterministic derivation point. */
    derive_ipl(chipset);
    return AM_OK;
}

am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing)
{
    if (chipset == NULL || timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0406 (ADR-0022 D4) - the parameter R0352 parked, consumed. Every
     * CIA clock derives from Master Machine Time; no new clock exists
     * (ADR-0013's authority). See am_chipset.h for the three streams and
     * their sources; what follows is the arithmetic and nothing else.
     *
     * THE STATUS OF EVERY CALL BELOW IS DISCARDED DELIBERATELY, and the
     * reason is structural rather than convenient (design Sec 3's
     * infallibility rule): am_cia_e_tick and am_cia_tod_tick fail only
     * on a NULL or uninitialized instance, and both instances are
     * members of a chipset this function has already established is
     * initialized - am_chipset_init constructs them and am_cia_reset
     * re-initializes them, so no reachable path leaves one
     * uninitialized. There is nowhere for a failure to go: enter_one_cck
     * has already advanced the clock, so a refusal here would lose that
     * colour clock irrecoverably rather than report anything.
     */
    if (timing->cck % AM_TIMING_E_PERIOD_CCK == 0u) {
        /* E = CCK/5, exact (F-CC1); phase 0 at reset (CC-3). The first
         * CCK a chipset ever sees is 1 - enter_one_cck ticks the clock
         * first - so cck 0 is never observed and the first E is at 5.
         *
         * R0408 (ADR-0024 Decision 6): the literal 5 this line carried
         * is now AM_TIMING_E_PERIOD_CCK, the clock owner's own spelling
         * of its own ratio. NO BEHAVIOUR CHANGES - the constant IS 5 -
         * but the bus's ESYNC cost now derives from the same name, and
         * two spellings of one number is how the two would eventually
         * have disagreed. */
        (void)am_cia_e_tick(&chipset->cia_a);
        (void)am_cia_e_tick(&chipset->cia_b);
    }
    if (timing->hpos == 0u) {
        /* Post-tick hpos 0 IS the line wrap, and is true exactly once
         * per line. CIA-B's TOD is the HSYNC-derived one (F-CC3). */
        (void)am_cia_tod_tick(&chipset->cia_b);
        if (timing->vpos == 0u) {
            /* ...and hpos 0 on line 0 is the frame wrap: CIA-A's TOD is
             * VSync-derived (convention CC-2). */
            (void)am_cia_tod_tick(&chipset->cia_a);
        }
    }

    /*
     * R0407 (ADR-0023 Decision 5, interpretation I-4) - THE PORTS/EXTER
     * WIRING, sampled after the CIA streams above because the streams
     * are what can have changed a line during this colour clock.
     *
     * F-II4 is transition-worded: the INTREQ bit "becomes a 1 WHEN the
     * system line ... BECOMES a logic 0", so what is detected is the
     * FALLING edge - the transition from released to asserted - and not
     * the level. The board wiring is CIA-A -> INT2* -> bit 3 (PORTS,
     * level 2) and CIA-B -> INT6* -> bit 13 (EXTER, level 6).
     *
     * WHAT THIS DELIBERATELY DOES NOT DO, in both directions: a line
     * that stays asserted sets the bit once and not again (which is what
     * makes RKM node030C's warned-of loss reachable - clear INTREQ
     * before satisfying the CIA and the interrupt is gone, because the
     * line never rose and so cannot fall again), and a line RELEASING
     * clears nothing at all, because INTREQ is a latch (F-II1) whose
     * only clears are a program's INTREQ write and am_chipset_reset.
     *
     * `changed` tracks the DERIVATION INPUTS only. Updating irq_prev_*
     * changes no input, so a colour clock in which nothing but the
     * memory moved re-derives nothing - which keeps the common case,
     * every quiet CCK, at two comparisons.
     */
    {
        int changed = 0;

        if (chipset->cia_a.irq_line != 0u && chipset->irq_prev_a == 0u) {
            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS);
            changed = 1;
        }
        chipset->irq_prev_a = chipset->cia_a.irq_line;

        if (chipset->cia_b.irq_line != 0u && chipset->irq_prev_b == 0u) {
            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER);
            changed = 1;
        }
        chipset->irq_prev_b = chipset->cia_b.irq_line;

        if (changed) {
            /* Decision 3's first deterministic derivation point. */
            derive_ipl(chipset);
        }
    }
    return AM_OK;
}
