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
     * am_chipset_t's own PADDING zero, which is what makes the EIGHT
     * test files' cross-instance memcmp a legitimate determinism check;
     * am_cia_init memsets each instance for the same reason. (R0406
     * wrote "four" and its own new suite was the fifth; R0407 corrected
     * it to five in place; R0408's and R0409's own suites are the
     * seventh and eighth, and R0409 needs the same memcmp to cover
     * Agnus's `dmacon`. A count in a comment goes stale every time a
     * suite is added - it is corrected here rather than left wrong,
     * which is the R0406/R0407 precedent for exactly this line.)
     *
     * R0407's four new fields - intena, intreq, irq_prev_a, irq_prev_b -
     * take their initial zero from that same memset and need no line of
     * their own here, and R0409's `dmacon` is the fifth on exactly those
     * terms. am_chipset_reset zeroes them EXPLICITLY, because it may not
     * memset the whole struct: `initialized` has to survive a reset.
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
     * R0409 (ADR-0025 Decision 3), under the same node0171 sentence: the
     * DMA control register resets with the rest of the chipset. The
     * VALUE is convention CC-13 over a genuine silence - node0171
     * sources THAT the reset happens, nothing in the cache states
     * DMACON's power-on contents - and 0 is the deterministic choice,
     * numbered rather than described as a "safe posture". Written
     * explicitly here for the reason the block above gives: reset may
     * not memset the struct, because `initialized` has to survive it.
     */
    chipset->dmacon = 0u;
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
    case AM_CHIPSET_CUSTOM_DMACONR:
        /*
         * R0409 (ADR-0025 Decision 3). ADR-0025 writes this composition
         * as `dmacon | 0`, and the stored value IS that composition:
         * every bit the OR would contribute is zero, and each of them
         * for its own stated reason rather than by accident.
         *
         *   bit 15       the SET/CLR bit is protocol and never reaches
         *                storage - convention CC-8's precedent, the same
         *                one INTENAR's read above relies on.
         *   bit 14 BBUSY interpretation I-7, SOURCED: the flag "is set
         *                when a blit is in progress" (F-AG17, node0123),
         *                and no blitter exists to start one.
         *   bit 13 BZERO I-7's other half: the flag "is only valid after
         *                the blitter has completed its operation"
         *                (F-AG18, node0126). 0 is the deterministic
         *                rendering of a read the source itself calls
         *                invalid; the blitter release re-derives both.
         *   bits 12-11   unassigned in F-AG5's Table 7-6.
         *
         * All four fall out of AM_CHIPSET_DMACON_MASK, applied on the
         * write path - ONE place responsible for what the register can
         * hold, exactly as I-3's masks are.
         */
        *out_value = chipset->dmacon;
        return AM_OK;
    default:
        /*
         * Including the two BEAM selects (R0409): VPOSR and VHPOSR are
         * not this function's registers, they are am_chipset_beam_read's,
         * and answering them here without a clock would mean inventing
         * one. Rejected, never coerced.
         */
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
    case AM_CHIPSET_CUSTOM_DMACON:
        /*
         * R0409 (ADR-0025 Decision 3) - and the SET/CLR transcription
         * below is REUSED, not copied. node0166 defines one protocol for
         * both register families in one sentence: "interrupt registers,
         * as well as the DMA control register". A second spelling of
         * F-II2 for Agnus would be two places to get one source right.
         */
        target = &chipset->dmacon;
        mask = AM_CHIPSET_DMACON_MASK;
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
    /*
     * ADR-0023 Decision 3's second deterministic derivation point.
     *
     * R0409: a DMACON write reaches it too, and that is a NEW CALLER
     * rather than a new point - which is precisely why the DMA register
     * was added to this function instead of getting one of its own. The
     * derivation reads intreq/intena and nothing else, so for DMACON it
     * recomputes the same level it already held: idempotent, harmless,
     * and stated in am_chipset.h so it is not a surprise found by
     * reading the code.
     */
    derive_ipl(chipset);
    return AM_OK;
}

/*
 * R0409 - THE BEAM READ (ADR-0025 Decision 2). The composition and
 * nothing else: this function stores no state, caches no counter and
 * advances no clock.
 *
 * Two constants live here, and both are labelled where they are used
 * because each is REVERSIBLE IN ONE LITERAL if the sources move.
 */

/*
 * INTERPRETATION I-6: LOF reads a constant 0.
 *
 * CONSTANCY is sourced. LOF is LACE's "auto toggle control bit"
 * (F-AG7); LACE lives in BPLCON0, which is "reset on power up" (F-AG13)
 * and does not exist in this model at all. No interlace, no toggling.
 *
 * The VALUE is the cache's own polarity statement applied to the model's
 * fixed frame: "0=short frame" (F-AG10, node018A), corroborated by
 * Commodore's own example code - "If LOF = 0, this is a short frame"
 * (F-AG19, node02CD) - and the 312-line PAL frame IS the short field
 * ("in PAL, 312, then 313 lines" - F-AG12; 262 likewise for NTSC).
 *
 * THE INTERPRETIVE STEP, NAMED: node004D scopes long/short FIELDS to
 * "(interlace only)", so mapping a non-interlaced fixed frame onto the
 * short-field polarity is itself the interpretation. Two things shrink
 * the residual to nearly nothing: LOF's own name is "long frame", and a
 * 312-line machine reading LOF = 1 would be asserting a 313th line it
 * does not have; and am_timing.h has classified 313/263 as the LONG
 * fields since R0325, so this agrees with the repository's own header
 * rather than contradicting it. Discharge: BPLCON0/LACE at the
 * bitplane-DMA release, or contrary hardware evidence - either flips
 * this one literal and nothing else.
 */
#define AM_CHIPSET_VPOSR_LOF  0u

/*
 * INTERPRETATION I-8: bits 14-8 are the Agnus CHIP-ID field, and its
 * value is documented PER VIDEO STANDARD (F-AG16, node00A2): "8361
 * (regular NTSC) or 8370 (fat NTSC) = 10 for NTSC Agnus; 8367 (regular
 * PAL) or 8371 (fat PAL) = 00 for PAL Agnus". The hex reading of that
 * {00,10,20,30} value set is stated as a READING in the research record,
 * not as bare transcription.
 *
 * DERIVED PER READ from the clock's own `standard`, deliberately: there
 * is no chipset state to seed, nothing to reset, and no second place for
 * the machine profile to be recorded (Manifest Sec 15.6 - one owner).
 * The disclosed consequence, per Sec 16.3: the beam attach carries the
 * video STANDARD as well as the counters - a chip-identity datum
 * travelling on a clock's arrow - and it is read-only and const.
 *
 * The 8368/8372 hi-res ("fat-hr") Agnus values 20/30 are NOT modelled:
 * the reference machine is an A500 with the two profiles am_machine.h
 * ships, and inventing a third would be a configuration nobody asked
 * for (Manifest Sec 6.5).
 */
#define AM_CHIPSET_VPOSR_CHIP_ID_PAL   0x00u
#define AM_CHIPSET_VPOSR_CHIP_ID_NTSC  0x10u

am_status_t am_chipset_beam_read(const am_chipset_t *chipset,
                                 const struct am_timing *timing,
                                 uint8_t reg, uint16_t *out_value)
{
    uint16_t chip_id;

    if (chipset == NULL || timing == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        /*
         * The whole of what `chipset` does this Release, and the header
         * says so rather than leaving the argument looking unused: a
         * forward provision for BPLCON0 and the light-pen latch, which
         * freezes VPOSR when LPEN is set (F-AG10) and is deferred with
         * its trigger named.
         */
        return AM_ERROR_NOT_INITIALIZED;
    }

    switch (reg) {
    case AM_CHIPSET_CUSTOM_VHPOSR:
        /*
         * F-AG7: bits 15-8 are V7-V0, bits 7-0 are H8-H1. H8-H1 IS the
         * colour-clock index - "horizontal resolution is 1/160th of the
         * screen width" (280 ns = one CCK, triple-sourced with F-AG10's
         * "2 low resolution pixels"), and there is no H0 bit in the
         * register. timing.hpos counts exactly that, so the NTSC long
         * line's slot 227 encodes here with no special case: eight bits
         * carry 0..255 and F-AG11's own range is "0-$E3".
         */
        *out_value = (uint16_t)(((uint16_t)(timing->vpos & 0x00FFu) << 8)
                                | (uint16_t)(timing->hpos & 0x00FFu));
        return AM_OK;
    case AM_CHIPSET_CUSTOM_VPOSR:
        /*
         * F-AG7 / F-AG16, composed: LOF(15) : chip ID(14-8) : 0(7-1) :
         * V8(0). Bit 0 is the line counter's ninth bit, which "allows
         * PAL line counts (313) to appear in PAL versions of the Amiga"
         * - the literal 313 being unreachable in a 312-line model, one
         * line, stated.
         *
         * BITS 7-1 READ 0 - A CONVENTION over an unstated hardware
         * behaviour, not a derivation. LOL (bit 7) and v10/v9 (bits 2-1)
         * are ECS-only fields - node00AD's ECS register map marks VPOSR
         * "chg", changed BY ECS - but node00A2 itself documents that OCS
         * hardware lacking a feature can return BUS RESIDUE, "whatever
         * value is left over on the bus from the last cycle". This model
         * has no residue mechanism and Reproducibility (Sec 7.3) demands
         * a fixed value, so it is 0, and that choice is numbered into
         * I-8's residual rather than presented as a reading.
         *
         * The two `standard` values are the whole of am_timing's
         * enumeration and am_timing_init rejects anything else, so PAL
         * here is the OTHER ENUMERATOR and not a silent default.
         */
        chip_id = (timing->standard == AM_TIMING_STANDARD_NTSC)
                      ? (uint16_t)AM_CHIPSET_VPOSR_CHIP_ID_NTSC
                      : (uint16_t)AM_CHIPSET_VPOSR_CHIP_ID_PAL;
        *out_value = (uint16_t)(((uint16_t)AM_CHIPSET_VPOSR_LOF << 15)
                                | (uint16_t)(chip_id << 8)
                                | (uint16_t)((timing->vpos >> 8) & 0x0001u));
        return AM_OK;
    default:
        /* A select this entry point does not own - including all four of
         * R0407's - is a caller routing defect, rejected exactly as
         * am_chipset_custom_read rejects a beam select. */
        return AM_ERROR_INVALID_ARGUMENT;
    }
}

am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing)
{
    /*
     * R0409 (ADR-0025 Decision 5): `changed` is declared HERE, at
     * function scope, where R0407 declared it inside the /IRQ-edge block
     * below. That block is no longer the only thing that can require a
     * re-derivation - the frame wrap sets VERTB - and ADR-0023 Decision
     * 3's statement that there are exactly TWO derivation points is only
     * true if both inputs feed ONE flag and ONE call. This is the
     * "small real restructuring" the design named; nothing else about
     * the block moved.
     */
    int changed = 0;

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
            /*
             * R0409 (ADR-0025 Decision 5) - VERTB, THE FIRST
             * CUSTOM-CHIP HARDWARE INTERRUPT SOURCE. The event is this
             * same observation: "Bit 5, VERTB, causes an interrupt at
             * line 0 (start of vertical blank) of the video display
             * frame" (F-AG8, node0169), and "at line 0" is the frame
             * wrap's own definition, so the latch instant is
             * event-accurate rather than conventional.
             *
             * IT LATCHES REGARDLESS OF INTENA, which is the R0407 model
             * unchanged: INTENA gates PRESENTATION, never latching, and
             * INTREQ is a latch whose only clears are a program's own
             * INTREQ write and am_chipset_reset (F-II1).
             *
             * AND REGARDLESS OF DMACON - a DERIVATION, stated because it
             * is one: Table 7-6 enumerates what DMAEN enables ("the
             * channels at bits 8-0", F-AG5) and the beam counter is not
             * among them, so the wrap fires whatever the DMA control
             * register holds. Nothing here reads chipset->dmacon, and
             * that absence is the decision.
             *
             * SEC 24.3, THE FIRST-FRAME GAP, INHERITED AND DISCLOSED:
             * the machine's reset ends at CCK 20, so the chipset never
             * observes CCK 0 and no VERTB latches in the first frame.
             * The first fires at the first TRUE wrap.
             */
            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_VERTB);
            changed = 1;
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
     *
     * R0409: the flag is the FUNCTION's now, not this block's, so the
     * frame wrap's VERTB set and these two edges reach ONE derive_ipl
     * call between them - one derivation per colour clock, whichever
     * combination of the three fired.
     */
    {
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
            /* ADR-0023 Decision 3's first deterministic derivation
             * point - still exactly one call, now with three possible
             * inputs behind it (ADR-0025 D5). */
            derive_ipl(chipset);
        }
    }
    return AM_OK;
}
