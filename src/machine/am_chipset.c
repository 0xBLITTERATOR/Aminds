#include "aminds/am_chipset.h"
/* R0406: the tick now READS the clock, so this TU needs the type the
 * header only forward-declares. The HEADER still does not include
 * am_timing.h - ADR-0015 Alternative E3's structural discipline is
 * about the header's dependency edge, not this one. */
#include "aminds/am_timing.h"
/* R0410 (ADR-0026 D4): and the storage view the fetch engine reads
 * through. The same shape, and the same boundary: the HEADER still
 * declares `struct am_memory` and nothing more, so ADR-0015 Alternative
 * E3's type-level acyclicity is untouched - this include is the .c
 * file's own edge, exactly as am_timing.h's is. */
#include "aminds/am_memory.h"
#include <stddef.h>
#include <string.h>
/* Research instrument, OFF by default: the AM_ENGINE_PROF_* pairs around
 * each engine call in am_chipset_tick expand to nothing unless
 * AM_ENGINE_PROFILE is defined (the build-rpi4-pmu research build only),
 * leaving this translation unit byte-identical. See that header. */
#include "aminds/am_engine_profile.h"

#include "aminds/am_denise.h"

/*
 * R0518 (ADR-0066 D1): the bus-owned record this chipset appends to. The
 * phase is by position - ENGINE inside am_chipset_tick before Denise's former
 * slot (the Copper, sprite DMA, the landing), CPU outside it (the 68000, a
 * harness, the bench). A full record is a status error the step reports,
 * never a dropped entry (R-DN1). No record attached (a bare chipset in a
 * harness): nothing is recorded.
 */
static void den_record(am_chipset_t *chipset, uint8_t reg, uint16_t value, const uint16_t *words6)
{
    if (chipset->den_rec != NULL) {
        am_status_t st = am_den_record_append(chipset->den_rec, chipset->den_hpos,
                                              chipset->den_tick_phase ? AM_DEN_PHASE_ENGINE : AM_DEN_PHASE_CPU,
                                              AM_DEN_KIND_REG, reg, value, words6);
        if (st != AM_OK) chipset->den_record_overflow = 1u;
    }
}

static void den_record_landing(am_chipset_t *chipset)
{
    if (chipset->den_rec != NULL) {
        am_status_t st = am_den_record_append(chipset->den_rec, chipset->den_hpos, AM_DEN_PHASE_ENGINE,
                                              AM_DEN_KIND_LANDING, 0u, 0u, chipset->bpl_dat);
        if (st != AM_OK) chipset->den_record_overflow = 1u;
    }
}

/*
 * R0443 (ADR-0051): the collision LUT is rebuilt eagerly whenever clxcon
 * changes. Forward-declared here because both writers - reset and the CLXCON
 * register write - call it, and both precede its definition (which sits with
 * den_collide). See den_collide_rebuild's definition for the arithmetic.
 */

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
 * takes the EVEN ones (with ONE exception since R0496: the odd slot a
 * nasty-off blitter released, ADR-0036 A2 / C-BL22). Two primary statements agree, one disagrees.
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
 * R0414 (ADR-0030) CORRECTED THIS BLOCK's original reasoning: the
 * count-plus-parity arithmetic settled the COUNTS (4/3/4/16, all
 * odd) and was silent on the ANCHORS, which R0395 took from
 * axis-label proximity - the figure itself had never been opened
 * (it exists only as an image). Read at R0414: the regions sit at
 * $01-$05 / $07-$0B / $0D-$13 / $15-$33, the channel and sprite
 * numbers are PRINTED under the cells, and the H-M8 convention's
 * question (which odd position of $08-$0F is unused) was mooted -
 * disk is not inside $08-$0F. The honest shape survives inverted:
 * what was labelled a convention dissolved, and what was labelled
 * checked had never been read - the lesson is in the Gate 0
 * Research Protocol's Family A, fifth founding case.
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

    /*
     * R0414 (ADR-0030): the anchors below are FIGURE 6-9 AS READ -
     * node02D4 decoded and measured (the evidence crops and the
     * calibration argument live in R0414's docs/evidence/), region
     * delimiters at CCK -1/7/13/21/52, channel numbers 0-3 printed
     * under the audio cells, sprite pairs 0-7 printed under the
     * sprite cells. R0395's original anchors ($09-$0D disk,
     * $11-$17 audio, $19-$37 sprite) came from axis-label proximity
     * with the figure never opened - the completeness family's
     * fifth occurrence - and are corrected here. H-M8 is RETIRED
     * (disk's three positions are legible: $07/$09/$0B - not a
     * choice among $08-$0F's odd positions at all).
     *
     * CC-24: the figure draws FOUR refresh cells, the fourth at
     * CCK -1, disclaimed by its own "adjusted chart" footnote;
     * node0042 states "four refresh time slots" in text (the
     * strobes ride them). The model names THREE and discloses the
     * fourth as unplaced ($35/$37 positively excluded: the figure's
     * own wide-display fetch block covers $34-$37 as bitplane DMA).
     * Trigger: modelling the Agnus strobe registers.
     */
    if (cck <= 0x05u) {
        *out_class = AM_SLOT_CLASS_REFRESH;   /* $01 $03 $05 (CC-24: the 4th at -1, unplaced) */
    } else if (cck <= 0x0Bu) {
        *out_class = AM_SLOT_CLASS_DISK;      /* $07 $09 $0B - legible in the figure */
    } else if (cck <= 0x13u) {
        *out_class = AM_SLOT_CLASS_AUDIO;     /* $0D $0F $11 $13, channels 0-3 - the printed numbers */
    } else if (cck <= 0x33u) {
        *out_class = AM_SLOT_CLASS_SPRITE;    /* $15-$33, sprite n at $15+4n/$17+4n - the printed pairs */
    } else {
        /* $35/$37: the first FREE odd positions - nobody's until the
         * blitter (the SPRITE arrow ends at $34; inference, labeled).
         * $38 and beyond: nothing is FIXED here. Conditional bitplane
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
 *
 * R0563 (ADR-0023 Amendment A2): the derivation as a function of two
 * values, so that am_chipset_ipl_at applies THE SAME derivation to the
 * values a sample sees. In the Frozen Reference derive_ipl is a one-line
 * wrapper over it; in the new machine derive_ipl carries the same text
 * written out (addendum D-A3.8), held equal by check_ipl_text.sh.
 */
static uint8_t ipl_level_of(uint16_t intreq, uint16_t intena)
{
    uint16_t pending;
    uint8_t level = 0u;
    unsigned bit;

    if ((intena & AM_CHIPSET_INT_INTEN) == 0u) {
        /* F-II3: the master enable off means no level at all, whatever
         * is latched underneath. Nothing is cleared - INTEN gates. */
        return 0u;
    }
    pending = (uint16_t)(intreq & intena & AM_CHIPSET_INTREQ_MASK);
    for (bit = 0u; bit < 14u; bit++) {
        if ((pending & (uint16_t)(1u << bit)) != 0u
                && k_intreq_bit_level[bit] > level) {
            level = k_intreq_bit_level[bit];
        }
    }
    return level;
}

/*
 * ADR-0023 A3, addendum D-A3.8 (RATIFIED by Francesco 2026-11-21, "a:
 * ratifico (Recommended)"): derive_ipl keeps main's (pre-A2) text,
 * statement for statement, instead of A2's one-line wrapper over
 * ipl_level_of: the same function of the same two fields, written twice ON
 * PURPOSE. The reason is not behaviour. The board compiler (GCC 15.2.1,
 * -O3, LTO) lays out the inlined per-colour-clock function
 * (enter_one_cck.part.0) differently when derive_ipl is the wrapper, and on
 * Spooky Town that layout broke rule L (t = 10: -39,498 us with the
 * wrapper, -2,545 us with this text; R0563 docs/gate3_a3/). WHY that layout
 * costs time on the Cortex-A72 is NOT established; the reading is one board
 * boot. check_ipl_text.sh holds this text equal to ipl_level_of's;
 * check_cck_structure.sh says when the layout stops holding. The Frozen
 * Reference keeps the wrapper (D-A3.7).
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

/*
 * R0563 (ADR-0023 Amendment A2, D-A2.1 and D-A2.4) - A REGISTER WRITE
 * OPENS OR MERGES THE WINDOW. Called at the three note sites only (the
 * INTREQ and INTENA SET/CLR tail, after R0530's PORTS/EXTER re-assert, and
 * the direct-mode AUDxDAT entry), with INTREQ and INTENA as they were
 * before the write; the chipset's own fields hold them after it. A write
 * that changed no level bit notes nothing. Every chipset EVENT that sets an
 * INTREQ bit (DSKSYNC, DSKBLK, TBE, RBF, BLIT, aud_ir, VERTB, PORTS/EXTER in
 * the tick) is NOT a register write and keeps today's timing (D-A2.3).
 *
 * MERGE, RETIRED ONLY BY A POLL (his R3 a; G2 C-1): a write that finds a
 * window a poll has not yet passed merges into it - a bit already in the
 * window keeps its older value - and the window restarts at this write's
 * CCK + L. A window is never dropped by the clock: a sample older than its
 * end may still be taken. The retire here is redundant with
 * am_chipset_ipl_polled's and harmless.
 *
 * AMENDMENT A3 (R0563, RATIFIED by Francesco 2026-11-21; D-A3.2, D-A3.3):
 * the two lines that differ from the Frozen Reference's text, and nothing
 * else (check_ipl_text.sh (1) holds it):
 *   - the merge test is `ipl_hold_until == 0u` ("no window open"), where A2
 *     tests `ipl_hold_until <= ipl_poll_cck` ("a poll has passed its end");
 *     the two are the same windows by I1 (a non-zero end is always later
 *     than the last poll: the retire zeroes it otherwise, and a note sets it
 *     at least L past the poll that preceded it);
 *   - t_w is read where the write happens, from the attached Master Machine
 *     Time (ipl_clock_src->cck), where A2 reads its per-tick copy ipl_clock;
 *     equal wherever a register write can occur (N-3: enter_one_cck ticks
 *     the clock before the chipset, so the copy always equalled the clock).
 *     A standalone chipset (no clock attached) stamps 0: no poll reads it.
 */
static void ipl_note_write(am_chipset_t *chipset, uint16_t intreq_before, uint16_t intena_before)
{
    uint16_t dreq = (uint16_t)((intreq_before ^ chipset->intreq) & AM_CHIPSET_INTREQ_MASK);
    uint16_t dena = (uint16_t)((intena_before ^ chipset->intena)
                               & (uint16_t)(AM_CHIPSET_INTREQ_MASK | AM_CHIPSET_INT_INTEN));

    if (dreq == 0u && dena == 0u) {
        return;   /* the write changed no level bit */
    }
    if (chipset->ipl_hold_until == 0u) {
        /* no window open: a POLL retired the old one (G2 C-1; A3 D-A3.2, by I1), never the clock */
        chipset->ipl_wr_req_mask = 0u;
        chipset->ipl_wr_req_old = 0u;
        chipset->ipl_wr_ena_mask = 0u;
        chipset->ipl_wr_ena_old = 0u;
    }
    chipset->ipl_wr_req_old = (uint16_t)((chipset->ipl_wr_req_old & chipset->ipl_wr_req_mask)
                                         | (intreq_before & (uint16_t)~chipset->ipl_wr_req_mask));
    chipset->ipl_wr_ena_old = (uint16_t)((chipset->ipl_wr_ena_old & chipset->ipl_wr_ena_mask)
                                         | (intena_before & (uint16_t)~chipset->ipl_wr_ena_mask));
    chipset->ipl_wr_req_mask = (uint16_t)(chipset->ipl_wr_req_mask | dreq);
    chipset->ipl_wr_ena_mask = (uint16_t)(chipset->ipl_wr_ena_mask | dena);
    chipset->ipl_hold_until = ((chipset->ipl_clock_src != NULL) ? chipset->ipl_clock_src->cck : 0u)
                              + AM_CHIPSET_IPL_WRITE_LATENCY_CCK;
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
     * am_chipset_t's own PADDING zero, which is what makes the NINE
     * test files' cross-instance memcmp a legitimate determinism check;
     * am_cia_init memsets each instance for the same reason. (R0406
     * wrote "four" and its own new suite was the fifth; R0407 corrected
     * it to five in place; R0408's and R0409's own suites are the
     * seventh and eighth, and R0409 needs the same memcmp to cover
     * Agnus's `dmacon`. R0410's test_bitplane_dma.c is the NINTH, and
     * it needs the same memcmp to cover ELEVEN new fields - which is
     * the whole reason ADR-0026 D4 refused to store a storage pointer.
     * A count in a comment goes stale every time a suite is added - it
     * is corrected here rather than left wrong, which is the
     * R0406/R0407/R0409 precedent for exactly this line, now on its
     * fourth correction. R0411's test_copper.c is the TENTH, and it
     * needs the same memcmp to cover the Copper's EIGHT new fields -
     * the fifth correction, on the same terms. R0412's test_sprite_dma.c
     * is the ELEVENTH, and it needs the same memcmp to cover the sprite
     * channels' FIFTY-SIX new fields - the sixth correction, and the
     * reason ADR-0028 D1 kept every one of them a scalar array.)
     *
     * R0407's four new fields - intena, intreq, irq_prev_a, irq_prev_b -
     * take their initial zero from that same memset and need no line of
     * their own here, and R0409's `dmacon` is the fifth on exactly those
     * terms. am_chipset_reset zeroes them EXPLICITLY, because it may not
     * memset the whole struct: `initialized` has to survive a reset.
     */
    /*
     * R0417 (ADR-0032 Decision 1): THREE OF THE UART'S ELEVEN SCALARS
     * RESET NONZERO, so three of them need a line here that the memset
     * above cannot give them. This is am_cia_init's own shape - that
     * function memsets and then writes node0153's two $FFFF timer
     * latches - and the reason is the same: the values are the SOURCES'
     * OWN IDLE PICTURES, not zeros.
     *
     * `ser_tsr` is Figure 8-12's empty shift register (the one bit in
     * the bit-shifted-out position), and `ser_rxd` / `ser_rx_prev` are
     * the MARK level a serial line idles at. am_chipset_reset writes
     * the same three values EXPLICITLY, because it may not memset the
     * whole struct - `initialized` has to survive a reset - and the two
     * functions agreeing is what makes a freshly composed machine and a
     * freshly reset one the same machine.
     */
    chipset->ser_tsr = AM_CHIPSET_SER_TSR_IDLE;
    /*
     * R0418's three nonzero fields, set in BOTH init and reset so a
     * freshly composed machine and a freshly reset one are the same
     * machine. joy_pins $FF is transcribed (node0183, an open switch
     * reads 1); pot_pin $0F and pot_open $0F are conventions CC-32 and
     * CC-36, coherent with each other under node010D's "An opened
     * switch corresponds to high resistance". joy_pins $FF decodes to
     * phase 0 on both pairs, which is what makes joy_cnt 0 correct.
     */
    chipset->pot_open = 0x0Fu;
    chipset->pot_pin  = 0x0Fu;
    chipset->joy_pins = 0xFFu;
    chipset->ser_rxd = 1u;
    chipset->ser_rx_prev = 1u;
    /*
     * R0432 (ADR-0041 Decision 1) - THE QUIESCENCE MASK, and it is here
     * for exactly the reason the block above gives: a nonzero field is
     * set in BOTH init and reset, or a freshly composed machine and a
     * freshly reset one are not the same machine. All four channels are
     * in 000 with DMACON 0 and percnt == per == 0, so all three terms
     * of D1's definition hold and the honest value is 0x0F. (The ADR's
     * D2 names reset only; init is the sibling site its own placement
     * argument - two machines in the same state carry the same mask -
     * requires. Recorded as rendering R-7 in the Gate 3 notes.)
     */
    chipset->aud_quiet = 0x0Fu;
    /*
     * R0433 (ADR-0042 D1) - THE TWO DENISE QUIESCENCE FLAGS, here for
     * exactly the reason the R0432 line above and the R0418 block
     * further up give: a field whose canonical value is not zero is set
     * in BOTH init and reset, or a freshly composed machine and a
     * freshly reset one are not the same machine - and D1's placement
     * argument is precisely that two machines in the same state carry
     * the same flags at every instant.
     *
     * (ADR-0042 D1 and D2 name RESET only. Init is the sibling site
     * that argument requires, the same one-line departure R0432
     * recorded as its deviation D-1, and it is the reason the fifteenth
     * structural check enforces THREE setting functions rather than the
     * two D5 predicted: am_chipset_init, am_chipset_reset and den_tick.
     * Recorded as rendering R-2 in the Gate 3 notes.)
     */
    /*
     * R0434 (ADR-0043 D1/D2) - THE UART'S QUIESCENCE MASK, here for
     * exactly the reason the two lines above and the R0432 line above
     * them give: a field whose canonical value is not zero is set in
     * BOTH init and reset, or a freshly composed machine and a freshly
     * reset one are not the same machine. 0x03 is the honest value on
     * ADR-0032 D1's own reset column - ser_tsr $0001, ser_dat 0,
     * ser_tx_cnt 0, ser_rx_cnt 0 and ser_rxd = ser_rx_prev = 1 (MARK) -
     * so both of D1's definitions hold and both halves gate from the
     * first colour clock. Unlike R0432's and R0433's flags this one is
     * named by its own ADR's D1 AND D2, so it is a required site rather
     * than a recorded sibling.
     */
    chipset->ser_quiet = 0x03u;
    /*
     * R0443 (ADR-0051): the collision tables must be consistent with clxcon
     * from the FIRST colour clock, not only after a reset - am_chipset_init's
     * memset leaves clxcon = 0 but the tables zeroed, which is INCONSISTENT
     * (clxcon = 0 must give CLXDAT $0001, the "all planes disabled ->
     * collisions continuous" fact, node0025). Build them here too.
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
    unsigned i;      /* R0427's Denise arrays only - every field above
                      * this release keeps its own unrolled line */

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
    /* R0563 (ADR-0023 Amendment A2, D-A2.7): no window survives a reset (power-on, am_machine_reset, the RESET
     * instruction - node0171's one sentence). [Amendment A3 (R0563), D-A3.3: the window is ipl_hold_until and the
     * two mask/old pairs; A2's clock copy and poll CCK are gone from this machine, and ipl_clock_src is WIRING,
     * deliberately not touched here, as am_bus_reset leaves bus->timing.] */
    chipset->ipl_hold_until = 0u;
    chipset->ipl_wr_req_mask = 0u;
    chipset->ipl_wr_req_old = 0u;
    chipset->ipl_wr_ena_mask = 0u;
    chipset->ipl_wr_ena_old = 0u;
    /*
     * R0407 (ADR-0023 Decision 6): and so does the rest of the backbone.
     * "The 68000 RESET instruction works much like external reset or
     * power on" (node0171) - the same sentence that governs the CIA
     * clause below governs this one, so external reset resets the WHOLE
     * chipset and a post-RESET machine cannot hold INTENA=$C000 with a
     * latched request any more than a powered-on one can. The
     * previous-level memory zeroes with them, so the machine is in
     * its power-on state.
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
     * R0410 (ADR-0026 Decision 1), under the SAME node0171 sentence:
     * the whole fetch machinery resets with the rest of the chipset.
     *
     * EVERY FIELD HAS ITS OWN LINE, and the reason is not style. This
     * function may not memset the struct - `initialized` has to survive
     * a RESET instruction - so a field left out here is a field that
     * keeps its pre-reset value, and TWO machines reset from different
     * histories would then compare unequal under machine_state_equal.
     * One omission is a non-deterministic machine; the eleven lines
     * below are the whole guard against that, and the acceptance suite
     * asserts every one of them.
     *
     * BPLCON0's zero is PARTLY SOURCED rather than wholly conventional,
     * which is worth the distinction: LPEN, LACE and ERSY are "reset on
     * power up" (F-AG13, node0022), so those three bits' value is the
     * source's; HIRES and BPU2-0 have no cached power-on statement and
     * take 0 as the deterministic choice - which happens to mean "no
     * bitplanes", the same posture DMACON's own reset-0 gives.
     */
    chipset->bplcon0 = 0u;
    chipset->bpl_pt[0] = 0u;
    chipset->bpl_pt[1] = 0u;
    chipset->bpl_pt[2] = 0u;
    chipset->bpl_pt[3] = 0u;
    chipset->bpl_pt[4] = 0u;
    chipset->bpl_pt[5] = 0u;
    chipset->bpl1mod = 0;
    chipset->bpl2mod = 0;
    chipset->ddfstrt = 0u;
    chipset->ddfstop = 0u;
    chipset->diwstrt = 0u;
    chipset->diwstop = 0u;
    chipset->bpl_dat[0] = 0u;
    chipset->bpl_dat[1] = 0u;
    chipset->bpl_dat[2] = 0u;
    chipset->bpl_dat[3] = 0u;
    chipset->bpl_dat[4] = 0u;
    chipset->bpl_dat[5] = 0u;
    chipset->bpl_fetched = 0u;
    chipset->bpl_claimed = 0u;
    /*
     * R0411 (ADR-0027 Decision 2), under the SAME node0171 sentence
     * again: the Copper resets with the rest of the chipset, and every
     * one of its eight fields has its own line here for the reason the
     * block above gives - a field left out keeps its pre-reset value,
     * and one omission is a non-deterministic machine.
     *
     * THE VALUES ARE CONVENTION CC-17 EXCEPT ONE, and the distinction
     * is worth keeping. The hardware's own startup is UNDETERMINED BY
     * THE SOURCE'S OWN ADMISSION - node002A says a jump register
     * "initialized and its jump strobe address hit after power-up ...
     * insures a determined startup address and state", which is a
     * statement that without software's act NO state is guaranteed. The
     * model fixes all zeros with cop_state = FETCH1 at PC 0, and the
     * choice costs nothing observable: nothing runs until DMAEN and
     * COPEN are both set, and the first frame wrap reloads the PC from
     * COP1LC regardless.
     *
     * THE ONE EXCEPTION IS copcon, WHICH IS SOURCED: "This bit is
     * cleared by power-on reset" (node0029, F-CP13). Labelled here
     * rather than swept into CC-17, because a sourced zero and a
     * conventional zero discharge differently.
     *
     * FETCH1 IS PINNED AT 0 (am_chipset.h's enum says so), which is what
     * makes this block and am_chipset_init's memset agree.
     */
    chipset->cop_pc = 0u;
    chipset->cop1lc = 0u;
    chipset->cop2lc = 0u;
    chipset->copcon = 0u;
    chipset->cop_ir1 = 0u;
    chipset->cop_ir2 = 0u;
    chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;
    chipset->cop_claimed = 0u;
    /*
     * R0412 (ADR-0028 Decision 1), under the SAME node0171 sentence a
     * third time: the eight sprite channels reset with the rest of the
     * chipset, and every one of their fifty-six fields has its own line
     * here for the reason the two blocks above give - a field left out
     * keeps its pre-reset value, and one omission is a non-deterministic
     * machine.
     *
     * THE VALUES ARE CONVENTION CC-19, over a silence the research
     * record SHOWS rather than assumes (F-SP14): node0171 - "Reset and
     * Early Startup Operation", the node that would carry a
     * custom-register reset statement - is silent, and a corpus sweep
     * for "power up / power-up / power on" across all 745 cached nodes
     * returns nothing about custom-register reset state. What the
     * sources DO say adjacent is the opposite of a promise: "An
     * uninitialized sprite could cause spurious sprite video to appear"
     * (node00C2), which is why F-SP10's own listing parks every unused
     * channel on a null sprite. All zeros is the deterministic choice
     * and is labelled one; trigger, hardware evidence.
     *
     * FETCH_CONTROL IS PINNED AT 0 (am_chipset.h's enum says so), which
     * is what makes this block and am_chipset_init's memset agree - the
     * CC-17 pattern, applied a second time.
     */
    chipset->spr_pt[0] = 0u;
    chipset->spr_pt[1] = 0u;
    chipset->spr_pt[2] = 0u;
    chipset->spr_pt[3] = 0u;
    chipset->spr_pt[4] = 0u;
    chipset->spr_pt[5] = 0u;
    chipset->spr_pt[6] = 0u;
    chipset->spr_pt[7] = 0u;
    chipset->spr_pos[0] = 0u;
    chipset->spr_pos[1] = 0u;
    chipset->spr_pos[2] = 0u;
    chipset->spr_pos[3] = 0u;
    chipset->spr_pos[4] = 0u;
    chipset->spr_pos[5] = 0u;
    chipset->spr_pos[6] = 0u;
    chipset->spr_pos[7] = 0u;
    chipset->spr_ctl[0] = 0u;
    chipset->spr_ctl[1] = 0u;
    chipset->spr_ctl[2] = 0u;
    chipset->spr_ctl[3] = 0u;
    chipset->spr_ctl[4] = 0u;
    chipset->spr_ctl[5] = 0u;
    chipset->spr_ctl[6] = 0u;
    chipset->spr_ctl[7] = 0u;
    chipset->spr_state[0] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    chipset->spr_state[1] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    chipset->spr_state[2] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    chipset->spr_state[3] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    chipset->spr_state[4] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    chipset->spr_state[5] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    chipset->spr_state[6] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    chipset->spr_state[7] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
    /*
     * R0428 (ADR-0038 Decision 1) - DENISE'S HALF OF THE EIGHT
     * CHANNELS: the two parallel-to-serial converters, the bit counter
     * and the held two-bit output, per channel.
     *
     * A LOOP AND NOT THIRTY-TWO UNROLLED LINES, which is R0427's own
     * recorded rendering (R-3) applied a second time and for the same
     * reason: the loop writes THESE four fields and no others, which is
     * the property the no-memset rule exists to protect, and
     * tests/check_denise_structure.sh check (9) looks for an assignment
     * to each NAMED field whatever its index expression.
     *
     * ALL ZERO is the same convention C-DN6 stands on - chapter 4 has
     * no reset statement for the sprite serializers anywhere - and
     * zero MEANS something here rather than being merely tidy: a
     * converter with spr_sr_left = 0 has "transferred all 16 bits" and
     * emits zeros, which is TRANSPARENT (F-DS3). A machine that writes
     * no sprite register therefore shows no sprite, and its Display
     * Representation is exactly R0427's.
     */
    for (i = 0u; i < 8u; i++) {
    }
    /*
     * R0413 (ADR-0029 Decision 1), under the SAME node0171 sentence a
     * fourth time: the four audio channels reset with the rest of the
     * chipset, and every one of their fifty-seven fields PLUS R0432's
     * MASK has its own line here for the reason the three blocks above
     * give - a field left out keeps its pre-reset value, and one
     * omission is a non-deterministic machine.
     *
     * The count is re-worded rather than left alone (ADR-0041 D5's own
     * sweep): "fifty-seven" is ADR-0029 D1's FIELD count, 14 x 4 plus
     * adkcon, and R0432 does not change it - `aud_quiet` is ADR-0041's
     * field, derived rather than modelled. But the sentence AROUND the
     * count says "every one of THEIR fields has its own line here", and
     * that sentence becomes false the moment this block gains a line
     * the count does not cover. So the count stays and the sentence is
     * made true again.
     *
     * THE VALUES ARE CONVENTION CC-23, over the same node0171 silence
     * CC-13/CC-17/CC-19 stand on. All zeros is the deterministic choice
     * and is labelled one; trigger, hardware evidence. What is worth
     * saying is what all-zeros MEANS here, because it is not inert: a
     * channel with LEN 0 and PER 0 that is then enabled loads counters
     * of 0, which WRAP to $FFFF and run 65,536 counts before lenfin or
     * perfin (the terminal count is VALUE 1, F-AU14c). The resulting
     * machine is TAME - one sample per 65,536 colour clocks - and that
     * is derived here rather than discovered, because it is exactly what
     * a test that enables every DMA channel on a freshly reset machine
     * gets (F-17).
     *
     * IDLE IS PINNED AT 0 (am_chipset.h's enum says so), which is what
     * makes this block and am_chipset_init's memset agree - the
     * CC-17/CC-19 pattern, applied a third time, and here the pin is
     * also the figure's own idle code.
     */
    chipset->aud_lc[0] = 0u;
    chipset->aud_lc[1] = 0u;
    chipset->aud_lc[2] = 0u;
    chipset->aud_lc[3] = 0u;
    chipset->aud_len[0] = 0u;
    chipset->aud_len[1] = 0u;
    chipset->aud_len[2] = 0u;
    chipset->aud_len[3] = 0u;
    chipset->aud_per[0] = 0u;
    chipset->aud_per[1] = 0u;
    chipset->aud_per[2] = 0u;
    chipset->aud_per[3] = 0u;
    chipset->aud_vol[0] = 0u;
    chipset->aud_vol[1] = 0u;
    chipset->aud_vol[2] = 0u;
    chipset->aud_vol[3] = 0u;
    chipset->aud_dat[0] = 0u;
    chipset->aud_dat[1] = 0u;
    chipset->aud_dat[2] = 0u;
    chipset->aud_dat[3] = 0u;
    chipset->aud_ptr[0] = 0u;
    chipset->aud_ptr[1] = 0u;
    chipset->aud_ptr[2] = 0u;
    chipset->aud_ptr[3] = 0u;
    chipset->aud_lencnt[0] = 0u;
    chipset->aud_lencnt[1] = 0u;
    chipset->aud_lencnt[2] = 0u;
    chipset->aud_lencnt[3] = 0u;
    chipset->aud_percnt_stored[0] = 0u;
    chipset->aud_percnt_stored[1] = 0u;
    chipset->aud_percnt_stored[2] = 0u;
    chipset->aud_percnt_stored[3] = 0u;
    chipset->aud_outbuf[0] = 0u;
    chipset->aud_outbuf[1] = 0u;
    chipset->aud_outbuf[2] = 0u;
    chipset->aud_outbuf[3] = 0u;
    /*
     * R0437 (ADR-0045 C2): the selected output byte zero-initialised
     * alongside aud_vol/aud_outbuf, so a reset machine reports silence
     * (am_chipset_audio_output returns 0 x live-volume = 0). init takes
     * its zero from the whole-struct memset - 0 is the canonical value,
     * so no init line is needed - but reset may not memset (initialized
     * must survive), so it is written explicitly here, the file's
     * discipline for every audio field above.
     */
    chipset->aud_outsample[0] = 0;
    chipset->aud_outsample[1] = 0;
    chipset->aud_outsample[2] = 0;
    chipset->aud_outsample[3] = 0;
    chipset->aud_state[0] = (uint8_t)AM_CHIPSET_AUD_IDLE;
    chipset->aud_state[1] = (uint8_t)AM_CHIPSET_AUD_IDLE;
    chipset->aud_state[2] = (uint8_t)AM_CHIPSET_AUD_IDLE;
    chipset->aud_state[3] = (uint8_t)AM_CHIPSET_AUD_IDLE;
    chipset->aud_dr[0] = 0u;
    chipset->aud_dr[1] = 0u;
    chipset->aud_dr[2] = 0u;
    chipset->aud_dr[3] = 0u;
    chipset->aud_dmasen[0] = 0u;
    chipset->aud_dmasen[1] = 0u;
    chipset->aud_dmasen[2] = 0u;
    chipset->aud_dmasen[3] = 0u;
    chipset->aud_intreq2[0] = 0u;
    chipset->aud_intreq2[1] = 0u;
    chipset->aud_intreq2[2] = 0u;
    chipset->aud_intreq2[3] = 0u;
    chipset->aud_datpend[0] = 0u;
    chipset->aud_datpend[1] = 0u;
    chipset->aud_datpend[2] = 0u;
    chipset->aud_datpend[3] = 0u;
    /*
     * R0519 (ADR-0067 D1, ADR-0045 A1.D4 as amended): the output filter's
     * state left the chipset for Paula's output process. It is zeroed there,
     * when Paula processes the RESET entry the bus appends at the machine's
     * two calls of this function (am_machine_reset, the RESET instruction);
     * a harness that calls am_chipset_reset directly does not zero it.
     */
    /*
     * R0432 (ADR-0041 Decision 1) - THE QUIESCENCE MASK, ON ITS OWN
     * LINE and 0x0F rather than 0.
     *
     * 0x0F is not a posture: it is the DEFINITION evaluated on the
     * machine this function has just produced. Every channel is in 000
     * (four lines above), `dmacon` is 0 (so AUDxON is false for all
     * four), and aud_percnt == aud_per == 0 - all three terms of D1's
     * predicate hold for every channel. Writing 0 instead would still
     * be SOUND (an unset bit claims nothing) and would still converge
     * after one colour clock, which is exactly why it needs its own
     * direct assertion rather than the invariant check: the only
     * symptom of getting it wrong is a saving that silently is not
     * there (attempt 2's C-2).
     */
    chipset->aud_quiet = 0x0Fu;
    /*
     * R0559 (ADR-0041 Amendment A1 D5 O6) - the deferred countdown's debt
     * and horizon, each on its own line for the reason every audio field
     * above has one: reset may not memset. Nothing is owed after a reset -
     * the counters are overwritten with 0 and every channel is quiet - so
     * leaving them stale would be harmless (the only un-quieting events, an
     * AUDx or DMACON write, pay to nobody and clear the horizon: A1's M9,
     * equivalent in effect); they are cleared for the representation's sake,
     * and init gets the same zeroes from its memset.
     */
    chipset->aud_lazy_debt = 0u;
    chipset->aud_lazy_left = 0u;
    chipset->adkcon = 0u;
    /*
     * R0416 (ADR-0031 Decision 1), under the SAME node0171 sentence a
     * fifth time: the disk controller resets with the rest of the
     * chipset, and every one of its EIGHTEEN fields - R0416's nine and
     * R0464's nine, twenty lines because the FIFO's three entries each
     * have their own - has its own line here for the reason the four
     * blocks above give: a field left out keeps its pre-reset value,
     * and one omission is a non-deterministic machine.
     *
     * THE TWO COUNTERS RESET HERE AND NOWHERE ELSE (R0464, ADR-0031
     * Amendment A1, A1.2 item 1). `dsk_overflows` and `dsk_underruns`
     * are disclosures C-F1 and C-F2, read by the acceptance suite and by
     * nothing in the model; clearing them anywhere else - at an arming,
     * say - would make a whole run's total unobtainable.
     *
     * THE VALUES ARE CONVENTION CC-13's SHAPE over the same node0171
     * silence, all zeros and labelled a convention; trigger, hardware
     * evidence. What all-zeros MEANS here is worth deriving rather
     * than discovering, because the interlock makes it strong: with
     * `dsk_len` 0 the previous write's DMAEN is CLEAR, so the very
     * first DSKLEN write after a reset can never arm the controller
     * however it is composed - node0192's own anti-accident sequence,
     * satisfied by the reset state itself. A reset machine cannot
     * write to a disk by accident, which is exactly the property the
     * hardware's interlock exists to give.
     */
    chipset->dsk_pt = 0u;
    chipset->dsk_len = 0u;
    chipset->dsk_sync = 0u;
    chipset->dsk_dat = 0u;
    chipset->dsk_lencnt = 0u;
    chipset->dsk_active = 0u;
    chipset->dsk_synced = 0u;
    chipset->dsk_byt = 0u;
    chipset->dsk_bytdata = 0u;
    chipset->dsk_fifo[0] = 0u;
    chipset->dsk_fifo[1] = 0u;
    chipset->dsk_fifo[2] = 0u;
    chipset->dsk_fifo_n = 0u;
    chipset->dsk_wstarted = 0u;
    chipset->dsk_wser_cck = 0u;
    chipset->dsk_wser_run = 0u;
    chipset->dsk_wout = 0u;
    chipset->dsk_wout_valid = 0u;
    chipset->dsk_overflows = 0u;
    chipset->dsk_underruns = 0u;
    /*
     * R0417 (ADR-0032 Decision 1), under the SAME node0171 sentence a
     * sixth time: Paula's UART resets with the rest of the chipset, and
     * every one of its eleven fields has its own line here for the
     * reason the five blocks above give - a field left out keeps its
     * pre-reset value, and one omission is a non-deterministic machine.
     *
     * EIGHT OF THE ELEVEN ARE ZERO on CC-13's shape over the same
     * node0171 silence. THE OTHER THREE ARE NOT CONVENTIONS AT ALL, and
     * that is the difference worth stating: they are TRANSCRIBED IDLE
     * PICTURES, the way the CIA's $FFFF timer latches are (node0153),
     * and each has a source of its own -
     *
     *   ser_tsr $0001  node01A4's "a 1 bit present in the
     *                  bit-shifted-out position, and the rest of the
     *                  bits are zeros", which is Figure 8-12's picture
     *                  of the shift register at rest.
     *   ser_rxd 1      the MARK level. And ser_rx_prev 1 with it, so
     *                  that the receiver's edge detector starts from
     *                  the level the line is actually at.
     *
     * What all this MEANS at reset is worth deriving rather than
     * discovering, because it is what DiagROM meets on its first
     * instruction: the TSRE predicate `(ser_tsr == $0001) && (ser_dat
     * == 0)` reads 1, SERDATR's TBE level `ser_dat == 0` reads 1, and
     * RXD reads 1. A program that polls "is the transmitter ready"
     * before its first SERDAT write - which is exactly what DiagROM's
     * `btst #5,$dff018` does - is answered YES immediately, rather than
     * spinning until a timeout it would then latch against itself
     * (F-SR4).
     */
    chipset->ser_per = 0u;
    chipset->ser_dat = 0u;
    chipset->ser_tsr = AM_CHIPSET_SER_TSR_IDLE;
    /*
     * R0418's three nonzero fields, set in BOTH init and reset so a
     * freshly composed machine and a freshly reset one are the same
     * machine. joy_pins $FF is transcribed (node0183, an open switch
     * reads 1); pot_pin $0F and pot_open $0F are conventions CC-32 and
     * CC-36, coherent with each other under node010D's "An opened
     * switch corresponds to high resistance". joy_pins $FF decodes to
     * phase 0 on both pairs, which is what makes joy_cnt 0 correct.
     */
    chipset->pot_cnt[0] = 0u;
    chipset->pot_cnt[1] = 0u;
    chipset->pot_cnt[2] = 0u;
    chipset->pot_cnt[3] = 0u;
    chipset->pot_target[0] = 0u;
    chipset->pot_target[1] = 0u;
    chipset->pot_target[2] = 0u;
    chipset->pot_target[3] = 0u;
    chipset->pot_open = 0x0Fu;
    chipset->pot_running = 0u;
    chipset->pot_resetline = 0u;
    chipset->potgo = 0u;
    chipset->pot_pin = 0x0Fu;
    chipset->joy_cnt[0] = 0u;
    chipset->joy_cnt[1] = 0u;
    chipset->joy_cnt[2] = 0u;
    chipset->joy_cnt[3] = 0u;
    chipset->joy_pins = 0xFFu;
    chipset->ser_tx_cnt = 0u;
    chipset->ser_rsr = 0u;
    chipset->ser_rx_cnt = 0u;
    chipset->ser_datr = 0u;
    chipset->ser_rx_nbits = 0u;
    chipset->ser_rxd = 1u;
    chipset->ser_rx_prev = 1u;
    chipset->ser_ovrun = 0u;
    /*
     * R0434 (ADR-0043 D1/D2) - THE TWELFTH LINE OF THE UART'S RESET
     * BLOCK. The eleven above are ADR-0032 D1's scalars; this one is
     * the quiescence mask derived from them, and 0x03 is what those
     * eleven values make true: ser_tsr is the idle posture, ser_dat and
     * ser_tx_cnt are 0, ser_rx_cnt is 0 and ser_rxd equals ser_rx_prev.
     * am_chipset_init writes the same value, for the reason its own
     * comment gives - a field left out of either function is a machine
     * that is not the same machine after a RESET instruction as it was
     * after composition.
     */
    chipset->ser_quiet = 0x03u;
    /*
     * R0426 (ADR-0036 Decision 1) - THE BLITTER, every scalar on its own
     * line for the reason the five engine blocks above give: reset may
     * not memset the struct, and one omission is a non-deterministic
     * machine after a RESET instruction.
     *
     * ZERO FOR ALL OF THEM is convention C-BL8 over a corpus silence:
     * node0029's "cleared by power-on reset" is written for COPCON and
     * there is no blitter-specific reset statement anywhere in the
     * chapter. Owner ADR-0036; trigger, a source stating a non-zero
     * blitter reset value. BBUSY = BZERO = 0 agrees with what
     * interpretation I-7 rendered before this release, so DMACONR is
     * CONTINUOUS across R0426 for a machine that never blits (C-15).
     *
     * dma_slot_taken is here too although it is the tick's own
     * per-colour-clock scalar: it is a field of this struct, and the
     * memcmp determinism suites compare fields, not lifetimes.
     */
    chipset->blt_con0 = 0u;
    chipset->blt_con1 = 0u;
    chipset->blt_afwm = 0u;
    chipset->blt_alwm = 0u;
    chipset->blt_pt[0] = 0u;
    chipset->blt_pt[1] = 0u;
    chipset->blt_pt[2] = 0u;
    chipset->blt_pt[3] = 0u;
    chipset->blt_mod[0] = 0u;
    chipset->blt_mod[1] = 0u;
    chipset->blt_mod[2] = 0u;
    chipset->blt_mod[3] = 0u;
    chipset->blt_adat = 0u;
    chipset->blt_bdat = 0u;
    chipset->blt_cdat = 0u;
    chipset->blt_a_hold = 0u;
    chipset->blt_b_hold = 0u;
    chipset->blt_a_old = 0u;
    chipset->blt_b_old = 0u;
    chipset->blt_d_hold = 0u;
    chipset->blt_d_addr = 0u;
    chipset->blt_width = 0u;
    chipset->blt_height = 0u;
    chipset->blt_word = 0u;
    chipset->blt_row = 0u;
    chipset->blt_d_pending = 0u;
    chipset->blt_fill_carry = 0u;
    chipset->blt_seq[0] = 0u;
    chipset->blt_seq[1] = 0u;
    chipset->blt_seq[2] = 0u;
    chipset->blt_seq[3] = 0u;
    chipset->blt_seq[4] = 0u;
    chipset->blt_seq_len = 0u;
    chipset->blt_seq_pos = 0u;
    chipset->blt_line_dot_done = 0u;
    chipset->blt_busy = 0u;
    chipset->blt_zero = 0u;
    chipset->blt_claimed = 0u;
    chipset->blt_step_kind = (uint8_t)AM_CHIPSET_BLT_STEP_NONE;
    chipset->blt_cpu_denied = 0u;
    chipset->blt_deny_count = 0u;
    chipset->blt_released = 0u;
    chipset->dma_slot_taken = 0u;
    /*
     * R0427 (ADR-0037 Decision 1) - DENISE'S PLAYFIELD, every scalar
     * and every array element on its own line for the reason the six
     * engine blocks above give: reset may not memset the struct, and
     * one omission is a non-deterministic machine after a RESET
     * instruction.
     *
     * ZERO FOR ALL OF THEM is convention C-DN6 over a corpus silence.
     * The only Denise-side "reset on power up" statement in the chapter
     * is BPLCON0's, for LPEN/LACE/ERSY, and that register is already
     * zeroed above; COLORxx, BPLCON1/2, the serializers, the history,
     * the hold, the THREE line buffers (R0428 adds den_spr) and the two
     * collision scalars (R0429) have no reset statement anywhere. Owner
     * ADR-0037, and ADR-0039's C-CX4 for the two newest; trigger, a
     * source stating a non-zero value. The consequence is stated rather than left implicit: a
     * machine that writes no Denise register displays COLOR00 = $000
     * everywhere, which is the black an unprogrammed A500 shows.
     *
     * THE BUFFERS ARE ZEROED IN A LOOP and the loop is not a memset in
     * disguise: it writes THESE fields and no others, so `initialized`
     * and every engine block above are untouched, which is the whole
     * reason this function may not memset the struct. The loop bound is
     * AM_CHIPSET_DEN_LINE_PERIODS, the same constant den_tick's own
     * bound uses - one spelling (Manifest Sec 6.5).
     */
    chipset->clxdat = 0u;   /* R0518: the LIVE register; Denise's tables live in her process */
    chipset->clx_merged = 0u;   /* R0520 (ADR-0068 D1): the accumulated mask goes with CLXDAT */
    for (i = 0u; i < 32u; i++) {
    }
    for (i = 0u; i < 6u; i++) {
    }
    /*
     * R0433 (ADR-0042 D1) - THE TWO QUIESCENCE FLAGS, ON THEIR OWN
     * LINES and 1 rather than 0.
     *
     * 1 is not a posture: it is each PREDICATE evaluated on the machine
     * the lines above have just produced. Every serializer, every
     * history word and den_out are 0 three lines up; every spr_armed,
     * spr_sr_left and spr_out is 0 in the R0428 block above (ADR-0037
     * C-DN6, ADR-0038 D1). Writing 0 instead would still be SOUND - an
     * unset flag claims nothing - and the playfield half would converge
     * after one colour clock and the sprite half after one line, which
     * is exactly why this needs its own direct assertion rather than
     * the invariant check: the only symptom of getting it wrong is a
     * saving that silently is not there (the R0432 precedent, attempt
     * 2's C-7b).
     */
    /*
     * R0446 (ADR-0054 D1) - RESET DROPS THE PENDING RUN AND THE LANDING
     * LOG, EXACTLY.
     *
     * The discarded clocks would have written den_line/den_code/den_spr,
     * den_units, den_cur, den_done_*, den_line_vpos, den_sr, den_sr_left,
     * den_out, den_hist, den_hold, clxdat, the converters and spr_out -
     * every one of which this function has just zeroed. So dropping the
     * run is EQUIVALENT to replaying it and then resetting, and these
     * lines are what make that equivalence a fact about the code.
     *
     * THE FOUR SCALARS ON THEIR OWN LINES AND THE TWO LOG ARRAYS BY
     * LOOPS over their own indices - R0427's recorded rendering for
     * den_line/den_code/den_spr, which are equally dead once den_units is
     * 0 and are reset all the same. New state is not exempted from that
     * rule by argument: identical trajectories must carry identical log
     * RESIDUE too, or the four full-struct cross-instance memcmps split
     * two behaviourally identical machines after a RESET instruction.
     * (check 5 asserts the spelling.)
     */
    for (i = 0u; i < 64u; i++) {
        unsigned w;

        for (w = 0u; w < 6u; w++) {
        }
    }
    for (i = 0u; i < AM_CHIPSET_DEN_LINE_PERIODS; i++) {
    }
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
    status = am_cia_reset(&chipset->cia_b);
    /*
     * R0561 (ADR-0022 Amendment A1 D5 O7) - the CIAs' deferred E ticks, after
     * the two resets: every CIA register is overwritten and every timer
     * stopped, so nothing is owed. Leaving the fields stale would be harmless
     * (a debt applied to stopped timers is a no-op, a stale left only delays
     * one evaluation, and the one way to start a timer is a write, which pays
     * and re-arms: A1's M12, equivalent in effect); they are cleared for the
     * representation's sake, and init gets the same zeroes from its memset.
     */
    chipset->cia_lazy_debt = 0u;
    chipset->cia_lazy_left = 0u;
    return status;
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

/* R0563 (ADR-0023 Amendment A2, D-A2.1): see am_chipset.h. A pure read. */
am_status_t am_chipset_ipl_at(const am_chipset_t *chipset, uint64_t sample_cck, uint8_t *out_level)
{
    uint16_t rq;
    uint16_t en;

    if (chipset == NULL || out_level == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if ((chipset->ipl_wr_req_mask | chipset->ipl_wr_ena_mask) != 0u
            && sample_cck < chipset->ipl_hold_until) {
        rq = (uint16_t)((chipset->intreq & (uint16_t)~chipset->ipl_wr_req_mask)
                        | (chipset->ipl_wr_req_old & chipset->ipl_wr_req_mask));
        en = (uint16_t)((chipset->intena & (uint16_t)~chipset->ipl_wr_ena_mask)
                        | (chipset->ipl_wr_ena_old & chipset->ipl_wr_ena_mask));
        *out_level = ipl_level_of(rq, en);
        return AM_OK;
    }
    *out_level = chipset->ipl;
    return AM_OK;
}

/* R0563 (ADR-0023 Amendment A2, D-A2.4; G2 C-1): see am_chipset.h. Called by the poll AFTER its read.
 * [Amendment A3 (R0563), D-A3.2: it retires and stores nothing else; A2's `ipl_poll_cck = poll_cck` is the one
 * line this body no longer has (check_ipl_text.sh (1)).] */
am_status_t am_chipset_ipl_polled(am_chipset_t *chipset, uint64_t poll_cck)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (chipset->ipl_hold_until <= poll_cck) {
        /* the window is over for every later sample: retire it to the canonical zero state */
        chipset->ipl_hold_until = 0u;
        chipset->ipl_wr_req_mask = 0u;
        chipset->ipl_wr_req_old = 0u;
        chipset->ipl_wr_ena_mask = 0u;
        chipset->ipl_wr_ena_old = 0u;
    }
    return AM_OK;
}

/* R0563 (ADR-0023 Amendment A3, D-A3.3): see am_chipset.h. Wiring, in the shape of am_memory_attach_timing
 * (src/machine/am_memory.c): it refuses NULL arguments and stores the pointer; called once, by am_machine_init. */
am_status_t am_chipset_attach_clock(am_chipset_t *chipset, const struct am_timing *timing)
{
    if (chipset == NULL || timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    chipset->ipl_clock_src = timing;
    return AM_OK;
}

/*
 * R0418 (ADR-0033 D4) - THE POT PIN, AFTER THE OPEN-DRAIN WIRED AND.
 *
 * node018B documents three uses and ONE rule reproduces all three:
 *   OUT=0            -> the external level ("To use the entire register
 *                       as an input, sensing the current state of the
 *                       pot pins, write all 0s to POTGO")
 *   OUT=1, DAT=1     -> the PULL-UP IDIOM, and the only documented way
 *                       to read the right and middle mouse buttons:
 *                       "Reading POTGOR will produce a 0 if the button
 *                       is pressed, a 1 if it is not"
 *   OUT=1, DAT=0     -> driven low
 * i.e. pin = external AND (OUT ? DAT : 1). POTGOR READS THE PIN, never
 * the driven DAT bit - Figure 8-6's read row labels its four live cells
 * RY/RX/LY/LX, the PIN names, where the write row above it is labelled
 * DATRY/DATRX/DATLY/DATLX.
 */
static uint8_t pot_pin_level(const am_chipset_t *chipset, uint8_t i)
{
    uint8_t out = (uint8_t)((chipset->potgo >> (9u + 2u * i)) & 1u);
    uint8_t dat = (uint8_t)((chipset->potgo >> (8u + 2u * i)) & 1u);
    uint8_t ext = (uint8_t)((chipset->pot_pin >> i) & 1u);

    return (uint8_t)(ext & (out ? dat : 1u));
}

/*
 * R0418 (ADR-0033 D3) - Figure 8-2's quadrature decode (node017F):
 *
 *      V   VQ  :  D1  D0          D1 = NOT VQ
 *      0   0   :   1   0          D0 = V XOR VQ
 *      0   1   :   0   1
 *      1   0   :   1   1
 *      1   1   :   0   0
 *
 * Figure 8-3 (node02E5) draws exactly this as circuitry: per axis an
 * INVERTER and an XOR wired from the pin pair into the counter's two
 * low cells. The inversion the register needs - "1 = switch closed"
 * (node0183) against an open switch reading 1 at the pin - is ALREADY
 * INSIDE this decode, via D1 = NOT VQ. There is no separate negation
 * anywhere in the model, and idle pins therefore read JOYxDAT $0000.
 */
static uint8_t joy_phase(const am_chipset_t *chipset, uint8_t i)
{
    uint8_t b      = (uint8_t)(2u * i);
    uint8_t direct = (uint8_t)((chipset->joy_pins >> b) & 1u);
    uint8_t quad   = (uint8_t)((chipset->joy_pins >> (b + 1u)) & 1u);

    return (uint8_t)((uint8_t)((quad ? 0u : 1u) << 1) | (uint8_t)(direct ^ quad));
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
         *
         * R0426 (ADR-0036 D8) - INTERPRETATION I-7 RETIRES, AND ONLY
         * I-7. Bits 14 and 13 are now the blitter's own scalars, READ AT
         * COMPOSITION TIME; bits 15 and 12-11 are unchanged and still
         * fall out of the write-path mask. AM_CHIPSET_DMACON_MASK IS NOT
         * WIDENED and must not be: BBUSY and BZERO are not storage, and
         * a program's DMACON write can no more set them than it could
         * before. One place still decides what the register can HOLD;
         * this line decides what a READ SEES, which is a different
         * question and now has a different answer.
         *
         * For a machine that never writes BLTSIZE both scalars are 0 and
         * this composition is byte-identical to the R0425 one - C-15,
         * asserted by the acceptance suite's invariance group.
         */
        *out_value = (uint16_t)(chipset->dmacon
                                | (uint16_t)((uint16_t)(chipset->blt_busy != 0u) << 14)
                                | (uint16_t)((uint16_t)(chipset->blt_zero != 0u) << 13));
        return AM_OK;
    case AM_CHIPSET_CUSTOM_ADKCONR:
        /*
         * R0413 (ADR-0029 Decision 5) - the window's first new READ
         * select since R0409, and the plainest one in the file:
         * node0012 gives $010 ADKCONR and $09E ADKCON one register in
         * two directions, so this returns exactly what the write path
         * stored. Bit 15 is already 0 for CC-8's reason - the SET/CLR
         * bit is protocol and never reaches storage, which
         * AM_CHIPSET_ADKCON_MASK says once on the write side rather
         * than a second mask saying it again here.
         */
        *out_value = chipset->adkcon;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_DSKDATR:
        /*
         * R0416 (ADR-0031 Decision 6) - CONVENTION CC-27, and it is a
         * MODELLED DIVERGENCE FROM A SOURCED STATEMENT rather than a
         * silence being filled, which is a harder thing to have to
         * argue and is argued here.
         *
         * node0060's own legend marks $008 "ER - Early read. This is a
         * DMA data transfer to RAM, from either the disk or the
         * blitter. RAM timing requires data to be on the bus earlier
         * than microprocessor read cycles. These transfers are
         * therefore initiated by Agnus timing, rather than a read
         * address on the destination address bus", with the "&" code
         * "Register used by DMA channel only". So the source says the
         * address exists FOR Agnus's DMA timing and is DMA-only. What
         * it does NOT say is what a processor read of it returns.
         *
         * This model returns `dsk_dat` - deterministic, and the buffer
         * the address names - rather than inventing bus noise or the
         * unclaimed-offset placeholder, which would make a listed
         * address indistinguishable from an absent one. The divergence
         * from the source's DMA-only framing is the row; trigger:
         * hardware evidence of a CPU read of $008.
         *
         * IT IS A PLAIN READ. Unlike DSKBYTR one register away, this
         * one changes nothing, so it stays in this const function
         * where a read select belongs.
         */
        *out_value = chipset->dsk_dat;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_JOY0DAT:
    case AM_CHIPSET_CUSTOM_JOY1DAT: {
        /*
         * R0418 - Y in the high byte, X in the low (node0180). The
         * counters ARE the register; the low two bits of each are the
         * live pin phase, maintained by the seam.
         */
        uint8_t port = (uint8_t)((reg == AM_CHIPSET_CUSTOM_JOY0DAT) ? 0u : 1u);
        *out_value = (uint16_t)(((uint16_t)chipset->joy_cnt[port * 2u + 1u] << 8)
                                | chipset->joy_cnt[port * 2u]);
        return AM_OK;
    }
    case AM_CHIPSET_CUSTOM_POT0DAT:
    case AM_CHIPSET_CUSTOM_POT1DAT: {
        /* node0187: "Bits 15-8 POT0Y value ... Bits 7-0 POT0X value". */
        uint8_t port = (uint8_t)((reg == AM_CHIPSET_CUSTOM_POT0DAT) ? 0u : 1u);
        *out_value = (uint16_t)(((uint16_t)chipset->pot_cnt[port * 2u + 1u] << 8)
                                | chipset->pot_cnt[port * 2u]);
        return AM_OK;
    }
    case AM_CHIPSET_CUSTOM_POTGOR: {
        /*
         * R0418 (ADR-0033 D4) - Figure 8-6's POTINP row, read as an
         * image: the four PIN levels at bits 14/12/10/8 and ZEROS
         * everywhere else. The zeros are spelled out because the
         * natural implementation - mask potgo and return it - would
         * wrongly echo the OUT enables (15/13/11/9) and START (bit 0)
         * back to the guest. Bits 7-1 are the chip revision ID,
         * "presently 0" (node003B), which is also what the figure
         * draws; that zero keeps the I-8 row shape.
         */
        uint16_t value = 0u;
        uint8_t  i;

        for (i = 0u; i < 4u; i++) {
            value = (uint16_t)(value | (uint16_t)((uint16_t)pot_pin_level(chipset, i)
                                                  << (8u + 2u * i)));
        }
        *out_value = value;
        return AM_OK;
    }
    case AM_CHIPSET_CUSTOM_SERDATR: {
        /*
         * R0417 (ADR-0032 Decision 4) - SERDATR $018, THE UART'S ONLY
         * READABLE REGISTER, composed LIVE from six sources and storing
         * none of the composition. node01A3's Table 8-9, field by
         * field, with the two fields that are NOT what the appendix
         * calls them argued where a reader will meet them:
         *
         *   bit 15 OVRUN  `ser_ovrun`, ITS OWN LATCH. Chapter 8 calls
         *                 this bit a "mirror" of an INTREQ bit that
         *                 DOES NOT EXIST - node0036's table has no
         *                 OVRUN bit - so the word "mirror" is loose on
         *                 this side too, and the latch is the only
         *                 thing there is to read. It clears when INTREQ
         *                 bit 11 is cleared and at no other time
         *                 (node01A3: "reset by resetting INTREQ bit
         *                 11"); the clear itself lives on the write
         *                 path, keyed on that bit alone.
         *   bit 14 RBF    A TRUE MIRROR of INTREQ bit 11, and the one
         *                 field both sources agree about.
         *   bit 13 TBE    THE LEVEL `ser_dat == 0`, NOT INTREQ bit 0 -
         *                 SRC-8, RESOLVED, and the resolution is this
         *                 model's, not a transcription of one source
         *                 over another (F-SR4). Chapter 8 wins over the
         *                 appendix's one-word "(mirror)" because its
         *                 parenthetical carries the REASON ("interrupt
         *                 occurs when the buffer BECOMES empty") and
         *                 because it states the level case outright:
         *                 "This is also true when the buffer is empty".
         *                 THE DECISIVE OBSERVABLE: clear INTREQ bit 0
         *                 without writing SERDAT, and this bit still
         *                 reads 1. Trigger: hardware evidence; owner:
         *                 the milestone release flow.
         *                 *(node01A3's bit-13 entry opens "When bit 14
         *                 is a 1..." - the manual's own typo, recorded
         *                 so nobody later "discovers" RBF gating TBE.)*
         *   bit 12 TSRE   THE FULL PREDICATE (ADR-0032 D2), both
         *                 clauses and no paraphrase: a 1 in the
         *                 BIT-SHIFTED-OUT POSITION with the rest zeros
         *                 (node01A4 - the value $0001, never a
         *                 popcount) AND the buffer empty (node01A3's
         *                 "after BOTH the word currently in the shift
         *                 register AND the word placed into SERDAT have
         *                 been transmitted", with node003D's "Reset by
         *                 loading into buffer" convergent).
         *   bit 11 RXD    the live pin, for the direct bit test the
         *                 manual describes.
         *   bits 9-0      `ser_datr`, landed per SRC-9.
         *   bit 10 and    read 0, CONVENTIONAL and labelled so
         *   the unused    (m-14a/m-32) - the window-placeholder
         *   data slot     precedent, not a Table 8-9 transcription.
         *                 node01A3 marks bit 10 "not used at this
         *                 time", and in 8-bit mode bit 9 is simply not
         *                 occupied by anything the receiver landed.
         *
         * IT IS A PLAIN READ and changes nothing, which is why it lives
         * in this const function rather than in am_chipset_custom_read_
         * effect one register away. node01A3 is explicit that clearing
         * is INTREQ's job - "you must reset INTF_RBF in INTREQ" - a
         * sentence that only makes sense if the read clears nothing
         * (ADR-0032 Alternative D, rejected).
         */
        uint16_t value = (uint16_t)(chipset->ser_datr & AM_CHIPSET_SERDATR_DATA);

        if (chipset->ser_ovrun != 0u) {
            value = (uint16_t)(value | AM_CHIPSET_SERDATR_OVRUN);
        }
        if ((chipset->intreq & AM_CHIPSET_INT_RBF) != 0u) {
            value = (uint16_t)(value | AM_CHIPSET_SERDATR_RBF);
        }
        if (chipset->ser_dat == 0u) {
            value = (uint16_t)(value | AM_CHIPSET_SERDATR_TBE);
            if (chipset->ser_tsr == AM_CHIPSET_SER_TSR_IDLE) {
                value = (uint16_t)(value | AM_CHIPSET_SERDATR_TSRE);
            }
        }
        if (chipset->ser_rxd != 0u) {
            value = (uint16_t)(value | AM_CHIPSET_SERDATR_RXD);
        }
        *out_value = value;
        return AM_OK;
    }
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

/*
 * R0413 - FORWARD DECLARATIONS FOR THE AUDIO ENGINE'S TWO WRITE-PATH
 * ENTRY POINTS, and the forward is a decision rather than an accident.
 *
 * Both functions are DEFINED with the rest of the engine at the bottom
 * of this file, where Figure 5-8 lives and where a reader looking for
 * the machine will look. Both are CALLED from am_chipset_custom_write
 * just below, because an AUDxDAT write IS a machine event (ADR-0029 D5)
 * and because pbufld1's attach delivery has to be the same code on the
 * write path's 000->010 arc as on the engine's two other pbufld1 sites
 * (ADR-0029 D4). Declaring them here is what keeps ONE spelling of each
 * without moving the engine.
 */
static int aud_dat_write_event(am_chipset_t *chipset, unsigned channel);

/*
 * R0559 (ADR-0041 Amendment A1 D4, RATIFIED 2026-11-15) - THE PAYMENT of the
 * deferred countdown's debt, declared here for aud_dat_write_event's reason:
 * it is defined with the audio engine below, and two of its three callers -
 * the AUDx case (O2) and the DMACON clause (O3) - are in
 * am_chipset_custom_write just below. No other code pays (A1 D4); every
 * observer reads through am_chipset_aud_percnt instead.
 */
static void aud_lazy_pay(am_chipset_t *chipset);

/*
 * R0426 (ADR-0036 D2/D3) - the two blitter helpers am_chipset_custom_write
 * reaches BACKWARDS, declared here for the reason aud_dat_write_event is:
 * the engine is defined after the write path, with the other engines, and
 * a forward declaration is cheaper than moving a page of code.
 */
static uint16_t blt_rot16(const am_chipset_t *chipset, uint16_t value, uint8_t count);
static void blt_start(am_chipset_t *chipset, uint16_t size);

/*
 * R0427 (ADR-0037 D3, step 0) - DENISE'S PARALLEL-TO-SERIAL LOAD,
 * declared here for the same reason the two above are: the pixel engine
 * is defined with the other engines at the bottom of this file, and the
 * BPL1DAT write case just below is ONE OF ITS EXACTLY TWO CALL SITES
 * (the other is bpl_tick's plane-1 landing). ADR-0037 D6 argues that
 * two-site coupling as the project's first direct cross-engine call and
 * bounds it; tests/check_denise_structure.sh asserts the count, so a
 * third site cannot appear silently.
 */

/*
 * R0446 (ADR-0054 D1) - THE DEFERRED DENISE'S TWO WRITE-PATH HELPERS,
 * declared here for the same reason den_load above is: Denise is defined
 * with the other engines at the bottom of the file, and the FIRST of the
 * five flush sites is the hook at the head of am_chipset_custom_write
 * just below.
 */

am_status_t am_chipset_custom_write(am_chipset_t *chipset, uint8_t reg, uint16_t value)
{
    uint16_t *target;
    uint16_t mask;
    uint16_t wr_before;   /* R0563 (ADR-0023 A2): the SET/CLR target before the store, for the note at the tail */

    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0446 (ADR-0054 D1) - FLUSH SITE 1 OF 5: A DENISE INPUT IS ABOUT TO
     * CHANGE, so the clocks that were meant to see the OLD value run
     * first. This one hook covers every writer there is on the register
     * path - the CPU, a Copper MOVE (cop_execute) and sprite DMA
     * (spr_deliver) all arrive at am_chipset_custom_write - and it is
     * what makes the observation contract in am_chipset.h true: no input
     * changes between a deferred clock and its replay.
     */
    /* R0518 (ADR-0066 D1 (a)): every Denise-visible write is RECORDED for her
     * process, with its clock and phase; BPL1DAT below, after bpl_dat[0]. */
    if (reg != AM_CHIPSET_CUSTOM_BPL1DAT && am_den_input_select(reg)) {
        den_record(chipset, reg, value, NULL);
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
    case AM_CHIPSET_CUSTOM_ADKCON:
        /*
         * R0413 (ADR-0029 Decision 5) - and the SET/CLR transcription
         * below is REUSED for the third register family, not copied.
         * node0012 prints bit 15 with the same words node0166 uses for
         * the other two ("Determines if bits written with a 1 get set
         * or cleared. Bits written with a zero are always unchanged"),
         * so one transcription of F-II2 serves all four registers.
         *
         * An ADKCON write therefore runs the interrupt-level derivation
         * at the switch's tail, exactly as a DMACON write has since
         * R0409: idempotent and harmless, a new CALLER of ADR-0023
         * Decision 3's second derivation point rather than a new point.
         */
        target = &chipset->adkcon;
        mask = AM_CHIPSET_ADKCON_MASK;
        break;

    /*
     * R0410 (ADR-0026 Decision 1) - THE DIRECT-REGISTER CLASS.
     *
     * Every case below RETURNS, and that is the class's defining
     * property rather than an optimization: the SET/CLR protocol and
     * the interrupt-level derivation at this function's tail belong to
     * the three interrupt-family registers above, and running either on
     * a bitplane register would be applying a protocol node0166 scopes
     * to "the interrupt registers, as well as the DMA control register"
     * and to nothing else. Twenty-five selects, three behaviours, one
     * switch (Alternative F rejected a second entry point).
     */
    case AM_CHIPSET_CUSTOM_BPLCON0:
        /* Stored WHOLE, and the write path has never done anything
         * else. What changed at R0427 is who READS the stored bits:
         * the fetch engine still reads HIRES and BPU2-0, and den_tick
         * now reads two more of them - HOMOD (bit 11) and DBLPF (bit
         * 10), from F-DN2/F-DN11's own sentences (ADR-0037 D4). The
         * rest (COLOR, GAUD, LPEN, ERSY, bits 7-4 and 0) are
         * still consumed by nothing, each for a sourced reason
         * (F-DN13); storing them loses nothing, and consuming them
         * would still invent behaviour. LACE (bit 2) LEFT THAT LIST AT
         * R0431 (ADR-0040 D3): the store is unchanged - this path
         * still writes the whole word - but the bit is now read by
         * am_chipset_interlace_enabled and consumed by the master
         * clock, so a write landing here can lengthen the next field. */
        chipset->bplcon0 = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_DDFSTRT:
        /* Stored RAW. F-BP8's hardware mask and F-BP9's hardware clamp
         * are applied where the value is CONSUMED - in ddf_window()
         * below, the one place the DDF rule is spelled - so a program
         * that writes $FF and reads its own copy back is not lied to,
         * and the rule has exactly one home. */
        chipset->ddfstrt = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_DDFSTOP:
        chipset->ddfstop = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_DIWSTRT:
        /* Stored WHOLE: the VERTICAL half gates the fetch (node002C)
         * and the HORIZONTAL half was Denise's dowry from R0410 to
         * R0426, kept where it was sourced rather than discarded and
         * re-derived later. R0427 SPENDS IT: den_tick's window compare
         * reads HSTART = bits 7-0 here and HSTOP = bits 7-0 + 256 in
         * DIWSTOP (ADR-0037 D3 step 4, F-DN8). Storing it whole is what
         * made that possible with no new register. */
        chipset->diwstrt = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_DIWSTOP:
        chipset->diwstop = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BPL1MOD:
        /* SIGN-LOADED, not stored. F-BP10 defines the modulo as a
         * DIFFERENCE ("two counts less than the difference between the
         * address of the next word you want to fetch and the address of
         * the last word that was fetched"), and a difference is signed:
         * $FFFE is -2, which is what an interlaced or scrolled playfield
         * writes. Storing it unsigned would make every backward modulo a
         * 64 KB forward jump. */
        chipset->bpl1mod = (int16_t)value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BPL2MOD:
        chipset->bpl2mod = (int16_t)value;
        return AM_OK;

    /*
     * THE TWELVE POINTER HALVES - the COMPOSING case, and the one the
     * ADR says "plain write" under-described.
     *
     * PTH contributes bits 18:16 and PTL bits 15:1, with bit 0 forced
     * to 0 ("the pointers always contain an even number", F-BP11).
     * NEITHER HALF DISTURBS THE OTHER'S BITS, which is exactly what
     * makes the AHRM's own long-word idiom work: node0077 writes the
     * pointer "as a long word", which am_memory.c's existing two-word
     * path decomposes into PTH then PTL - no new mechanism, and the
     * R0407 note at that site already describes the decomposition.
     *
     * The plane and the half come from the select's own position, which
     * is why am_chipset.h declares the twelve contiguous and paired.
     */
    case AM_CHIPSET_CUSTOM_BPL1PTH: case AM_CHIPSET_CUSTOM_BPL1PTL:
    case AM_CHIPSET_CUSTOM_BPL2PTH: case AM_CHIPSET_CUSTOM_BPL2PTL:
    case AM_CHIPSET_CUSTOM_BPL3PTH: case AM_CHIPSET_CUSTOM_BPL3PTL:
    case AM_CHIPSET_CUSTOM_BPL4PTH: case AM_CHIPSET_CUSTOM_BPL4PTL:
    case AM_CHIPSET_CUSTOM_BPL5PTH: case AM_CHIPSET_CUSTOM_BPL5PTL:
    case AM_CHIPSET_CUSTOM_BPL6PTH: case AM_CHIPSET_CUSTOM_BPL6PTL: {
        unsigned index = (unsigned)reg - (unsigned)AM_CHIPSET_CUSTOM_BPL1PTH;
        unsigned plane = index >> 1;

        if ((index & 1u) == 0u) {
            chipset->bpl_pt[plane] =
                (chipset->bpl_pt[plane] & 0x0000FFFEu)
                | (((uint32_t)value << 16) & 0x00070000u);
        } else {
            chipset->bpl_pt[plane] =
                (chipset->bpl_pt[plane] & 0x00070000u)
                | ((uint32_t)value & 0x0000FFFEu);
        }
        return AM_OK;
    }

    /*
     * THE SIX LANDING LATCHES. Written by the fetch engine below, and
     * ALSO by the processor - the source says so outright ("may also be
     * written by either microprocessor", F-BP1), so this is a sourced
     * capability rather than a convenience the model invented.
     */
    case AM_CHIPSET_CUSTOM_BPL1DAT:
        /*
         * R0427 (ADR-0037 D3, step 0) - THE ONE LATCH WITH A SIDE
         * EFFECT, and it is sourced rather than inferred (F-DN5,
         * node0023): "The parallel-to-serial conversion is triggered
         * whenever bitplane #1 is written, indicating the completion of
         * all bitplanes for that word (16 pixels)."
         *
         * The trigger lives HERE and not in den_tick because the write
         * is the event. A CPU write, a Copper MOVE and the fetch
         * engine's own landing are three writers of one register, and
         * each of them must convert: this case serves the first two,
         * bpl_tick's plane-1 landing serves the third by calling
         * den_load directly (D6's two-site rule, asserted by
         * tests/check_denise_structure.sh).
         *
         * WHY NOT A PER-COLOUR-CLOCK FLAG that den_tick would consult:
         * a DMA landing and a same-colour-clock Copper MOVE to BPL1DAT
         * are TWO loads that must not collapse into one (C-DN7), and a
         * flag would merge them. The call carries an EVENT, not a fact.
         */
        chipset->bpl_dat[0] = value;
        den_record(chipset, reg, value, chipset->bpl_dat);   /* the six live words (ADR-0066 D1 (a)) */
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BPL2DAT:
    case AM_CHIPSET_CUSTOM_BPL3DAT:
    case AM_CHIPSET_CUSTOM_BPL4DAT:
    case AM_CHIPSET_CUSTOM_BPL5DAT:
    case AM_CHIPSET_CUSTOM_BPL6DAT:
        /* No trigger: only plane 1's write signals "all bitplanes for
         * that word are complete" (F-DN5). */
        chipset->bpl_dat[(unsigned)reg - (unsigned)AM_CHIPSET_CUSTOM_BPL1DAT] = value;
        return AM_OK;

    /*
     * R0427 (ADR-0037 Decision 2) - DENISE'S THIRTY-FOUR, in the same
     * direct-register class the R0410 block above defines, all of them
     * returning before the SET/CLR tail.
     */
    case AM_CHIPSET_CUSTOM_BPLCON1:
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BPLCON2:
        return AM_OK;
    /*
     * R0429 (ADR-0039 Decision 2) - CLXCON, in the same direct-register
     * class, and the Denise phase's last write.
     */
    case AM_CHIPSET_CUSTOM_CLXCON:
        return AM_OK;
    case AM_CHIPSET_CUSTOM_COLOR00: case AM_CHIPSET_CUSTOM_COLOR01:
    case AM_CHIPSET_CUSTOM_COLOR02: case AM_CHIPSET_CUSTOM_COLOR03:
    case AM_CHIPSET_CUSTOM_COLOR04: case AM_CHIPSET_CUSTOM_COLOR05:
    case AM_CHIPSET_CUSTOM_COLOR06: case AM_CHIPSET_CUSTOM_COLOR07:
    case AM_CHIPSET_CUSTOM_COLOR08: case AM_CHIPSET_CUSTOM_COLOR09:
    case AM_CHIPSET_CUSTOM_COLOR10: case AM_CHIPSET_CUSTOM_COLOR11:
    case AM_CHIPSET_CUSTOM_COLOR12: case AM_CHIPSET_CUSTOM_COLOR13:
    case AM_CHIPSET_CUSTOM_COLOR14: case AM_CHIPSET_CUSTOM_COLOR15:
    case AM_CHIPSET_CUSTOM_COLOR16: case AM_CHIPSET_CUSTOM_COLOR17:
    case AM_CHIPSET_CUSTOM_COLOR18: case AM_CHIPSET_CUSTOM_COLOR19:
    case AM_CHIPSET_CUSTOM_COLOR20: case AM_CHIPSET_CUSTOM_COLOR21:
    case AM_CHIPSET_CUSTOM_COLOR22: case AM_CHIPSET_CUSTOM_COLOR23:
    case AM_CHIPSET_CUSTOM_COLOR24: case AM_CHIPSET_CUSTOM_COLOR25:
    case AM_CHIPSET_CUSTOM_COLOR26: case AM_CHIPSET_CUSTOM_COLOR27:
    case AM_CHIPSET_CUSTOM_COLOR28: case AM_CHIPSET_CUSTOM_COLOR29:
    case AM_CHIPSET_CUSTOM_COLOR30: case AM_CHIPSET_CUSTOM_COLOR31:
        /*
         * MASKED AT THE WRITE to twelve bits, and that is ADR-0037 D1's
         * own decision with its own argument. F-DN4: bits 15-12 are
         * "Unused (set these to 0)". The registers are WRITE-ONLY, so no
         * register observable can tell a masked store from an unmasked
         * one - but an unmasked $F000 would be DEAD STATE that splits
         * two behaviourally identical machines under the cross-instance
         * determinism memcmp, which is exactly what the POTGO precedent
         * in am_chipset_tick rejects. Recorded as convention C-DN6;
         * trigger, a source giving the upper nibble a readable meaning.
         *
         * The index comes from the select's own position, which is why
         * am_chipset.h declares the thirty-two contiguous and in
         * address order.
         */
        return AM_OK;

    /*
     * R0411 (ADR-0027 Decision 1) - THE COPPER'S FIVE WRITABLE
     * REGISTERS, all of them in the direct-register class the block
     * above defines, all of them returning before the SET/CLR tail.
     *
     * COPJMP1 and COPJMP2 are DELIBERATELY NOT HERE. They are the
     * STROBE class, they respond to reads as well as writes (F-CP12),
     * and they have their own entry point - am_chipset_custom_strobe.
     * Handing one of them to this function is a caller routing defect
     * and reaches the default below, exactly as handing it a beam
     * select does.
     */
    case AM_CHIPSET_CUSTOM_COPCON:
        /* node0029: COPCON "is a 1-bit register" - bit 1, CDANG. Every
         * other bit is unassigned and write-ignored, which the mask
         * says once rather than a comment saying it twice. */
        chipset->copcon = (uint16_t)(value & AM_CHIPSET_COPCON_CDANG);
        return AM_OK;

    /*
     * THE TWO LOCATION-REGISTER PAIRS - BPLxPT's composing case again,
     * and reused rather than re-derived: F-CP6 gives the Copper's
     * pointers the same shape ("high 3 bits / low 15 bits"), so H
     * contributes bits 18:16, L bits 15:1, bit 0 is forced 0, and
     * neither half disturbs the other's bits. That is what lets the
     * AHRM's own long-word idiom (F-CP6: written "as one long word" to
     * the H register) work through the existing two-word path with no
     * new mechanism.
     *
     * The register and the half come from the select's own position,
     * which is why am_chipset.h declares the four contiguous and paired.
     */
    case AM_CHIPSET_CUSTOM_COP1LCH: case AM_CHIPSET_CUSTOM_COP1LCL:
    case AM_CHIPSET_CUSTOM_COP2LCH: case AM_CHIPSET_CUSTOM_COP2LCL: {
        unsigned index = (unsigned)reg - (unsigned)AM_CHIPSET_CUSTOM_COP1LCH;
        uint32_t *lc = ((index >> 1) == 0u) ? &chipset->cop1lc : &chipset->cop2lc;

        if ((index & 1u) == 0u) {
            *lc = (*lc & 0x0000FFFEu)
                | (((uint32_t)value << 16) & 0x00070000u);
        } else {
            *lc = (*lc & 0x00070000u) | ((uint32_t)value & 0x0000FFFEu);
        }
        return AM_OK;
    }

    /*
     * R0412 (ADR-0028 Decision 3) - THE EIGHT SPRITE CHANNELS' 48
     * REGISTERS, in the same direct-register class, all of them
     * returning before the SET/CLR tail.
     *
     * THE SIXTEEN POINTER HALVES - BPLxPT's composing case for the
     * third time, and reused rather than re-derived: F-SP7 gives the
     * sprite pointers the same shape (PTH "high 3 bits", PTL low 15,
     * bit 0 word-aligned), so H contributes bits 18:16, L bits 15:1,
     * bit 0 is forced 0, and neither half disturbs the other's bits -
     * which is what lets F-SP10's own Copper list rewrite a pointer as
     * two MOVEs, or the processor write it as one long word, through
     * the existing path with no new mechanism.
     *
     * The channel and the half come from the select's own position,
     * which is why am_chipset.h declares the sixteen contiguous and
     * paired.
     */
    case AM_CHIPSET_CUSTOM_SPR0PTH: case AM_CHIPSET_CUSTOM_SPR0PTL:
    case AM_CHIPSET_CUSTOM_SPR1PTH: case AM_CHIPSET_CUSTOM_SPR1PTL:
    case AM_CHIPSET_CUSTOM_SPR2PTH: case AM_CHIPSET_CUSTOM_SPR2PTL:
    case AM_CHIPSET_CUSTOM_SPR3PTH: case AM_CHIPSET_CUSTOM_SPR3PTL:
    case AM_CHIPSET_CUSTOM_SPR4PTH: case AM_CHIPSET_CUSTOM_SPR4PTL:
    case AM_CHIPSET_CUSTOM_SPR5PTH: case AM_CHIPSET_CUSTOM_SPR5PTL:
    case AM_CHIPSET_CUSTOM_SPR6PTH: case AM_CHIPSET_CUSTOM_SPR6PTL:
    case AM_CHIPSET_CUSTOM_SPR7PTH: case AM_CHIPSET_CUSTOM_SPR7PTL: {
        unsigned index = (unsigned)reg - (unsigned)AM_CHIPSET_CUSTOM_SPR0PTH;
        unsigned channel = index >> 1;

        if ((index & 1u) == 0u) {
            chipset->spr_pt[channel] =
                (chipset->spr_pt[channel] & 0x0000FFFEu)
                | (((uint32_t)value << 16) & 0x00070000u);
        } else {
            chipset->spr_pt[channel] =
                (chipset->spr_pt[channel] & 0x00070000u)
                | ((uint32_t)value & 0x0000FFFEu);
        }
        return AM_OK;
    }

    /*
     * THE THIRTY-TWO CONTROL AND DATA REGISTERS - ONE BLOCK, because
     * the four differ only in which field they land in and what they do
     * to the armed flag, and the select's own position says which
     * (am_chipset.h declares them contiguous and grouped in fours, in
     * F-SP2's address order). The twelve-label pointer block above is
     * the precedent for deriving behaviour from the select rather than
     * writing thirty-two nearly identical cases.
     *
     * THE TWO SIDE EFFECTS ARE THE RELEASE'S CENTRAL WRITE-PATH
     * DECISION (ADR-0028 D3 / Alternative D). A CTL write DISARMS -
     * node003F: "writing this address disables sprite horizontal
     * comparator circuit" - and a DATA write ARMS (node0040, F-SP4:
     * the A-buffer write is what re-enables it). They live HERE, in the
     * one dispatch, so that all THREE writers carry them identically:
     * the CPU, a Copper MOVE (which reaches this function through
     * am_chipset_custom_write_offset), and the channel's own DMA
     * writes - node00C8 says the pointers "write these words into
     * SPRxPOS and SPRxCTL", the same registers by the same route.
     * F-SP9 is the source's own confirmation that the semantics belong
     * to the write path and not to the DMA engine: manual mode works
     * with SPREN off, writing DATB then DATA from the processor.
     */
    case AM_CHIPSET_CUSTOM_SPR0POS:  case AM_CHIPSET_CUSTOM_SPR0CTL:
    case AM_CHIPSET_CUSTOM_SPR0DATA: case AM_CHIPSET_CUSTOM_SPR0DATB:
    case AM_CHIPSET_CUSTOM_SPR1POS:  case AM_CHIPSET_CUSTOM_SPR1CTL:
    case AM_CHIPSET_CUSTOM_SPR1DATA: case AM_CHIPSET_CUSTOM_SPR1DATB:
    case AM_CHIPSET_CUSTOM_SPR2POS:  case AM_CHIPSET_CUSTOM_SPR2CTL:
    case AM_CHIPSET_CUSTOM_SPR2DATA: case AM_CHIPSET_CUSTOM_SPR2DATB:
    case AM_CHIPSET_CUSTOM_SPR3POS:  case AM_CHIPSET_CUSTOM_SPR3CTL:
    case AM_CHIPSET_CUSTOM_SPR3DATA: case AM_CHIPSET_CUSTOM_SPR3DATB:
    case AM_CHIPSET_CUSTOM_SPR4POS:  case AM_CHIPSET_CUSTOM_SPR4CTL:
    case AM_CHIPSET_CUSTOM_SPR4DATA: case AM_CHIPSET_CUSTOM_SPR4DATB:
    case AM_CHIPSET_CUSTOM_SPR5POS:  case AM_CHIPSET_CUSTOM_SPR5CTL:
    case AM_CHIPSET_CUSTOM_SPR5DATA: case AM_CHIPSET_CUSTOM_SPR5DATB:
    case AM_CHIPSET_CUSTOM_SPR6POS:  case AM_CHIPSET_CUSTOM_SPR6CTL:
    case AM_CHIPSET_CUSTOM_SPR6DATA: case AM_CHIPSET_CUSTOM_SPR6DATB:
    case AM_CHIPSET_CUSTOM_SPR7POS:  case AM_CHIPSET_CUSTOM_SPR7CTL:
    case AM_CHIPSET_CUSTOM_SPR7DATA: case AM_CHIPSET_CUSTOM_SPR7DATB: {
        unsigned index = (unsigned)reg - (unsigned)AM_CHIPSET_CUSTOM_SPR0POS;
        unsigned channel = index >> 2;

        /*
         * R0433 (ADR-0042 D2) - THE SPRITE QUIESCENCE FLAG IS CLEARED
         * HERE, FOR ALL FOUR REGISTER KINDS AND ALL EIGHT CHANNELS, AND
         * THE OVER-APPROXIMATION IS DELIBERATE.
         *
         * Only DATA arms and only CTL disarms, but POS feeds the
         * comparator and DATB the shifter, and a rule that named two of
         * the four would be a distinction this one case does not make -
         * "any sprite register write clears the flag" is the rule a
         * reader can check against the code in front of them. A cleared
         * flag claims nothing, so clearing early and clearing widely is
         * always SOUND; the flag comes back at the next line boundary
         * if the predicate is true.
         *
         * IT COVERS THREE WRITERS, not one: sprite DMA delivers through
         * this very case - spr_deliver composes a SPR0POS + 4*channel +
         * kind select and calls am_chipset_custom_write (ADR-0028 D3's
         * "one dispatch, three writers") - and so does a Copper MOVE.
         * That is why no clear is needed anywhere in the DMA path.
         *
         * BEFORE the inner switch, because that is the one position
         * that is a single statement for all four kinds.
         */

        switch (index & 3u) {
        case 0u:
            /* SPRxPOS: SV7-0 and SH8-1, stored whole (F-SP3). Writing
             * it "moves the sprite horizontally at any time" (F-SP9) -
             * a Denise-side observable, so nothing here consumes it. */
            chipset->spr_pos[channel] = value;
            break;
        case 1u:
            /* SPRxCTL: stored WHOLE and raw - SRC-3's bit-3
             * disagreement is recorded, not decided, and storing the
             * raw word is what makes both readings behave alike. */
            chipset->spr_ctl[channel] = value;
            break;
        case 2u:
            break;
        default:
            break;
        }
        return AM_OK;
    }

    /*
     * R0413 (ADR-0029 Decision 5) - THE FOUR AUDIO CHANNELS' TWENTY-FOUR
     * REGISTERS, in the same direct-register class, all of them
     * returning before the SET/CLR tail except the one that has an
     * interrupt to derive.
     *
     * ONE BLOCK, because the six differ only in which field they land
     * in and what else they do, and the select's own position says
     * which (am_chipset.h declares them contiguous and grouped in
     * sixes, in F-AU2's address order $0A0 + 16x). The channel is
     * (select - AUD0LCH) / 6 and the register is the remainder - the
     * sprite block's arithmetic above, applied to a stride of six.
     *
     * THE POINTER HALVES COMPOSE in BPLxPT's shape for the fourth time
     * (F-14): LCH bits 18:16, LCL bits 15:1, bit 0 forced 0, neither
     * half disturbing the other's bits - which is what lets
     * sinewave.asm's own `MOVE.L a1,AUD0LCH(a0)` (node02D9, the
     * "32-bit register at the low-bits location" idiom the listing's
     * own comment describes) work through the existing two-word path
     * with no new mechanism.
     *
     * AUDxLC IS NOT A POINTER REGISTER (node0014) and nothing here
     * pretends otherwise: the channel never advances it. The WORKING
     * pointer is aud_ptr, which the engine reloads from this value at
     * every restart fetch - which is precisely why node00DB can say
     * "each time the system retrieves the last audio word, it uses the
     * contents of these location registers".
     */
    case AM_CHIPSET_CUSTOM_AUD0LCH: case AM_CHIPSET_CUSTOM_AUD0LCL:
    case AM_CHIPSET_CUSTOM_AUD0LEN: case AM_CHIPSET_CUSTOM_AUD0PER:
    case AM_CHIPSET_CUSTOM_AUD0VOL: case AM_CHIPSET_CUSTOM_AUD0DAT:
    case AM_CHIPSET_CUSTOM_AUD1LCH: case AM_CHIPSET_CUSTOM_AUD1LCL:
    case AM_CHIPSET_CUSTOM_AUD1LEN: case AM_CHIPSET_CUSTOM_AUD1PER:
    case AM_CHIPSET_CUSTOM_AUD1VOL: case AM_CHIPSET_CUSTOM_AUD1DAT:
    case AM_CHIPSET_CUSTOM_AUD2LCH: case AM_CHIPSET_CUSTOM_AUD2LCL:
    case AM_CHIPSET_CUSTOM_AUD2LEN: case AM_CHIPSET_CUSTOM_AUD2PER:
    case AM_CHIPSET_CUSTOM_AUD2VOL: case AM_CHIPSET_CUSTOM_AUD2DAT:
    case AM_CHIPSET_CUSTOM_AUD3LCH: case AM_CHIPSET_CUSTOM_AUD3LCL:
    case AM_CHIPSET_CUSTOM_AUD3LEN: case AM_CHIPSET_CUSTOM_AUD3PER:
    case AM_CHIPSET_CUSTOM_AUD3VOL: case AM_CHIPSET_CUSTOM_AUD3DAT: {
        unsigned index = (unsigned)reg - (unsigned)AM_CHIPSET_CUSTOM_AUD0LCH;
        unsigned channel = index / 6u;

        /*
         * R0432 (ADR-0041 Decision 2) - THE QUIESCENCE MASK'S SECOND
         * INVALIDATION SITE, and it is here, BEFORE the inner switch,
         * on purpose.
         *
         * SIX REGISTERS, NO EXCEPTIONS. AUDxDAT can take 000->010
         * inside this very write (aud_dat_write_event below), so the
         * channel's STATE changes and the bit must go; AUDxPER changes
         * the value the idle self-arc reloads, so the next colour
         * clock's arc must perform that reload exactly when the ungated
         * model would; LCH/LCL/LEN/VOL change nothing a channel in 000
         * consumes and are cleared anyway, because a rule with six
         * registers and no exceptions is the one a reader can check
         * against this case - which handles all six in one switch. The
         * cost is one extra arc evaluation per write, never one per
         * colour clock.
         *
         * BEFORE THE SWITCH, because AUDxDAT's branch RETURNS from
         * inside it (it owns its own derive_ipl call), so a clear
         * placed after the switch would miss the one register that can
         * change the state. Clearing early is always sound: a cleared
         * bit asserts nothing.
         *
         * AND THIS IS WHERE THE ATTACH DELIVERY IS CAUGHT. aud_attach
         * delivers channel x's word into channel x+1's PERIOD or VOLUME
         * latch through aud_deliver, which composes a select and calls
         * am_chipset_custom_write - ADR-0029 D5's "one spelling, three
         * writers" - so the delivery arrives HERE and clears the
         * RECEIVING channel's bit. Verified by grep, not by assumption:
         * `aud_per` and `aud_vol` have exactly one non-reset writer
         * each, the two cases below. R0432 is the first release to
         * depend on D5 for CORRECTNESS rather than for tidiness.
         *
         * The delivery's timing is what makes aud_tick's ASCENDING
         * channel order load-bearing; see aud_tick's own comment.
         *
         * R0559 (ADR-0041 Amendment A1 D5 O2) - AND THIS IS AN OBSERVATION
         * POINT OF THE DEFERRED COUNTDOWN: the write PAYS the debt, then
         * clears the horizon, and only then changes the non-quiet set. The
         * order is the design's (A1 D4, D7.5): am_chipset_aud_percnt charges
         * the debt to the channels that are non-quiet NOW, so the debt must
         * be paid by the channels that owed it before this clear makes one
         * more channel non-quiet - an observer can follow this write with no
         * audio tick in between (a Copper MOVE lands after the clock's audio
         * evaluation, and the line barrier can follow the step). Clearing
         * the horizon makes the next colour clock an evaluated one, so a
         * channel that wakes, or whose inputs changed, is evaluated at once.
         * check_audio_lazy_structure.sh (b)2 holds the order.
         */
        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet &= (uint8_t)~(uint8_t)(1u << channel);

        switch (index % 6u) {
        case 0u:
            chipset->aud_lc[channel] =
                (chipset->aud_lc[channel] & 0x0000FFFEu)
                | (((uint32_t)value << 16) & 0x00070000u);
            break;
        case 1u:
            chipset->aud_lc[channel] =
                (chipset->aud_lc[channel] & 0x00070000u)
                | ((uint32_t)value & 0x0000FFFEu);
            break;
        case 2u:
            /* AUDxLEN, in WORDS (F-AU2). Stored raw: the engine copies
             * it into the working counter at lencntrld and never reads
             * it otherwise, so a program that writes 0 and reads its
             * own copy back is not lied to - and gets the 65,536-count
             * wrap the counter's own arithmetic produces (F-17). */
            chipset->aud_len[channel] = value;
            break;
        case 3u:
            /* AUDxPER, in COLOUR CLOCKS (node00DD/00DE's own unit).
             * Stored raw for AUDxLEN's reason: the manual's "minimum
             * period is 124 color clocks" is advice about sound
             * quality, not a hardware clamp, and node00F2 says what
             * happens below it - "the two samples in the buffer
             * register will be repeated". No clamp is invented here;
             * the repetition falls out of the machine. */
            chipset->aud_per[channel] = value;
            break;
        case 4u:
            /* AUDxVOL, stored WHOLE and RAW. node0017's 65-level
             * encoding - bit 6 forces maximum output, bits 5-0 give the
             * 64 levels - is applied on the DAC side, and this release
             * has no DAC (ADR-0029 D8: the trigger for a platform audio
             * service has not fired). Storing the word whole loses
             * nothing; consuming it would invent the output path. */
            chipset->aud_vol[channel] = value;
            break;
        default: {
            /*
             * AUDxDAT - THE MACHINE'S OWN EVENT, and the release's
             * central write-path decision (ADR-0029 D5, ADR-0028 D3's
             * precedent applied a second time).
             *
             * The word lands in the holding latch first, because both
             * outcomes below read it from there. Then the event: with
             * the channel IDLE, its DMA OFF and its interrupt CLEAR,
             * Figure 5-8's 000->010 arc fires - direct mode, the same
             * machine, no special path (ADR-0029 D2's last row).
             * Otherwise the write is a holding-latch reload, which is
             * what the arcs read as their `AUDxDAT` cause.
             *
             * ALL THREE WRITERS COME THROUGH HERE: the CPU, a Copper
             * MOVE (via am_chipset_custom_write_offset), and the
             * channel's OWN DMA delivery. F-AU2 marks AUDxDAT
             * processor-writable and node00F2's machine takes the
             * arriving DMA word by the same signal, so one spelling is
             * the source's own shape rather than a convenience.
             *
             * THE DERIVATION: the 000->010 arc's action list ends in
             * AUDxIR, so a direct-mode entry changes INTREQ and the
             * presented level must be recomputed before returning. That
             * is ADR-0023 Decision 3's SECOND derivation point reached
             * by a new route, not a third point - the DMACON precedent
             * (R0409) with one difference, that this case cannot use
             * the SET/CLR tail to get there.
             */
            int entered;

            chipset->aud_dat[channel] = value;
            entered = aud_dat_write_event(chipset, channel);
            if (entered) {
                /* R0563 (ADR-0023 A2, A2.3 note site 3): the direct-mode entry is a REGISTER WRITE's change -
                 * the 000->010 arc set exactly this channel's AUDxIR, which was clear (the arc requires it) */
                ipl_note_write(chipset,
                               (uint16_t)(chipset->intreq & (uint16_t)~(uint16_t)(AM_CHIPSET_INT_AUD0 << channel)),
                               chipset->intena);
                derive_ipl(chipset);
            }
            return AM_OK;
        }
        }
        return AM_OK;
    }

    /*
     * R0416 (ADR-0031 Decisions 1 and 6) - THE DISK CONTROLLER'S FIVE
     * WRITABLE REGISTERS, in the same direct-register class, all of
     * them returning before the SET/CLR tail.
     *
     * THE TWO POINTER HALVES COMPOSE in BPLxPT's shape for the FIFTH
     * time (F-DK1): PTH bits 18:16, PTL bits 15:1, bit 0 forced 0,
     * neither half disturbing the other's bits - which is what lets a
     * long-word write to DSKPTH work through the existing two-word
     * path with no new mechanism. Unlike AUDxLC this pointer IS
     * advanced by the channel (node0192), so `dsk_pt` is both the
     * program's register and the engine's working pointer, and there
     * is no second copy of it to disagree.
     */
    case AM_CHIPSET_CUSTOM_DSKPTH:
        chipset->dsk_pt = (chipset->dsk_pt & 0x0000FFFEu)
                        | (((uint32_t)value << 16) & 0x00070000u);
        return AM_OK;
    case AM_CHIPSET_CUSTOM_DSKPTL:
        chipset->dsk_pt = (chipset->dsk_pt & 0x00070000u)
                        | ((uint32_t)value & 0x0000FFFEu);
        return AM_OK;

    case AM_CHIPSET_CUSTOM_DSKLEN: {
        /*
         * THE DOUBLE-WRITE ARMING INTERLOCK (F-DK2, node0192), and it
         * is the release's central write-path decision - the same
         * shape SPRxCTL's disarm and AUDxDAT's entry arc have, applied
         * to a third register family. The manual's own words: "The
         * hardware requires a special sequence in order to start DMA
         * to the disk. This sequence prevents accidental writes to the
         * disk. In short, the DMAEN bit in the DSKLEN register must be
         * turned on twice in order to actually enable the disk DMA
         * hardware."
         *
         * IT LIVES HERE, IN THE ONE DISPATCH, so that BOTH writers
         * carry it identically: the CPU, and a Copper MOVE reaching
         * this function through am_chipset_custom_write_offset. One
         * spelling of the interlock, whoever wrote the register
         * (ADR-0031 D6).
         *
         * THE "PREVIOUS WRITE" HAS NO FIELD OF ITS OWN, and that is
         * ADR-0031 D1's own sentence rather than a saving: the
         * previous write's DMAEN bit IS `dsk_len` bit 15, tested HERE,
         * BEFORE the new value is stored. A separate memory field
         * would be a second spelling of a value this register already
         * holds.
         *
         * WHAT EACH OUTCOME MEANS:
         *   bit 15 SET, previous bit 15 SET   -> step 4, "This actually
         *                                        starts the DMA":
         *                                        active, and LENGTH is
         *                                        latched into the
         *                                        working counter.
         *   bit 15 SET, previous bit 15 CLEAR -> step 3, the arming
         *                                        write. Stored, and
         *                                        nothing starts.
         *   bit 15 CLEAR                      -> step 2 or step 5,
         *                                        "forcing the DMA for
         *                                        the disk to be turned
         *                                        off": disarmed and
         *                                        STOPPED mid-transfer
         *                                        if one was running.
         *
         * `dsk_synced` CLEARS WITH `dsk_active` AND ONLY WITH IT
         * (ADR-0031 D1/D3): here on a disarming write, and at
         * completion. It is deliberately NOT cleared on the arming
         * write - a re-arm that never passed through a bit-15-clear
         * write has not been through the manual's sequence, and
         * inventing a clear for it would answer a question no source
         * asks.
         * [R0565 (ADR-0031 Amendment A3, RATIFIED 2026-11-22; CC-42):
         * the arming write still clears nothing, but the STARTING
         * write - bit 15 now and before, node0192 step 4, "This
         * actually starts the DMA" - clears `dsk_synced` too, a start
         * written over a running transfer included (CC-42). The match
         * that starts a WORDSYNC read (node0194, node0195) belongs to a
         * started DMA: one seen while disarmed or only armed opens
         * nothing that survives the start (Pang). DSKSYN in INTREQ is
         * unchanged (set at every match), and the gate still survives a
         * DMACON suspend.]
         */
        if ((value & AM_CHIPSET_DSKLEN_DMAEN) != 0u) {
            if ((chipset->dsk_len & AM_CHIPSET_DSKLEN_DMAEN) != 0u) {
                uint16_t length = (uint16_t)(value & AM_CHIPSET_DSKLEN_LENGTH);

                chipset->dsk_active = 1u;
                chipset->dsk_synced = 0u;   /* R0565 (ADR-0031 A3, CC-42): the starting write closes the WORDSYNC gate */
                /*
                 * R0464 (A1.2 item 5) - LENGTH 0 KEEPS ITS RATIFIED
                 * MEANING, and keeps it by arithmetic rather than by a
                 * wrap: it is latched as 65,536 outright, and every
                 * test on the counter is `> 0`. The ratified engine
                 * reached the same count by decrementing a u16 then
                 * testing for zero (F-17's AUDxLEN shape), which the
                 * FIFO's admission-time decrement can no longer spell,
                 * because a read admits words the slots have not moved
                 * yet. Both emulators dissent by finishing a LENGTH 0
                 * arm at once; that is recorded and not taken, under
                 * Manifest Sec 6.5 - no source decides it.
                 */
                chipset->dsk_lencnt = (length == 0u) ? 65536u : (uint32_t)length;
                /*
                 * R0464 (A1.2 item 3) - EVERY ARMING CLEARS THE QUEUE
                 * AND THE START FLAG, a re-arm while active included.
                 * vAmiga clears at every arm and disarm; WinUAE clears
                 * on a write re-arm while active and dissents only on a
                 * READ re-arm, where it updates the length alone. The
                 * ratified arming already re-latches the counter, so
                 * keeping words fetched against the OLD length would be
                 * the odd choice. COST, disclosed: up to three queued
                 * words are discarded and never reach RAM or the disk.
                 *
                 * NOT CLEARED HERE: `dsk_synced` (ratified, below), and
                 * [R0565 (ADR-0031 A3): `dsk_synced` IS cleared by this
                 * starting write, just above - CC-42; still not by the
                 * arming write]
                 * a word ALREADY PRESENTED by the serializer - dsk_wout,
                 * dsk_wout_valid and the clock. That word is on the
                 * wire and finishes its period; re-phasing the clock
                 * instead would cut it short and lose it.
                 */
                chipset->dsk_fifo_n = 0u;
                chipset->dsk_wstarted = 0u;
            }
        } else {
            chipset->dsk_active = 0u;
            chipset->dsk_synced = 0u;
            chipset->dsk_fifo_n = 0u;
            chipset->dsk_wstarted = 0u;
        }
        chipset->dsk_len = value;
        return AM_OK;
    }

    case AM_CHIPSET_CUSTOM_DSKDAT:
        /* "Disk DMA data write" (node0060) - the buffer, written by
         * the processor. The engine's own words reach the same field
         * directly at the slot, because in this direction the buffer
         * is what the drive boundary presents and there is no event to
         * share (the AUDxDAT case's reason for going through the write
         * path does not arise: no arc reads this register). */
        chipset->dsk_dat = value;
        return AM_OK;

    case AM_CHIPSET_CUSTOM_DSKSYNC:
        /* "Typically the DSKSYNC will be set to the magic MFM sync
         * mark value, $4489" (node0195). Stored whole: the comparison
         * is against the whole word. */
        chipset->dsk_sync = value;
        return AM_OK;

    /*
     * R0417 (ADR-0032 Decisions 2 and 6) - THE UART'S TWO WRITABLE
     * REGISTERS, in the same direct-register class, both of them
     * returning before the SET/CLR tail.
     */
    case AM_CHIPSET_CUSTOM_SERDAT:
        /*
         * THE MACHINE EVENT, and this release's write-path decision
         * (ADR-0032 D2, the AUDxDAT/DSKLEN/SPRxCTL precedents applied a
         * fourth time): "A write to this register starts transmission"
         * (node01A4). What the write does HERE is load the buffer; the
         * transmission itself starts at the shifter's next bit
         * boundary, inside ser_tick, which is the one place the move is
         * spelled - CPU and Copper MOVE therefore start a transmission
         * by exactly the same rule.
         *
         * AN ALL-ZEROS WRITE IS A DOCUMENTED NO-OP, node01A5's own
         * sentence: "if all zeros are written to this register, nothing
         * will be transmitted". It loads nothing AND RAISES NO TBE
         * EDGE - which is not a second rule but the first one's
         * consequence, since TBE fires at the buffer-to-shifter move
         * and a buffer that was never loaded never moves (m-13).
         *
         * IT IS ALSO WHY THE ZERO-IS-EMPTY CONVENTION COSTS NOTHING: a
         * word with no stop bit has nothing to transmit under either
         * reading, so the two are behaviourally indistinguishable and
         * the cheaper one is taken and labelled (ADR-0032 D1).
         *
         * R0434 (ADR-0043 D2) - THE TRANSMITTER'S QUIESCENCE BIT IS
         * CLEARED HERE, AND UNCONDITIONALLY. This case is the only
         * writer of ser_dat outside the arcs, reset and init, and
         * ser_dat is an input of the TX predicate, so the write has to
         * invalidate the flag or a word could sit in a buffer the
         * gated tick never looks at. The clear sits ABOVE the
         * all-zeros guard on purpose: an all-zeros write stores
         * nothing and, by the same token, need NOT clear the bit - but
         * a rule with no exception is the one a reader can verify, and
         * the cost of the exception-free rule is one ungated colour
         * clock in which the rest arc puts the bit straight back.
         * (That is also the one instant at which the bit is 0 while
         * its definition is true: over-approximation in the SAFE
         * direction, R0432's own shape.)
         */
        chipset->ser_quiet &= (uint8_t)~(uint8_t)0x01u;
        if (value != 0u) {
            chipset->ser_dat = value;
        }
        return AM_OK;

    case AM_CHIPSET_CUSTOM_POTGO: {
        /*
         * R0418 (ADR-0033 D2) - POTGO stores, disconnects, and DEFERS
         * START to the per-line stage.
         *
         * WHY START IS NOT HANDLED HERE, which is an architectural
         * decision and not an implementation detail: the discharge
         * window is 7 lines on NTSC and 8 on PAL (node010D), so
         * applying START needs the video standard - and this function
         * has no `timing` and can be given none. The chipset holds no
         * pointer, and Sec 15.6 gives the machine profile exactly one
         * owner, so caching `standard` here is forbidden by this
         * file's own reasoning for VPOSR. The stage consumes the bit
         * where `timing->standard` is in scope.
         *
         * CC-31: setting a channel's OUT bit disconnects the pot
         * circuitry from that pin (node018B) and stops its counter.
         * node018B is silent on the counter's fate, so the choice -
         * it holds, and does not resume until the next START - is the
         * convention, supported by node018B's own pointer from the
         * input case to "the description of the START bit in POTGO".
         */
        uint8_t i;

        /*
         * A PENDING START MUST SURVIVE THIS WRITE. The bit is
         * consumed at the next line boundary, so between the write
         * and that boundary `potgo` bit 0 is REAL STATE, and a plain
         * assignment would destroy it. The losing sequence is not
         * exotic - it is the corpus's own two idioms written back to
         * back inside one vertical blank:
         *
         *   move.w #$0001,$dff034   ; node0186's START
         *   move.w #$0500,$dff034   ; node018B's pull-up idiom for
         *                           ; the middle mouse button
         *
         * A line is ~63.5 us and those two moves cost ~40 clocks, so
         * both land before the boundary. With a plain store the
         * discharge window would never run, the counters would never
         * arm, and POTxDAT would stay stale forever.
         *
         * Carrying the bit forward loses nothing: a START in the new
         * word is already set, and a consumed one is already 0.
         * (Found by R0418's post-ratification implementation check.)
         */
        chipset->potgo = (uint16_t)(value | (uint16_t)(chipset->potgo & 1u));
        for (i = 0u; i < 4u; i++) {
            if (((value >> (9u + 2u * i)) & 1u) != 0u) {
                chipset->pot_running = (uint8_t)(chipset->pot_running & ~(uint8_t)(1u << i));
            }
        }
        return AM_OK;
    }
    case AM_CHIPSET_CUSTOM_JOYTEST: {
        /*
         * R0418 - node0039's map, verbatim:
         *   BIT#  15,14,13,12,11,10,09,08  07,06,05,04,03,02,01,00
         *   0DAT  Y7 Y6 Y5 Y4 Y3 Y2 xx xx  X7 X6 X5 X4 X3 X2 xx xx
         * Both ports at once, bits 7-2 of all four counters. The low
         * two bits are the PIN PHASE, not storage, so they survive -
         * which is why the phase invariant is preserved across a
         * JOYTEST write by construction.
         */
        uint8_t port;

        for (port = 0u; port < 2u; port++) {
            chipset->joy_cnt[port * 2u + 1u] =
                (uint8_t)((chipset->joy_cnt[port * 2u + 1u] & 0x03u)
                          | (uint8_t)((value >> 8) & 0xFCu));
            chipset->joy_cnt[port * 2u] =
                (uint8_t)((chipset->joy_cnt[port * 2u] & 0x03u)
                          | (uint8_t)(value & 0xFCu));
        }
        return AM_OK;
    }
    case AM_CHIPSET_CUSTOM_SERPER:
        /*
         * "SERPER - Serial port period and control register. Bit 15
         * LONG, bits 14-0 RATE" (node003E). Stored RAW, for DDFSTRT's
         * and AUDxPER's stated reason: the +1 that turns RATE into a
         * bit interval is applied where the value is CONSUMED - in
         * ser_bit_interval() below, the one place the rule is spelled -
         * so nothing here has to decide what a RATE of 0 means, and the
         * one-CCK-per-bit machine that results falls out of the
         * arithmetic rather than being invented.
         *
         * NO CLAMP IS APPLIED, and the absence is a decision: node01A1
         * advertises "110 bits/sec to over 1 megabit/sec" without
         * naming an illegal value, so a minimum would be a rule no
         * source states.
         */
        chipset->ser_per = value;
        return AM_OK;

    /*
     * ================================================================
     * R0426 (ADR-0036 Decision 2) - THE BLITTER'S TWENTY WRITE CASES,
     * all of them in the DIRECT-REGISTER class (they RETURN; the
     * SET/CLR protocol and the derivation tail above belong to the four
     * interrupt-family registers and to nothing else).
     *
     * WRITES LAND IMMEDIATELY, WHETHER OR NOT A BLIT IS RUNNING, and
     * that is convention C-BL6 rather than an omission. node0124 says
     * "When a blit is in progress, none of the blitter registers should
     * be written" and node005D calls the result "unpredictable results";
     * a deterministic rendering is required, and landing in the named
     * scalar - to be read by whatever step reads it next - is the one
     * with no hidden state. A BLTSIZE write while BBUSY = 1 RESTARTS the
     * blit with the new size and a fresh pipeline, by running the same
     * path a fresh start runs (also C-BL6).
     *
     * THE INDEX CROSSING HAPPENS HERE AND ONLY HERE: the register map's
     * order is C, B, A, D (F-BL1, node0060) and the model's index order
     * is A, B, C, D, so BLTCPTH writes blt_pt[2], BLTBPTH blt_pt[1],
     * BLTAPTH blt_pt[0], BLTDPTH blt_pt[3] - and the same for the four
     * modulos. Two spellings of one map is how the two would eventually
     * disagree (R0410 Alternative E), so there is exactly one.
     * ================================================================
     */
    case AM_CHIPSET_CUSTOM_BLTCON0:
        chipset->blt_con0 = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTCON1:
        chipset->blt_con1 = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTAFWM:
        chipset->blt_afwm = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTALWM:
        chipset->blt_alwm = value;
        return AM_OK;
    /*
     * THE EIGHT POINTER HALVES, in BPLxPT's exact composing shape
     * (F-BL5's own citation chain): PTH carries bits 18:16, PTL bits
     * 15:1, and the whole is MASKED with AM_CHIPSET_BPL_PT_MASK after
     * EVERY write. The width is node0020's 18-bit pointer together with
     * node011B's "On machines with 512 KB of Chip memory, the most
     * significant 13 bits are ignored" (32 - 13 = 19 address bits,
     * exactly the mask), and bit 0 goes because "Because the blitter
     * works only on words, the least significant bit of the address is
     * ignored" (node011B) and "The least significant bit of all
     * pointers and modulos is ignored" (node012D).
     *
     * THE MASK IS WHAT KEEPS THE ENGINE INSIDE CHIP RAM BY ARITHMETIC
     * rather than by a test: a 19-bit pointer cannot reach the $C00000
     * slow-RAM window, which is the ratified configuration's "invisible
     * to the custom chips" as a number.
     *
     * BLTAPTL DOUBLES AS THE LINE ACCUMULATOR (node0020: it "is used as
     * an accumulator register"), and the mask does not corrupt it for
     * the documented setup: node0129's 4dy - 2dx is even by
     * construction, so bit 0 carries nothing, and its int16 sign is bit
     * 15, untouched by a mask that clears bits 31-19 and 0. A program
     * loading an odd BLTAPTL loses bit 0 to the mask, which is the
     * pointer register's own documented behaviour (C-BL4 carries the
     * qualification).
     *
     * KICKSTART 1.3 IS THAT PROGRAM (ADR-0036 Amendment A1, A1.2): its
     * line routine uses a consistent 1x setup (2dy - dx, 2(dy - dx),
     * 2dy), so the accumulator it loads is ODD whenever dx is odd - 7
     * of the hand's 14 visible lines - and this mask drops its bit 0.
     * DECISION-NEUTRAL: an odd accumulator plus even increments is never
     * zero, so e >= 0 and e - 1 >= 0 agree at every step and no pixel
     * moves (test_blitter_line_kickstart runs the seven with the odd
     * values as the ROM writes them).
     */
    case AM_CHIPSET_CUSTOM_BLTCPTH:
        chipset->blt_pt[2] = (uint32_t)((chipset->blt_pt[2] & 0x0000FFFFu)
                                        | (uint32_t)((uint32_t)(value & 0x0007u) << 16))
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTCPTL:
        chipset->blt_pt[2] = (uint32_t)((chipset->blt_pt[2] & 0xFFFF0000u)
                                        | (uint32_t)value)
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTBPTH:
        chipset->blt_pt[1] = (uint32_t)((chipset->blt_pt[1] & 0x0000FFFFu)
                                        | (uint32_t)((uint32_t)(value & 0x0007u) << 16))
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTBPTL:
        chipset->blt_pt[1] = (uint32_t)((chipset->blt_pt[1] & 0xFFFF0000u)
                                        | (uint32_t)value)
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTAPTH:
        chipset->blt_pt[0] = (uint32_t)((chipset->blt_pt[0] & 0x0000FFFFu)
                                        | (uint32_t)((uint32_t)(value & 0x0007u) << 16))
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTAPTL:
        chipset->blt_pt[0] = (uint32_t)((chipset->blt_pt[0] & 0xFFFF0000u)
                                        | (uint32_t)value)
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTDPTH:
        chipset->blt_pt[3] = (uint32_t)((chipset->blt_pt[3] & 0x0000FFFFu)
                                        | (uint32_t)((uint32_t)(value & 0x0007u) << 16))
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTDPTL:
        chipset->blt_pt[3] = (uint32_t)((chipset->blt_pt[3] & 0xFFFF0000u)
                                        | (uint32_t)value)
                             & AM_CHIPSET_BPL_PT_MASK;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTSIZE:
        blt_start(chipset, value);
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTCMOD:
        chipset->blt_mod[2] = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTBMOD:
        chipset->blt_mod[1] = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTAMOD:
        chipset->blt_mod[0] = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTDMOD:
        chipset->blt_mod[3] = value;
        return AM_OK;
    /*
     * THE THREE DATA REGISTERS, and the two that have a shifter behave
     * differently from the one that does not (ADR-0036 D3 step 0).
     *
     * "Shifts are done on immediate data as soon as it is loaded"
     * (node012D); "The act of loading one of the data registers 'draws'
     * the data through the machine and shifts it", with the warning
     * that the count that matters is the one in force AT THE LOAD:
     * "if the last person left BSHIFT to be "4", and I load BDATA with
     * "1" and then change BSHIFT to "2", the resulting BDATA that is
     * used is "1<<4", not "1<<2"" (node011F).
     *
     * SO BOTH REGISTERS ARE WRITTEN: blt_xdat takes the value as
     * written (it is the pipeline's INPUT, and a later DMA fetch
     * overwrites it - C-BL17), and blt_x_hold takes the LOAD-TIME
     * ROTATION, which is what the minterm sees.
     *
     * C HAS NO SHIFTER (Figure 6-13 draws none), so BLTCDAT is a plain
     * store and blt_cdat is presented directly.
     *
     * THE ROTATION'S FORM IS CONVENTIONAL AND SAID TO BE (C-BL13): the
     * warning's own number "1<<4" ($0010) matches neither a rotation
     * ($1000) nor a zero-filled right shift ($0000) of $0001, so the
     * corpus fixes WHEN and not the arithmetic. The rotation is chosen
     * because it is the only form under which the LINE texture keeps
     * all sixteen bits (rotatebits.asm loads BLTBDAT with BSH = 15 and
     * needs every bit of it), and blt_rot16 is its one spelling.
     *
     * LOADS LEAVE blt_a_old / blt_b_old ALONE - also C-BL13.
     *
     * C-BL13 GOVERNS EVERY LOAD, IN BOTH MODES (ADR-0036 Amendment A1
     * narrows it by channel and consequence, not by mode): the rotation
     * below happens at the load, by the count then in force. What
     * differs is whether the loaded A value is the one a pixel USES: in
     * AREA mode A is re-derived per word (D3 step 0), and in LINE mode
     * the start bit is re-derived at BLTSIZE as rot16(blt_adat, START)
     * (C-BL20, in blt_start) - so a LINE program that writes BLTADAT
     * before BLTCON0, or not at all since its previous LINE blit
     * (Kickstart 1.3 does both), still starts at START's bit. B's
     * load-time rotation stays in force in LINE mode: it is C-BL5's
     * texture.
     */
    case AM_CHIPSET_CUSTOM_BLTCDAT:
        chipset->blt_cdat = value;
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTBDAT:
        chipset->blt_bdat = value;
        chipset->blt_b_hold =
            blt_rot16(chipset, value, (uint8_t)((chipset->blt_con1 >> 12) & 0x000Fu));
        return AM_OK;
    case AM_CHIPSET_CUSTOM_BLTADAT:
        chipset->blt_adat = value;
        chipset->blt_a_hold =
            blt_rot16(chipset, value, (uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu));
        return AM_OK;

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
    wr_before = *target;   /* R0563 (ADR-0023 A2): read before the store, noted at the tail */
    if ((value & AM_CHIPSET_INT_SETCLR) != 0u) {
        *target = (uint16_t)(*target | (uint16_t)(value & mask));
    } else {
        *target = (uint16_t)(*target & (uint16_t)~value);
    }
    /*
     * R0417 (ADR-0032 Decision 3, m-14e) - THE OVERRUN LATCH'S ONLY
     * CLEAR, and THE FIRST ENGINE-STATE WRITE THIS SHARED TAIL HAS EVER
     * CARRIED. Manifest Sec 16.3 asks for a new coupling to be named
     * rather than discovered, so it is named here.
     *
     * node01A3: OVRUN is "reset by resetting INTREQ bit 11" - and by
     * nothing else. The condition is therefore keyed on THAT BIT ALONE,
     * all three clauses load-bearing:
     *
     *   the select must be INTREQ  - INTENA and ADKCON reach this same
     *                                tail (R0409/R0413), and a write to
     *                                either of them must leave OVRUN
     *                                exactly where it was.
     *   the write must be a CLEAR  - F-II2's protocol: with bit 15 set
     *                                the write SETS bits, and setting
     *                                RBF is not resetting it.
     *   bit 11 must be in `value`  - a clear of any other bit, bit 0
     *                                (TBE) included, is a different
     *                                register field's business.
     *
     * IT IS NOT FOLDED INTO THE STORE ABOVE for a reason worth stating:
     * the store's arithmetic is F-II2's, shared by four registers, and
     * a serial-specific clause inside it would be one register's rule
     * spelled in a place three others read.
     */
    if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ
            && (value & AM_CHIPSET_INT_SETCLR) == 0u
            && (value & AM_CHIPSET_INT_RBF) != 0u) {
        chipset->ser_ovrun = 0u;
    }
    /*
     * R0432 (ADR-0041 Decision 2) - THE QUIESCENCE MASK'S FIRST
     * INVALIDATION SITE, and THE SECOND ENGINE-STATE WRITE THIS SHARED
     * TAIL HAS EVER CARRIED. Manifest Sec 16.3 asks for a new coupling
     * to be named rather than discovered, so it is named here, beside
     * the first (R0417's OVRUN clear above).
     *
     * ALL FOUR BITS, UNCONDITIONALLY - the cheap, over-approximate rule
     * ADR-0041 chose deliberately. AUDxON is DMAEN AND AUDxEN
     * (node0170) and both live in this one register, so any write of
     * either polarity can change the answer for any channel; the next
     * colour clock's arcs re-derive all four bits at their own cost of
     * one evaluation each. A channel sitting in 000 whose AUDxON has
     * just become true takes 000->001 at the next tick, and its arc
     * must run for that to happen.
     *
     * ONE CLAUSE, NOT THREE, and the difference from the OVRUN
     * precedent above is the point: node01A3 makes that clear specific
     * to a CLEAR of one named bit, so its guard is three clauses. Here
     * every DMACON write can change aud_on, and narrowing the guard
     * would invent a rule the source does not state. The SELECT clause
     * is load-bearing for the same reason it is there: INTENA, INTREQ
     * and ADKCON reach this same tail, and a write to any of them must
     * leave the mask exactly where it was (ADKCON in particular - an
     * attach bit's CONSEQUENCE for a quiescent channel arrives as a
     * PER/VOL write through the AUDx case, F-AQ5(b)).
     *
     * IT IS NOT FOLDED INTO THE STORE ABOVE, for the reason R0417 gives
     * for its own clause: that store's arithmetic is F-II2's, shared by
     * four registers.
     */
    /*
     * R0559 (ADR-0041 Amendment A1 D5 O3): the DMACON clause is an
     * observation point of the deferred countdown, for the AUDx case's
     * reason and in its order - pay, clear the horizon, then change the
     * non-quiet set (check_audio_lazy_structure.sh (b)2).
     */
    if (reg == (uint8_t)AM_CHIPSET_CUSTOM_DMACON) {
        aud_lazy_pay(chipset);
        chipset->aud_lazy_left = 0u;
        chipset->aud_quiet = 0u;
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
    /*
     * R0530 (ADR-0023 Amendment A1, interpretation I-5, A1.D2): PORTS and
     * EXTER follow the LEVEL of the CIA /IRQ lines, so an INTREQ write
     * that clears one while its line is still low is undone IN THIS
     * COLOUR CLOCK, before the derivation below - not at the next run of
     * am_chipset_tick's PORTS/EXTER block. Why here and not there
     * (Manifest 7.3): the Copper runs AFTER that block, its INTREQ MOVE
     * arrives through this function, and with the re-set left to the
     * next colour clock the interrupt poll could read the lower level for
     * one colour clock - a window that exists only through the order in
     * which the model runs its parts (Gate 2 measured 2,264 of 40,000
     * polls off level 2 that way, against none with this statement).
     *
     * THE COUPLING, NAMED (Manifest 16.3): this is a SECOND READ of
     * cia_a.irq_line and cia_b.irq_line - the first is the tick block's.
     * It stays inside the chipset, which owns the CIA-to-bit wiring
     * (14.2), reads only the public line (14.3) and writes only INTREQ
     * (15.6). The timing is a convention no source gives: R-0023-TIMING.
     * Pinned by R0530's T-LEVEL and T-COP.
     */
    if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ) {
        if (chipset->cia_a.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS); }
        if (chipset->cia_b.irq_line != 0u) { chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER); }
    }
    /*
     * R0563 (ADR-0023 Amendment A2, A2.3 note sites 1 and 2): an INTREQ or INTENA write is a REGISTER WRITE (the
     * CPU's, or a Copper MOVE's through cop_execute); its change is hidden from the 68000's samples until this
     * CCK + L (CC-41). Noted AFTER the PORTS/EXTER re-assert above, which is the chipset following the CIA lines
     * inside the write's own before/after comparison (it can only undo part of the write's effect). DMACON and
     * ADKCON reach this tail and note nothing.
     */
    if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTREQ) {
        ipl_note_write(chipset, wr_before, chipset->intena);
    } else if (reg == (uint8_t)AM_CHIPSET_CUSTOM_INTENA) {
        ipl_note_write(chipset, chipset->intreq, wr_before);
    }
    derive_ipl(chipset);
    return AM_OK;
}

/*
 * ====================================================================
 * R0411 - THE ONE DECODE TABLE (ADR-0027 Decision 4a).
 *
 * The register map, in ONE place, on the chipset's own side of the
 * boundary. Until this release it lived in am_memory.c as a switch on
 * 24-bit addresses; the Copper's MOVE needs the same map keyed by
 * REGISTER OFFSET, and a second copy of it is the two-spelling defect
 * R0396 found in the parity rule. So the table moved here and memory's
 * window router delegates to it (Manifest Sec 14.2: the map is the
 * chips', the window and the byte lanes are memory's).
 *
 * PURE: no chipset argument, no state, no failure mode but a NULL out
 * pointer. Both directions consult it, which is what makes it one
 * spelling rather than two that agree today.
 *
 * An offset that is odd, above $1FE, or simply unclaimed decodes to
 * CLASS_NONE - never masked into the nearest offset that exists. The
 * select reported with CLASS_NONE carries no meaning and callers must
 * test the class first.
 * ====================================================================
 */
am_status_t am_chipset_custom_decode(uint16_t offset, uint8_t *out_select,
                                     uint8_t *out_class)
{
    uint8_t select;
    uint8_t cls;

    if (out_select == NULL || out_class == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    switch (offset) {
    /* R0407 (ADR-0023 D2) - Paula's interrupt pair, both directions. */
    case 0x001Cu: select = AM_CHIPSET_CUSTOM_INTENAR; cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x001Eu: select = AM_CHIPSET_CUSTOM_INTREQR; cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x009Au: select = AM_CHIPSET_CUSTOM_INTENA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x009Cu: select = AM_CHIPSET_CUSTOM_INTREQ;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    /* R0409 (ADR-0025 D2/D3) - DMACON and the beam pair. The beam's own
     * class exists because its entry point needs the CLOCK as well, and
     * the clock is memory's to supply. */
    case 0x0002u: select = AM_CHIPSET_CUSTOM_DMACONR; cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x0096u: select = AM_CHIPSET_CUSTOM_DMACON;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0004u: select = AM_CHIPSET_CUSTOM_VPOSR;   cls = AM_CHIPSET_CUSTOM_CLASS_BEAM;  break;
    case 0x0006u: select = AM_CHIPSET_CUSTOM_VHPOSR;  cls = AM_CHIPSET_CUSTOM_CLASS_BEAM;  break;
    /*
     * R0410 (ADR-0026 D1) - Agnus's fetch machinery, twenty-five
     * addresses, every one of them WRITE-ONLY in F-BP1's own direction
     * column. $DFF102 BPLCON1 and $DFF104 BPLCON2 WERE ABSENT ON PURPOSE
     * from R0410 to R0426 (ADR-0026 D1): F-BP1 marks them chip column
     * D - Denise's - and nothing in the model could consume them.
     * R0427 CLAIMS BOTH (ADR-0037 D2), in the Denise block at the end of
     * this table, because den_tick now reads their scroll and priority
     * fields. The chip-column rule is unchanged; the release that
     * satisfies it arrived.
     */
    case 0x008Eu: select = AM_CHIPSET_CUSTOM_DIWSTRT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0090u: select = AM_CHIPSET_CUSTOM_DIWSTOP; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0092u: select = AM_CHIPSET_CUSTOM_DDFSTRT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0094u: select = AM_CHIPSET_CUSTOM_DDFSTOP; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0100u: select = AM_CHIPSET_CUSTOM_BPLCON0; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0108u: select = AM_CHIPSET_CUSTOM_BPL1MOD; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x010Au: select = AM_CHIPSET_CUSTOM_BPL2MOD; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00E0u: select = AM_CHIPSET_CUSTOM_BPL1PTH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00E2u: select = AM_CHIPSET_CUSTOM_BPL1PTL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00E4u: select = AM_CHIPSET_CUSTOM_BPL2PTH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00E6u: select = AM_CHIPSET_CUSTOM_BPL2PTL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00E8u: select = AM_CHIPSET_CUSTOM_BPL3PTH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00EAu: select = AM_CHIPSET_CUSTOM_BPL3PTL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00ECu: select = AM_CHIPSET_CUSTOM_BPL4PTH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00EEu: select = AM_CHIPSET_CUSTOM_BPL4PTL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00F0u: select = AM_CHIPSET_CUSTOM_BPL5PTH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00F2u: select = AM_CHIPSET_CUSTOM_BPL5PTL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00F4u: select = AM_CHIPSET_CUSTOM_BPL6PTH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00F6u: select = AM_CHIPSET_CUSTOM_BPL6PTL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0110u: select = AM_CHIPSET_CUSTOM_BPL1DAT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0112u: select = AM_CHIPSET_CUSTOM_BPL2DAT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0114u: select = AM_CHIPSET_CUSTOM_BPL3DAT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0116u: select = AM_CHIPSET_CUSTOM_BPL4DAT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0118u: select = AM_CHIPSET_CUSTOM_BPL5DAT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x011Au: select = AM_CHIPSET_CUSTOM_BPL6DAT; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    /*
     * R0411 (ADR-0027 D1) - the Copper's seven. COPINS $08C is NOT
     * among them, and that is the sourced refusal node002A licenses: it
     * is "a dummy address that is generated by the Copper", bus traffic
     * rather than a register, so it decodes to CLASS_NONE like any
     * other unclaimed offset and keeps the window's placeholder in both
     * directions.
     */
    case 0x002Eu: select = AM_CHIPSET_CUSTOM_COPCON;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0080u: select = AM_CHIPSET_CUSTOM_COP1LCH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0082u: select = AM_CHIPSET_CUSTOM_COP1LCL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0084u: select = AM_CHIPSET_CUSTOM_COP2LCH; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0086u: select = AM_CHIPSET_CUSTOM_COP2LCL; cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0088u: select = AM_CHIPSET_CUSTOM_COPJMP1; cls = AM_CHIPSET_CUSTOM_CLASS_STROBE; break;
    case 0x008Au: select = AM_CHIPSET_CUSTOM_COPJMP2; cls = AM_CHIPSET_CUSTOM_CLASS_STROBE; break;
    /*
     * R0412 (ADR-0028 D1) - the eight sprite channels' FORTY-EIGHT
     * addresses, every one of them WRITE-ONLY in F-SP2's own direction
     * column: $120-$13E the pointer halves, then per channel x at
     * stride 8 from $140, SPRxPOS / SPRxCTL / SPRxDATA / SPRxDATB.
     *
     * WHY FORTY-EIGHT EXPLICIT ROWS when the range would decode
     * arithmetically in four lines (ADR-0028's C-14, chosen rather than
     * assumed): explicit rows are THIS TABLE'S OWN IDIOM - greppable by
     * address, uniform with the forty above them, and the R0410
     * Alternative-E argument in reverse, because here the table IS the
     * spelling of the map rather than a derived copy of one. A mixed
     * table - rows for forty addresses, arithmetic for forty-eight
     * others - would be two spellings of one register map.
     *
     * The four Denise-marked columns are absent for the reason
     * BPLCON1/2 were (the chip-column rule, ADR-0028): they have no
     * Agnus writer and keep the window's placeholder until the release
     * that CONSUMES them arrives. Two of the three named here have now
     * been dispositioned: BPLCON2 IS CLAIMED at R0427 (ADR-0037 D2 -
     * den_tick reads PF2PRI) and its bits 5-0, the sprite placements,
     * ARE CONSUMED SINCE R0428 by den_sprites (ADR-0038 D2), and CLXCON
     * and CLXDAT are CLAIMED AT R0429 (ADR-0039 D2) - the rule's whole
     * Denise-side deferral list is now discharged.
     */
    case 0x0120u: select = AM_CHIPSET_CUSTOM_SPR0PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0122u: select = AM_CHIPSET_CUSTOM_SPR0PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0124u: select = AM_CHIPSET_CUSTOM_SPR1PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0126u: select = AM_CHIPSET_CUSTOM_SPR1PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0128u: select = AM_CHIPSET_CUSTOM_SPR2PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x012Au: select = AM_CHIPSET_CUSTOM_SPR2PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x012Cu: select = AM_CHIPSET_CUSTOM_SPR3PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x012Eu: select = AM_CHIPSET_CUSTOM_SPR3PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0130u: select = AM_CHIPSET_CUSTOM_SPR4PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0132u: select = AM_CHIPSET_CUSTOM_SPR4PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0134u: select = AM_CHIPSET_CUSTOM_SPR5PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0136u: select = AM_CHIPSET_CUSTOM_SPR5PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0138u: select = AM_CHIPSET_CUSTOM_SPR6PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x013Au: select = AM_CHIPSET_CUSTOM_SPR6PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x013Cu: select = AM_CHIPSET_CUSTOM_SPR7PTH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x013Eu: select = AM_CHIPSET_CUSTOM_SPR7PTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0140u: select = AM_CHIPSET_CUSTOM_SPR0POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0142u: select = AM_CHIPSET_CUSTOM_SPR0CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0144u: select = AM_CHIPSET_CUSTOM_SPR0DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0146u: select = AM_CHIPSET_CUSTOM_SPR0DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0148u: select = AM_CHIPSET_CUSTOM_SPR1POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x014Au: select = AM_CHIPSET_CUSTOM_SPR1CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x014Cu: select = AM_CHIPSET_CUSTOM_SPR1DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x014Eu: select = AM_CHIPSET_CUSTOM_SPR1DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0150u: select = AM_CHIPSET_CUSTOM_SPR2POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0152u: select = AM_CHIPSET_CUSTOM_SPR2CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0154u: select = AM_CHIPSET_CUSTOM_SPR2DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0156u: select = AM_CHIPSET_CUSTOM_SPR2DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0158u: select = AM_CHIPSET_CUSTOM_SPR3POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x015Au: select = AM_CHIPSET_CUSTOM_SPR3CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x015Cu: select = AM_CHIPSET_CUSTOM_SPR3DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x015Eu: select = AM_CHIPSET_CUSTOM_SPR3DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0160u: select = AM_CHIPSET_CUSTOM_SPR4POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0162u: select = AM_CHIPSET_CUSTOM_SPR4CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0164u: select = AM_CHIPSET_CUSTOM_SPR4DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0166u: select = AM_CHIPSET_CUSTOM_SPR4DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0168u: select = AM_CHIPSET_CUSTOM_SPR5POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x016Au: select = AM_CHIPSET_CUSTOM_SPR5CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x016Cu: select = AM_CHIPSET_CUSTOM_SPR5DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x016Eu: select = AM_CHIPSET_CUSTOM_SPR5DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0170u: select = AM_CHIPSET_CUSTOM_SPR6POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0172u: select = AM_CHIPSET_CUSTOM_SPR6CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0174u: select = AM_CHIPSET_CUSTOM_SPR6DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0176u: select = AM_CHIPSET_CUSTOM_SPR6DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0178u: select = AM_CHIPSET_CUSTOM_SPR7POS;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x017Au: select = AM_CHIPSET_CUSTOM_SPR7CTL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x017Cu: select = AM_CHIPSET_CUSTOM_SPR7DATA;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x017Eu: select = AM_CHIPSET_CUSTOM_SPR7DATB;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    /*
     * R0413 (ADR-0029 D5) - the four audio channels' TWENTY-FOUR
     * addresses plus Paula's control register in BOTH directions,
     * twenty-six rows. Per channel x at stride 16 from $0A0: AUDxLCH,
     * AUDxLCL, AUDxLEN, AUDxPER, AUDxVOL, AUDxDAT - F-AU2's own address
     * order, and all six WRITE-ONLY in the manual's own direction
     * column. ADKCON $09E is the only new write outside that block, and
     * ADKCONR $010 IS THE FIRST READ ROW THIS TABLE HAS GAINED SINCE
     * R0409 - one register in two directions, as node0012 prints it.
     *
     * TWENTY-SIX EXPLICIT ROWS, for the reason R0412's forty-eight are
     * explicit (C-14): explicit rows are this table's own idiom -
     * greppable by address, uniform with the eighty-eight above them -
     * and a mixed table, rows for some addresses and arithmetic for
     * others, would be two spellings of one register map.
     */
    case 0x00A0u: select = AM_CHIPSET_CUSTOM_AUD0LCH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00A2u: select = AM_CHIPSET_CUSTOM_AUD0LCL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00A4u: select = AM_CHIPSET_CUSTOM_AUD0LEN;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00A6u: select = AM_CHIPSET_CUSTOM_AUD0PER;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00A8u: select = AM_CHIPSET_CUSTOM_AUD0VOL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00AAu: select = AM_CHIPSET_CUSTOM_AUD0DAT;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00B0u: select = AM_CHIPSET_CUSTOM_AUD1LCH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00B2u: select = AM_CHIPSET_CUSTOM_AUD1LCL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00B4u: select = AM_CHIPSET_CUSTOM_AUD1LEN;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00B6u: select = AM_CHIPSET_CUSTOM_AUD1PER;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00B8u: select = AM_CHIPSET_CUSTOM_AUD1VOL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00BAu: select = AM_CHIPSET_CUSTOM_AUD1DAT;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00C0u: select = AM_CHIPSET_CUSTOM_AUD2LCH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00C2u: select = AM_CHIPSET_CUSTOM_AUD2LCL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00C4u: select = AM_CHIPSET_CUSTOM_AUD2LEN;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00C6u: select = AM_CHIPSET_CUSTOM_AUD2PER;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00C8u: select = AM_CHIPSET_CUSTOM_AUD2VOL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00CAu: select = AM_CHIPSET_CUSTOM_AUD2DAT;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00D0u: select = AM_CHIPSET_CUSTOM_AUD3LCH;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00D2u: select = AM_CHIPSET_CUSTOM_AUD3LCL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00D4u: select = AM_CHIPSET_CUSTOM_AUD3LEN;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00D6u: select = AM_CHIPSET_CUSTOM_AUD3PER;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00D8u: select = AM_CHIPSET_CUSTOM_AUD3VOL;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x00DAu: select = AM_CHIPSET_CUSTOM_AUD3DAT;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x009Eu: select = AM_CHIPSET_CUSTOM_ADKCON;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0010u: select = AM_CHIPSET_CUSTOM_ADKCONR;   cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    /*
     * R0416 (ADR-0031 D6) - the disk controller's SEVEN addresses,
     * node0060's own address order and direction column. Five are
     * write-only, and the two read rows are where this release is new:
     * $008 DSKDATR is the table's first ER (early-read) address, and
     * $01A DSKBYTR is the table's first READ_EFFECT row - the only
     * class in this enumeration that answers a read AND changes the
     * chip while doing it (CLXDAT $00E joins at R0429, lower in the
     * table).
     *
     * SEVEN EXPLICIT ROWS, for the reason R0412's forty-eight and
     * R0413's twenty-six are explicit (C-14): explicit rows are this
     * table's own idiom - greppable by address, uniform with the
     * hundred and fourteen above them - and a mixed table, rows for
     * some addresses and arithmetic for others, would be two spellings
     * of one register map.
     *
     * $DFF07C is NOT here and its absence is the source's: node0060
     * lists nothing at that offset. DSKSYNC sits at $07E alone.
     */
    case 0x0008u: select = AM_CHIPSET_CUSTOM_DSKDATR;   cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x001Au: select = AM_CHIPSET_CUSTOM_DSKBYTR;   cls = AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT; break;
    case 0x0020u: select = AM_CHIPSET_CUSTOM_DSKPTH;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0022u: select = AM_CHIPSET_CUSTOM_DSKPTL;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0024u: select = AM_CHIPSET_CUSTOM_DSKLEN;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x002Au: select = AM_CHIPSET_CUSTOM_VPOSW;     cls = AM_CHIPSET_CUSTOM_CLASS_BEAM_WRITE; break;   /* R0565 (ADR-0040 A1 G1): bit 15 only, routed by memory */
    case 0x0026u: select = AM_CHIPSET_CUSTOM_DSKDAT;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x007Eu: select = AM_CHIPSET_CUSTOM_DSKSYNC;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    /*
     * R0417 (ADR-0032 D6) - the UART's THREE addresses, node003D's and
     * node003E's own address order and direction column. SERDATR $018
     * is a PLAIN read row - the class DSKDATR joined one release ago,
     * and deliberately NOT the READ_EFFECT class its neighbour DSKBYTR
     * two addresses away belongs to: node01A3 puts the clearing in
     * INTREQ, so this read changes nothing (ADR-0032 D4).
     *
     * THREE EXPLICIT ROWS, for the reason R0412's forty-eight, R0413's
     * twenty-six and R0416's seven are explicit (C-14): explicit rows
     * are this table's own idiom - greppable by address, uniform with
     * the hundred and twenty-one above them - and a mixed table, rows
     * for some addresses and arithmetic for others, would be two
     * spellings of one register map.
     *
     * NO EXISTING SUITE TOUCHED ANY OF THE THREE before this release -
     * executed at Gate 2 by the reviewer with a positive-control-
     * validated probe, 134 binaries, zero hits - so these rows take
     * three offsets that were genuinely unclaimed rather than changing
     * an answer some other test depends on.
     */
    case 0x0018u: select = AM_CHIPSET_CUSTOM_SERDATR;  cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    /*
     * R0418 (ADR-0033 D5) - the seven controller-port rows. All five
     * reads are PLAIN CLASS_READ: no read side effect is documented
     * for any of them anywhere in the release's 56-node union (at
     * R0418 the corpus's only "read and clear" was CLXDAT $00E, which
     * is not ours - claimed at R0429). All seven carry node0060's `*`
     * - not writable by the
     * Copper - which cop_move_allowed already enforces for every
     * offset below $040; no new gate is needed, and the fact is
     * recorded so no test is written with a Copper MOVE.
     */
    case 0x000Au: select = AM_CHIPSET_CUSTOM_JOY0DAT;  cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x000Cu: select = AM_CHIPSET_CUSTOM_JOY1DAT;  cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x0012u: select = AM_CHIPSET_CUSTOM_POT0DAT;  cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x0014u: select = AM_CHIPSET_CUSTOM_POT1DAT;  cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x0016u: select = AM_CHIPSET_CUSTOM_POTGOR;   cls = AM_CHIPSET_CUSTOM_CLASS_READ;  break;
    case 0x0034u: select = AM_CHIPSET_CUSTOM_POTGO;    cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0036u: select = AM_CHIPSET_CUSTOM_JOYTEST;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0030u: select = AM_CHIPSET_CUSTOM_SERDAT;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0032u: select = AM_CHIPSET_CUSTOM_SERPER;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    /*
     * R0426 (ADR-0036 D2) - THE BLITTER'S TWENTY ROWS, node0060's own
     * address order and direction column: thirteen at $040-$058, four
     * modulos at $060-$066, three data registers at $070-$074. All
     * twenty are W - there is no readable blitter register anywhere in
     * the map - so no READ row joins them and a CPU read of any of them
     * keeps the window's placeholder (C-BL10, whose owner is the
     * display milestone's placeholder decision, not this release).
     *
     * TWENTY EXPLICIT ROWS, for the reason R0412's forty-eight, R0413's
     * twenty-six, R0416's seven and R0417's three are explicit (C-14).
     *
     * THREE ECS OFFSETS ARE ABSENT ON PURPOSE and their absence is the
     * Roadmap's: $05A BLTCON0L, $05C BLTSIZV, $05E BLTSIZH are ECS
     * Agnus's (F-BL12) and unassigned on OCS, so they keep the
     * accept-and-discard placeholder - which is what makes the ECS
     * extension purely additive when a Roadmap revision opens it.
     *
     * $000 BLTDDAT IS ABSENT FOR A SOURCED REASON RATHER THAN A SCOPE
     * ONE, on both paths: node0060 calls it "Blitter destination early
     * read (dummy address)" and node001C says outright it "cannot be
     * read by the micro", so it joins neither direction and CC-27 is
     * NOT extended to it.
     *
     * THE WHOLE BLOCK IS CDANG-PROTECTED FOR THE COPPER and nothing here
     * arranges that: cop_move_allowed already answers "$40 to $7E ...
     * protected by CDANG" (node0052) for every offset in this range, and
     * these rows are the first registers that range has ever had. That
     * is why ADR-0027 D7 could say the $40-$7E MOVEs "currently land
     * here, because those are the blitter's and the blitter does not
     * exist yet" - it does now, and the gate needed no change.
     */
    case 0x0040u: select = AM_CHIPSET_CUSTOM_BLTCON0;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0042u: select = AM_CHIPSET_CUSTOM_BLTCON1;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0044u: select = AM_CHIPSET_CUSTOM_BLTAFWM;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0046u: select = AM_CHIPSET_CUSTOM_BLTALWM;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0048u: select = AM_CHIPSET_CUSTOM_BLTCPTH;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x004Au: select = AM_CHIPSET_CUSTOM_BLTCPTL;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x004Cu: select = AM_CHIPSET_CUSTOM_BLTBPTH;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x004Eu: select = AM_CHIPSET_CUSTOM_BLTBPTL;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0050u: select = AM_CHIPSET_CUSTOM_BLTAPTH;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0052u: select = AM_CHIPSET_CUSTOM_BLTAPTL;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0054u: select = AM_CHIPSET_CUSTOM_BLTDPTH;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0056u: select = AM_CHIPSET_CUSTOM_BLTDPTL;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0058u: select = AM_CHIPSET_CUSTOM_BLTSIZE;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0060u: select = AM_CHIPSET_CUSTOM_BLTCMOD;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0062u: select = AM_CHIPSET_CUSTOM_BLTBMOD;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0064u: select = AM_CHIPSET_CUSTOM_BLTAMOD;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0066u: select = AM_CHIPSET_CUSTOM_BLTDMOD;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0070u: select = AM_CHIPSET_CUSTOM_BLTCDAT;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0072u: select = AM_CHIPSET_CUSTOM_BLTBDAT;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0074u: select = AM_CHIPSET_CUSTOM_BLTADAT;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    /*
     * R0427 (ADR-0037 D2) - DENISE'S PLAYFIELD, THIRTY-FOUR addresses,
     * every one of them WRITE-ONLY in node0060's own direction column:
     * BPLCON1 $102, BPLCON2 $104, and COLOR00-COLOR31 at $180-$1BE.
     *
     * THIRTY-FOUR EXPLICIT ROWS, for the reason R0412's forty-eight,
     * R0413's twenty-six and R0426's twenty are explicit (C-14):
     * explicit rows are this table's own idiom - greppable by address,
     * uniform with the hundred and seventy above them - and a mixed
     * table, rows for some addresses and arithmetic for others, would
     * be two spellings of one register map.
     *
     * THREE NEIGHBOURING OFFSETS STAY UNCLAIMED, each for its own named
     * reason: $106 BPLCON3, $1E4 DIWHIGH and $07C DENISEID are ECS
     * (F-DN1, Roadmap Sec 12) - the 8362 has none of them, and
     * node00A2's "whatever value is left over on the bus from the last
     * cycle" is exactly what a placeholder read renders. R0427 listed
     * FIVE: $098 CLXCON and $00E CLXDAT kept the placeholder "for one
     * more release and not for ever", and that release is R0429, whose
     * two rows are the block below (ADR-0039 D2).
     */
    case 0x0102u: select = AM_CHIPSET_CUSTOM_BPLCON1;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0104u: select = AM_CHIPSET_CUSTOM_BPLCON2;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0180u: select = AM_CHIPSET_CUSTOM_COLOR00;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0182u: select = AM_CHIPSET_CUSTOM_COLOR01;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0184u: select = AM_CHIPSET_CUSTOM_COLOR02;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0186u: select = AM_CHIPSET_CUSTOM_COLOR03;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0188u: select = AM_CHIPSET_CUSTOM_COLOR04;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x018Au: select = AM_CHIPSET_CUSTOM_COLOR05;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x018Cu: select = AM_CHIPSET_CUSTOM_COLOR06;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x018Eu: select = AM_CHIPSET_CUSTOM_COLOR07;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0190u: select = AM_CHIPSET_CUSTOM_COLOR08;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0192u: select = AM_CHIPSET_CUSTOM_COLOR09;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0194u: select = AM_CHIPSET_CUSTOM_COLOR10;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0196u: select = AM_CHIPSET_CUSTOM_COLOR11;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x0198u: select = AM_CHIPSET_CUSTOM_COLOR12;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x019Au: select = AM_CHIPSET_CUSTOM_COLOR13;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x019Cu: select = AM_CHIPSET_CUSTOM_COLOR14;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x019Eu: select = AM_CHIPSET_CUSTOM_COLOR15;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01A0u: select = AM_CHIPSET_CUSTOM_COLOR16;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01A2u: select = AM_CHIPSET_CUSTOM_COLOR17;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01A4u: select = AM_CHIPSET_CUSTOM_COLOR18;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01A6u: select = AM_CHIPSET_CUSTOM_COLOR19;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01A8u: select = AM_CHIPSET_CUSTOM_COLOR20;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01AAu: select = AM_CHIPSET_CUSTOM_COLOR21;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01ACu: select = AM_CHIPSET_CUSTOM_COLOR22;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01AEu: select = AM_CHIPSET_CUSTOM_COLOR23;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01B0u: select = AM_CHIPSET_CUSTOM_COLOR24;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01B2u: select = AM_CHIPSET_CUSTOM_COLOR25;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01B4u: select = AM_CHIPSET_CUSTOM_COLOR26;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01B6u: select = AM_CHIPSET_CUSTOM_COLOR27;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01B8u: select = AM_CHIPSET_CUSTOM_COLOR28;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01BAu: select = AM_CHIPSET_CUSTOM_COLOR29;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01BCu: select = AM_CHIPSET_CUSTOM_COLOR30;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x01BEu: select = AM_CHIPSET_CUSTOM_COLOR31;  cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    /*
     * R0429 (ADR-0039 D2) - COLLISION, TWO addresses, and the pair the
     * block above kept the placeholder for. node0060's own columns:
     * CLXCON `098 W D` and CLXDAT `*00E R D`.
     *
     * $00E IS THE TABLE'S SECOND READ_EFFECT ROW and the only other one
     * there will ever be from the OCS map: "This address reads (and
     * clears) the collision detection register" (node0026). The class
     * DSKBYTR created at R0416 needed no widening to take it - which is
     * the whole argument for having made it a class rather than a
     * special case.
     *
     * THE `*` ON CLXDAT'S ROW - "Address not writable by the Copper" -
     * needs no gate of its own: cop_move_allowed already refuses every
     * offset below $040 (node0052), and $00E is one of them. The fact
     * is recorded here so no test is written with a Copper MOVE to it.
     */
    case 0x0098u: select = AM_CHIPSET_CUSTOM_CLXCON;   cls = AM_CHIPSET_CUSTOM_CLASS_WRITE; break;
    case 0x000Eu: select = AM_CHIPSET_CUSTOM_CLXDAT;   cls = AM_CHIPSET_CUSTOM_CLASS_READ_EFFECT; break;
    default:
        /* Every other offset in the window is unclaimed - H-M2's
         * no-mirrors stance, expressed once. */
        select = 0u;
        cls = AM_CHIPSET_CUSTOM_CLASS_NONE;
        break;
    }
    *out_select = select;
    *out_class = cls;
    return AM_OK;
}

/*
 * THE WRITE DISPATCH BY OFFSET (ADR-0027 D4a), and BOTH writers use it:
 * the Copper's MOVE, whose destination IS an offset (IR1 bits 8-1), and
 * memory's own word-write path, which has an address and takes the
 * window offset out of it.
 *
 * WHAT VANISHES HERE, and it is the same answer for both callers: a
 * write aimed at a read-only select, at a beam select, or at an offset
 * the map does not claim does NOTHING. For the CPU that is the window's
 * placeholder, which is what it always was; for the Copper it is
 * node0052's "the rest of the registers" - and the whole $40-$7E CDANG
 * range currently lands here, because those are the blitter's and the
 * blitter does not exist yet (ADR-0027 Decision 7, stated).
 *
 * THE CDANG GATE IS NOT HERE. It is the Copper caller's, because the
 * CPU's path to a custom register was never CDANG-gated (ADR-0027 D4).
 */
am_status_t am_chipset_custom_write_offset(am_chipset_t *chipset, uint16_t offset,
                                           uint16_t value)
{
    uint8_t select = 0u;
    uint8_t cls = (uint8_t)AM_CHIPSET_CUSTOM_CLASS_NONE;

    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /* The lookup's only failure mode is a NULL out pointer, and both
     * are locals here - so the status carries no information and the
     * class it wrote is the whole answer. */
    (void)am_chipset_custom_decode(offset, &select, &cls);
    switch (cls) {
    case AM_CHIPSET_CUSTOM_CLASS_WRITE:
        return am_chipset_custom_write(chipset, select, value);
    case AM_CHIPSET_CUSTOM_CLASS_STROBE:
        /* F-CP6's programmed jump, when the Copper is the writer: "The
         * Copper can write its own location registers and strobe
         * addresses to perform programmed jumps." The written VALUE is
         * immaterial to a strobe and is not passed on. */
        return am_chipset_custom_strobe(chipset, select);
    default:
        return AM_OK;
    }
}

/*
 * THE STROBE (ADR-0027 Decision 1). F-CP6: "When you write to a Copper
 * strobe address, the Copper reloads its program counter from the
 * corresponding location register."
 *
 * The PC is masked on the way in for the reason every other pointer in
 * this file is masked after every update: an unmasked pointer walks out
 * of the 512 KB chip window, and the tick's infallibility rule depends
 * on it staying inside (am_chipset.h, AM_CHIPSET_BPL_PT_MASK - the
 * chip space's own field, reused rather than re-spelled under a second
 * name, since two spellings of one number is how the two would
 * eventually disagree).
 *
 * A strobe leaves cop_ir1/cop_ir2 alone: they are the instruction
 * register's contents, and the next FETCH1 overwrites IR1 anyway.
 */
am_status_t am_chipset_custom_strobe(am_chipset_t *chipset, uint8_t reg)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    switch (reg) {
    case AM_CHIPSET_CUSTOM_COPJMP1:
        chipset->cop_pc = chipset->cop1lc & AM_CHIPSET_BPL_PT_MASK;
        break;
    case AM_CHIPSET_CUSTOM_COPJMP2:
        chipset->cop_pc = chipset->cop2lc & AM_CHIPSET_BPL_PT_MASK;
        break;
    default:
        /* A select this entry point does not own is a caller routing
         * defect, rejected exactly as am_chipset_custom_read rejects a
         * beam select. */
        return AM_ERROR_INVALID_ARGUMENT;
    }
    chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;
    return AM_OK;
}

/*
 * R0416 (ADR-0031 Decision 6) - THE READ WITH A SIDE EFFECT, DSKBYTR
 * $01A, the FIRST register in this model with both a readable value and
 * a documented read effect. am_chipset.h carries the class's own
 * argument.
 *
 * SINCE R0429 (ADR-0039 D2) THE CLASS HAS TWO MEMBERS and this function
 * has TWO CASES: DSKBYTR's, which is node0193's Table 8-7 field by
 * field and nothing else, and CLXDAT's, which composes nothing at all
 * because the register IS the word den_collide accumulated. Both RETURN
 * THEN CLEAR, for one reason: a read that clears must still report what
 * it cleared.
 */
am_status_t am_chipset_custom_read_effect(am_chipset_t *chipset, uint8_t reg,
                                          uint16_t *out_value)
{
    uint16_t value;

    if (chipset == NULL || out_value == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    switch (reg) {
    case AM_CHIPSET_CUSTOM_DSKBYTR:
        break;      /* R0416's composition follows the switch */
    case AM_CHIPSET_CUSTOM_CLXDAT:
        /*
         * R0446 (ADR-0054 D1) - FLUSH SITE 3 OF 5: CLXDAT IS THE ONE
         * CPU-READABLE OUTPUT OF THE DENISE PIPELINE (F-DD1), so it is
         * the one read that can observe a deferred clock. The flush makes
         * the read see the bits "as of the end of the last completed
         * colour clock" exactly as ADR-0039's C-CX3 states, because every
         * pending clock IS a completed colour clock. Every custom read,
         * byte or word, reaches this path (am_memory.c's
         * custom_read_word), so no read can see a stale clxdat.
         */
        /*
         * R0429 (ADR-0039 D2) - COLLISION DATA, READ AND CLEAR.
         *
         * "This address reads (and clears) the collision detection
         * register" (node0026); "The collision data register, CLXDAT,
         * is read-only, and its contents are automatically cleared to 0
         * after it is read" (node015C). There is nothing to compose:
         * den_collide has already ORed this period's bits in, once per
         * hires period, and the stored word IS the answer.
         *
         * THE ORDER IS DSKBYT'S BELOW, for the same reason.
         */
        *out_value = chipset->clxdat;
        chipset->clxdat = 0u;
        return AM_OK;
    default:
        /* A select this entry point does not own is the CALLER's
         * routing defect and is rejected, never coerced - the same
         * contract am_chipset_custom_read states for direction and
         * am_chipset_custom_strobe for the strobe pair. The contract is
         * a TWO-CASE one since R0429, and those two cases are the
         * READ_EFFECT class's whole membership. */
        return AM_ERROR_INVALID_ARGUMENT;
    }

    value = 0x0000u;
    if (chipset->dsk_byt != 0u) {
        value = (uint16_t)(value | AM_CHIPSET_DSKBYTR_DSKBYT);
    }
    /*
     * DMAON, SRC-7's THREE-WAY AND, composed LIVE and never latched:
     * "All the various DMA bits must be true. This means the DMAEN bit
     * in DSKLEN, and the DSKEN & DMAEN bits in DMACON" (node0193's own
     * Table 8-7). node0030's Appendix A gloss prints a TWO-way mirror
     * that omits DSKEN; the chapter's dedicated table wins, because
     * "all the various DMA bits must be true" is a positive
     * completeness statement and the appendix entry is a compressed
     * one. Row; trigger: hardware evidence.
     */
    if ((chipset->dsk_len & AM_CHIPSET_DSKLEN_DMAEN) != 0u
            && (chipset->dmacon & (uint16_t)(AM_CHIPSET_DMACON_DMAEN
                                             | AM_CHIPSET_DMACON_DSKEN))
               == (uint16_t)(AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_DSKEN)) {
        value = (uint16_t)(value | AM_CHIPSET_DSKBYTR_DMAON);
    }
    if ((chipset->dsk_len & AM_CHIPSET_DSKLEN_WRITE) != 0u) {
        value = (uint16_t)(value | AM_CHIPSET_DSKBYTR_DISKWRITE);
    }
    /*
     * WORDEQUAL, M-8's rendering and DISCLOSED as such: true iff the
     * LAST FED WORD equals DSKSYNC. `dsk_dat` IS that word - every
     * arriving word loads the buffer, whether or not the transfer
     * accepts it - so the basis needs no field of its own.
     *
     * The divergence, stated where a reader will meet it: this bit is
     * STABLE BETWEEN FEEDS, while node0193 describes the hardware's as
     * true "only while the input stream matches the sync register (as
     * little as two microseconds)". Guest code could poll it reliably
     * here and fail on hardware. Row, folded into CC-25's; trigger:
     * the drive layer or hardware evidence.
     */
    if (chipset->dsk_dat == chipset->dsk_sync) {
        value = (uint16_t)(value | AM_CHIPSET_DSKBYTR_WORDEQUAL);
    }
    /* DATA, bits 7-0. Bits 11-8 are left 0: "Currently unused; don't
     * depend on read value." */
    value = (uint16_t)(value | (uint16_t)chipset->dsk_bytdata);

    /*
     * THE EFFECT, and it happens AFTER the composition for the obvious
     * reason: "DSKBYT is cleared when the DSKBYTR register is read"
     * (node0193), so the read that clears it must still report it.
     */
    chipset->dsk_byt = 0u;
    *out_value = value;
    return AM_OK;
}

/*
 * THE DRIVE BOUNDARY (R0416, ADR-0031 Decision 2) - the two entries,
 * and this release's test-injection seam in full. am_chipset.h states
 * what they are and what they are not; what follows is the mechanism.
 */
am_status_t am_chipset_disk_input(am_chipset_t *chipset, uint16_t word)
{
    int accepted;
    int matched;

    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * THE ACCEPTANCE TEST IS EVALUATED FIRST, against the sync state as
     * it stands BEFORE this word is seen - because node0195's rule is
     * about the word that FOLLOWS a match, and a rule consulting the
     * state this word is about to set would transfer the marker itself.
     *
     * node0195, AS AMENDED BY R0476 (ADR-0031 Amendment A2) AFTER THE
     * NODE WAS READ IN FULL: with WORDSYNC set, the GATE is what the
     * source describes, and it opens ONCE. Until the first match no word
     * is transferred - "no data is transferred until a word is found in
     * the input stream that matches the word in the DSKSYNC register" -
     * and the matching word that OPENS the gate is itself not
     * transferred, because "On read, DMA will start with the following
     * word from the disk". Once open, EVERY word is transferred, a
     * further match included.
     *
     * WHAT THIS REPLACES, AND WHY IT WAS WRONG. R0416 read the third
     * clause - "During disk read DMA, the controller will resync every
     * time the word match is found" - as re-applying the gate, and so
     * withheld EVERY matching word for the whole transfer. That is an
     * extension beyond the text: "resync" is word-framing alignment, and
     * the node never says a matching word is not transferred. The source
     * refutes the extension itself, one node away (node0192): "The
     * recommended method of reading from the disk is to read an entire
     * track into a buffer and then SEARCH for the sector(s) that you
     * want. Using the DSKSYNC register will guarantee WORD ALIGNMENT of
     * the data." A search of that buffer finds sector headers BY their
     * $4489 marks, so a controller that stripped them all would make the
     * manual's own recommended method impossible.
     *
     * With WORDSYNC clear nothing is discarded at all, as before.
     */
    matched = (word == chipset->dsk_sync);
    if ((chipset->adkcon & AM_CHIPSET_ADKCON_WORDSYNC) != 0u) {
        /* The gate, not a per-word marker test. `dsk_synced` is still 0
         * while the OPENING match is evaluated (it is set below, after
         * this test), which is what keeps "DMA will start with the
         * following word" exactly true. */
        accepted = (chipset->dsk_synced != 0u);
    } else {
        accepted = 1;
    }

    /*
     * THE DATA REGISTER TAKES EVERY WORD, accepted or not, and that is
     * M-6: it is the register the input stream lands in, DSKDATR and
     * WORDEQUAL both read it, and none of this is gated by arming or by
     * DMACON. R0464 leaves this path exactly as ratified.
     */
    chipset->dsk_dat = word;
    chipset->dsk_byt = 1u;
    chipset->dsk_bytdata = (uint8_t)(word & 0x00FFu);

    /*
     * R0464 (ADR-0031 Amendment A1, A1.2 item 4) - ADMISSION TO THE
     * FIFO, and it is the ONLY new thing here. A completed word ALSO
     * enters the queue when ALL of these hold: the controller is armed,
     * the direction is READ, both DMACON bits are set, WORDSYNC accepts
     * the word (the ratified test above), and words remain to admit.
     *
     * WHY GATED, when vAmiga pushes ungated and drops the oldest: a
     * gated admission keeps M-6's serializer path the ONLY ungated one
     * in the model, so no second, hidden data-carrying path exists. It
     * is WinUAE's rule (disk.cpp:4150, :4165-4169); vAmiga's is the
     * recorded dissent.
     *
     * TWO CHANGED BEHAVIOURS RIDE HERE, both disclosed in A1.7. A word
     * arriving while the controller is DISARMED is no longer marked for
     * transfer, so it no longer reaches RAM at the first slot after an
     * arming; and during a DMACON suspend arrivals are NOT admitted and
     * are lost, where ratified M-11 kept the last one in the buffer.
     *
     * THE LENGTH IS COUNTED HERE, at admission (WinUAE, :4169), which is
     * what makes admission stop by itself at the last word and lets
     * completion be "the slot that empties the queue".
     */
    if (accepted
            && chipset->dsk_active != 0u
            && (chipset->dsk_len & AM_CHIPSET_DSKLEN_WRITE) == 0u
            && (chipset->dmacon & (uint16_t)(AM_CHIPSET_DMACON_DMAEN
                                             | AM_CHIPSET_DMACON_DSKEN))
               == (uint16_t)(AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_DSKEN)
            && chipset->dsk_lencnt > 0u) {
        if (chipset->dsk_fifo_n < 3u) {
            chipset->dsk_fifo[chipset->dsk_fifo_n] = word;
            chipset->dsk_fifo_n++;
            chipset->dsk_lencnt--;
        } else if (chipset->dsk_overflows < 0xFFFFu) {
            /*
             * C-F1, DISCLOSED and SATURATING: the word is not admitted.
             * Reachable only after a DMACON suspend that covers at least
             * one disk slot while the transfer is active, at drive
             * cadences of 76 CCK per word or slower.
             */
            chipset->dsk_overflows++;
        }
    }
    if (matched) {
        /*
         * dsk_synced is set at EVERY match, whatever WORDSYNC says -
         * ADR-0031 D1's own wording ("set at the sync match") - and
         * being uniform costs nothing, because nothing reads the field
         * unless WORDSYNC is on. [R0565 (ADR-0031 A3, CC-42): a match
         * seen before the transfer STARTS no longer opens the gate for
         * it - the starting DSKLEN write clears `dsk_synced`.]
         *
         * DSKSYN IS INDEPENDENT OF WORDSYNC, and that is the whole of
         * F-DK4: "In addition, the DSKSYNC bit in INTREQ is set when
         * the input stream matches the DSKSYNC register. The DSKSYNC
         * bit in INTREQ is independent of the WORDSYNC enable"
         * (node0195). It is independent of arming and of DMACON too,
         * because this entire path is (M-6).
         *
         * THE DERIVATION: this function runs OUTSIDE am_chipset_tick -
         * its caller is the drive - so it cannot fold into the tick's
         * `changed` flag and re-derives the presented level itself. A
         * new CALLER of ADR-0023 Decision 3's second derivation point,
         * not a third point: the DMACON and AUDxDAT precedents, for
         * the third time.
         */
        chipset->dsk_synced = 1u;
        chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_DSKSYN);
        derive_ipl(chipset);
    }
    return AM_OK;
}

am_status_t am_chipset_disk_output(const am_chipset_t *chipset, uint16_t *out_word,
                                   int *out_present)
{
    if (chipset == NULL || out_word == NULL || out_present == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0464 (ADR-0031 Amendment A1, A1.2 item 6) - THE SYMMETRIC HALF IS
     * NOW A QUERY, and the `const` in the signature is the whole of the
     * change: it reports the word the serializer is PRESENTING and
     * consumes nothing. The ratified entry popped a pending word, which
     * made the DRIVE the thing that clocked the write; A1 gives the
     * controller its own serializer clock instead, so that a write
     * completes whether or not a drive is selected, spinning or loaded
     * (the ratified R0416 controller completed a write with no drive at
     * all, and both emulators run their write serializer with none).
     *
     * A PRESENTED WORD LASTS EXACTLY ONE SERIALIZER PERIOD, 112 CCK. The
     * drive's own word boundary has the same period (G2b), so exactly
     * one drive boundary falls inside each presentation whatever the
     * phase: every taken word is stored once, at contiguous positions,
     * and before DSKBLK. THE TWO PERIODS MUST STAY EQUAL (Register): a
     * drive at 110-111 CCK duplicates words, one at 113-114 drops them.
     *
     * Nothing is invented when nothing is presented: `*out_word` is left
     * untouched and `*out_present` says so - the ratified contract,
     * unchanged - rather than handing back a stale word a caller could
     * mistake for a fresh one.
     *
     * CHANGED (A1.7): the ratified entry presented a pending write word
     * even after a DISARM, with no `dsk_active` test. Under A1 a disarm
     * stops further takes; only the word already presented finishes its
     * period.
     */
    if (chipset->dsk_wout_valid != 0u) {
        *out_word = chipset->dsk_wout;
        *out_present = 1;
        return AM_OK;
    }
    *out_present = 0;
    return AM_OK;
}

am_status_t am_chipset_disk_write_state(const am_chipset_t *chipset,
                                        int *out_writing, int *out_pending)
{
    int writing;

    if (chipset == NULL || out_writing == NULL || out_pending == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * R0464 (ADR-0031 Amendment A1, A1.2 item 6) - THE THIRD BOUNDARY
     * ENTRY, and the drive layer's (R0462) whole view of whether the
     * controller is writing. A write is in progress while the transfer
     * is armed in the write direction, and it remains in progress while
     * a word is still presented after that - the last word of a
     * transfer is on the wire for its full period AFTER completion
     * cleared `dsk_active`.
     *
     * `pending` EQUALS `writing`, and that is a decision rather than a
     * coincidence: under these rules no write word can be queued while
     * `writing` is 0, because every arming and every disarm clears the
     * FIFO, completion requires it empty, and only a DSKLEN write
     * changes the direction. The output is kept separate so the drive
     * layer's writes-quiet predicate names what it relies on instead of
     * inferring it. READ words in the FIFO are never pending, so a read
     * held up by DMACON does not keep writes-quiet false.
     */
    writing = ((chipset->dsk_active != 0u
                && (chipset->dsk_len & AM_CHIPSET_DSKLEN_WRITE) != 0u)
               || chipset->dsk_wout_valid != 0u);
    *out_writing = writing;
    *out_pending = writing;
    return AM_OK;
}

/*
 * R0452 - THE DISK SENSE LINES (ADR-0055 D2/D3): the internal drive DF0,
 * present and empty, answering on CIA-A PA2-PA5 when CIA-B's SEL0*
 * selects it. am_chipset.h states the contract; this is the mechanism.
 *
 * It lives here because this module owns both CIAs (ADR-0022 D2) and the
 * derivation is BOARD WIRING between them - neither chip knows the other
 * exists. It stores nothing of its own: the answer goes into CIA-A's
 * port_a_input and is rewritten before every guest read of PRA, which is
 * what makes a stale value unobservable to the guest (D3, C-1).
 *
 * THE PIN, NOT THE LATCH (D3): SEL0* is PB3's effective level through
 * am_cia_port_b_pin - the latch only where DDRB makes PB3 an output,
 * otherwise the pull-up - so a PRB write with PB3 still an input selects
 * nothing, and a later DDRB write alone can select DF0 (D5 case 3).
 *
 * THE TABLE (D2), PA5..PA2:
 *   SEL0* = 0 (DF0 selected): the DRIVE's answer, since R0462.
 *     PA2 CHNG* - node01AA: the change latch "is set when the drive
 *       is first powered on, or whenever there is no diskette in the
 *       drive", and "A selected drive will drive this signal low whenever
 *       its internal 'disk change' latch is set". SOURCED, and it is a
 *       LATCH now rather than the constant ADR-0055 could only ship.
 *     PA3 WPRO* high - pulled low only with "a write-protected diskette
 *       installed" (node01AA). SOURCED.
 *     PA4 TK0* - low over cylinder 0 (Table 8-5). C-DK1 RETIRED at
 *       R0462: the model has a head.
 *     PA5 RDY* - low with the motor on and a diskette present; with the
 *       motor off, convention C-DK2 (extended by ADR-0061 D3.5).
 *     The ratified constant $38 is what am_bus_drive_sense_bits still
 *     returns WITH NO DRIVE ATTACHED, so a bench bus is unchanged.
 *   SEL0* = 1: 1 1 1 1 = $3C - every sense line is driven by "a selected
 *     drive"; unselected they sit at their pull-ups (node01A9's 1 kOhm;
 *     the CIA's own, ADR-0022 D1). SEL1*-SEL3* select nothing on this
 *     machine (D1: no external drives), so they are not read. THIS HALF
 *     IS STILL THE CHIPSET'S OWN and is why the entry takes a value
 *     rather than the drive writing CIA-A itself.
 *
 * FALLIBLE OPERATIONS: one - am_cia_port_a_input_bits, which cannot fail
 * on an initialized chipset's own CIA-A (am_chipset_init initializes
 * both instances, am_cia_reset re-initializes rather than clearing); its
 * status is returned as it stands. am_cia_port_b_pin is total.
 */
am_status_t am_chipset_disk_sense(am_chipset_t *chipset, uint8_t sense_bits)
{
#ifndef AM_EXT_DRIVES
    int sel0;
#endif
    uint8_t value;

    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D4.4; ADR-0055 Amendment A2; spec 5.3): the select is
     * applied by the BUS, which composes the value from every attached drive
     * whose own select is low ($3C with none, $38/$3C with no drive attached),
     * so the value is taken as it comes. The one call below is unchanged
     * (tests/check_disk_sense_structure.sh (2) and (5)).
     */
    value = sense_bits;
#else
    sel0 = am_cia_port_b_pin(&chipset->cia_b, 3u);
    /*
     * Composed into a local rather than inline in the call, and that is
     * not style: tests/check_disk_sense_structure.sh reads this call's
     * arguments from its own line and FAILS CLOSED on any nested
     * parenthesis. The literal mask it pins stays literal.
     */
    value = sel0 ? (uint8_t)0x3Cu : sense_bits;
#endif
    return am_cia_port_a_input_bits(&chipset->cia_a, 0x3Cu, value);
}

/*
 * R0462 (ADR-0061 D4.4) - THE DRIVE'S OTHER TWO BOUNDARY ENTRIES.
 * am_chipset.h states what they are; this is the mechanism, and it is
 * deliberately almost nothing: both exist so that am_drive.c reaches
 * CIA-B through a NAMED CHIPSET ENTRY rather than selecting a chip
 * internal from outside the boundary (ADR-0023 D6).
 *
 * R0467 (ADR-0061 Amendment A1): THIS QUERY IS UNCHANGED, and is now
 * called AT THE EVENTS that can move the pins rather than on every
 * colour clock. Nothing about what it answers depends on when it is
 * asked.
 *
 * THE PINS ARE READ FIVE TIMES THROUGH ONE SPELLING, am_cia_port_b_pin,
 * which is prb_read and therefore agrees with what a program reading PRB
 * would see, PBON override included (node0135). PB4-PB6 are left 0: they
 * are SEL1*-SEL3*, and on this machine they select nothing (ADR-0055
 * D1). Total, in am_cia_port_a_pin's defensive shape.
 */
uint8_t am_chipset_disk_drive_pins(const am_chipset_t *chipset)
{
    uint8_t pins = 0u;
    am_cia_t cia_b_exact;

    if (chipset == NULL || !chipset->initialized) {
#ifdef AM_EXT_DRIVES
        return 0xFFu;   /* R0570 (spec 5.1): every line at its pull-up, PB4-PB6 included - a floating read */
#else
        return 0x8Fu;   /* every line at its pull-up - a floating read */
#endif
    }
    /*
     * R0561 (ADR-0022 Amendment A1 D5 O4): the pins are read on the EXACT
     * CIA-B, a copy advanced by the deferred E ticks, without paying. PB7
     * under PBON is Timer B's output, a deferred quantity; today's callers
     * (ADR-0061 A1's events P1-P3) are exact even on the stored CIA by O3's
     * order, but the read is made robust and not dependent on the caller.
     * The status is discarded: the chipset is non-NULL here, `which` is the
     * literal 1 and the out pointer is a local, so the entry cannot refuse.
     */
    (void)am_chipset_cia_exact(chipset, 1u, &cia_b_exact);
    if (am_cia_port_b_pin(&cia_b_exact, 0u)) {
        pins = (uint8_t)(pins | 0x01u);     /* PB0 DSKSTEP*  */
    }
    if (am_cia_port_b_pin(&cia_b_exact, 1u)) {
        pins = (uint8_t)(pins | 0x02u);     /* PB1 DSKDIREC  */
    }
    if (am_cia_port_b_pin(&cia_b_exact, 2u)) {
        pins = (uint8_t)(pins | 0x04u);     /* PB2 DSKSIDE   */
    }
    if (am_cia_port_b_pin(&cia_b_exact, 3u)) {
        pins = (uint8_t)(pins | 0x08u);     /* PB3 DSKSEL0*  */
    }
#ifdef AM_EXT_DRIVES
    /* R0570 (ADR-0091 D4.5; spec 5.1): PB4-PB6, SEL1*-SEL3* (node0117: "select external 1st/2nd/3rd drive"), through the
     * same spelling - PB6 with node0135's PBON override, so DF3's live read sees what timer A drives.
     * [R0561's rebase, 2026-12-07 (ADR-0091's ADR-0022 row; ADR-0022 A1 D5 O4): read on the same EXACT copy as the
     * other five - PB6 under PBON is Timer A's output, a deferred quantity; releases/R0561_Lazy_CIA/docs/rebase_record.txt.] */
    if (am_cia_port_b_pin(&cia_b_exact, 4u)) {
        pins = (uint8_t)(pins | 0x10u);     /* PB4 DSKSEL1*  */
    }
    if (am_cia_port_b_pin(&cia_b_exact, 5u)) {
        pins = (uint8_t)(pins | 0x20u);     /* PB5 DSKSEL2*  */
    }
    if (am_cia_port_b_pin(&cia_b_exact, 6u)) {
        pins = (uint8_t)(pins | 0x40u);     /* PB6 DSKSEL3*  */
    }
#endif
    if (am_cia_port_b_pin(&cia_b_exact, 7u)) {
        pins = (uint8_t)(pins | 0x80u);     /* PB7 DSKMOTOR* */
    }
    return pins;
}

/*
 * THE INDEX PULSE, and it discharges ADR-0022 D5's FLAG-source deferral
 * for CIA-B: "INDEX* ... The 8520 can be programmed to conditionally
 * generate a level 6 interrupt to the 680x0 whenever the INDEX* input
 * goes active" (node0110 pin 22). node0132: "FLAG is a negative
 * edge-sensitive input ... Any negative transition on FLAG will set the
 * FLAG interrupt bit."
 *
 * IT RAISES NOTHING OF PAULA'S ITSELF. The ICR bit goes up inside CIA-B;
 * EXTER follows from the /IRQ level the PORTS/EXTER block of
 * am_chipset_tick already samples - one colour clock later, because that
 * block runs before the drive does.
 * Disclosed rather than hidden, and no derivation point is added here.
 */
am_status_t am_chipset_disk_index(am_chipset_t *chipset)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_cia_flag_input(&chipset->cia_b);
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
 * INTERPRETATION I-6 (LOF reads a constant 0) IS DISCHARGED AT R0431,
 * and the literal it named is gone: LOF is the master clock's FIELD
 * FLOP, read through am_timing_field_is_long in the composition below
 * (ADR-0040 D4). I-6's ratified VALUE survives as that flop's reset and
 * forced value - the non-interlaced frame IS the short field, now
 * corroborated by node0085's Table 3-13 as well as node004D - and its
 * interpretive step survives as convention C-IL3's arm. The record of
 * what I-6 said and why is ADR-0025's and ADR-0040's; the code no
 * longer needs a constant to explain, which is why this block is four
 * sentences and not thirty.
 */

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

/*
 * THE SERIAL BOUNDARY (R0417, ADR-0032 Decisions 3 and 5) - the two
 * entries, and the model's first character-stream boundary to the
 * outside world. am_chipset.h states what they are and what they are
 * not; what follows is the mechanism, which is deliberately almost
 * nothing.
 */
am_status_t am_chipset_serial_rx(am_chipset_t *chipset, int level)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /*
     * IT SETS THE PIN AND DOES NOTHING ELSE, and the emptiness is the
     * decision (ADR-0032 D3, Alternative E substantially adopted): a
     * PIN LEVEL IS STATE, not an event, so unlike am_chipset_disk_input
     * one screen above this function raises no interrupt, composes no
     * register and ADDS NO DERIVATION POINT. Everything the arriving
     * level causes - the start-edge hunt, the sampling, RBF, OVRUN -
     * happens inside ser_rx, at the colour clocks the model already
     * has, which is what keeps the receiver's timing the SERPER
     * counter's rather than the caller's calling rate.
     *
     * ANY NONZERO STORES 1, the am_memory_set_overlay convention, so a
     * caller passing a mask or a raw sample cannot smuggle a third
     * level into a two-level line.
     *
     * R0434 (ADR-0043 D2) - THE RECEIVER'S QUIESCENCE BIT IS CLEARED
     * HERE, and the paragraph above is unchanged by it. This function
     * is the only writer of ser_rxd outside reset and init - the CPU
     * cannot write it, since SERDATR's RXD bit READS it - and ser_rxd
     * is an input of the RX predicate, so the store has to invalidate
     * the flag or a pin change between two ticks could be missed. The
     * clear is not an event, raises nothing and adds no derivation
     * point: nothing outside am_chipset_t can observe it, so D3's "it
     * stores the level and does nothing else" stays true of everything
     * a caller can see. Several calls between two ticks each clear the
     * bit; the next tick's arc then compares the FINAL level with
     * ser_rx_prev, exactly as the ungated model did.
     */
    chipset->ser_rxd = (uint8_t)((level != 0) ? 1u : 0u);
    chipset->ser_quiet &= (uint8_t)~(uint8_t)0x02u;
    return AM_OK;
}

am_status_t am_chipset_pot_target(am_chipset_t *chipset, uint8_t index,
                                  uint16_t count)
{
    if (chipset == NULL || index > 3u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (count > 255u && count != AM_CHIPSET_POT_OPEN) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    if (count == AM_CHIPSET_POT_OPEN) {
        /*
         * THE CANONICALISATION (ADR-0033 D1): an open channel's target
         * is meaningless, so it is zeroed rather than left stale. Two
         * machines that differ only in a stale target would otherwise
         * compare unequal under the whole-struct memcmp while being
         * behaviourally identical.
         */
        chipset->pot_open = (uint8_t)(chipset->pot_open | (uint8_t)(1u << index));
        chipset->pot_target[index] = 0u;
    } else {
        chipset->pot_open = (uint8_t)(chipset->pot_open & ~(uint8_t)(1u << index));
        chipset->pot_target[index] = (uint8_t)count;
    }
    return AM_OK;
}

am_status_t am_chipset_pot_pins(am_chipset_t *chipset, uint8_t levels)
{
    if (chipset == NULL || levels > 0x0Fu) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    chipset->pot_pin = levels;
    return AM_OK;
}

am_status_t am_chipset_joy_pins(am_chipset_t *chipset, uint8_t port,
                                uint8_t x, uint8_t xq,
                                uint8_t y, uint8_t yq)
{
    uint8_t base;
    uint8_t axis;

    if (chipset == NULL || port > 1u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* Any nonzero stores 1 - the am_chipset_serial_rx convention, so a
     * caller passing a mask or a raw sample cannot smuggle a third
     * level into a two-level line and corrupt `direct ^ quad`. */
    base = (uint8_t)(port * 4u);
    chipset->joy_pins = (uint8_t)(chipset->joy_pins & ~(uint8_t)(0x0Fu << base));
    chipset->joy_pins = (uint8_t)(chipset->joy_pins
        | (uint8_t)(((x  != 0u) ? 1u : 0u) << (base + 0u))
        | (uint8_t)(((xq != 0u) ? 1u : 0u) << (base + 1u))
        | (uint8_t)(((y  != 0u) ? 1u : 0u) << (base + 2u))
        | (uint8_t)(((yq != 0u) ? 1u : 0u) << (base + 3u)));

    /*
     * THE STEP HAPPENS HERE (ADR-0033 D3). Four branches, and the
     * invariant `joy_cnt[i] & 3 == joy_phase(i)` holds after every one
     * of them, for every input, at every instant - which is what makes
     * a stored previous phase unnecessary: `q` IS the previous phase.
     */
    for (axis = 0u; axis < 2u; axis++) {
        uint8_t i = (uint8_t)(port * 2u + axis);
        uint8_t p = joy_phase(chipset, i);
        uint8_t q = (uint8_t)(chipset->joy_cnt[i] & 0x03u);
        uint8_t d = (uint8_t)((p - q) & 0x03u);

        if (d == 1u) {
            chipset->joy_cnt[i]++;          /* wraps; node0181 */
        } else if (d == 3u) {
            chipset->joy_cnt[i]--;          /* wraps; node0181 */
        } else if (d == 2u) {
            /*
             * CC-35, and the silence is narrower than it looks. A
             * diagonal press closes two adjacent switches (node0183),
             * and two of the four diagonals change BOTH pins of one
             * pair. node0038's table shows a pair's two pins entering
             * Denise on OPPOSITE clock phases ("M0V at CCK" against
             * "M0V at CCK*"), so hardware never sees them change at
             * once: the event decomposes into two single-pin steps,
             * net +/-2, never 0. The sources fix the MAGNITUDE and
             * leave only the sample ORDER, and the rule below always
             * lands on one of the two physically realisable results.
             * The low two bits follow the pins ALWAYS - node0038 says
             * they report the pins - so only the upper six holding
             * still is conventional.
             */
            chipset->joy_cnt[i] = (uint8_t)((chipset->joy_cnt[i] & 0xFCu) | p);
        }
        /* d == 0: the pins did not move. */
    }
    return AM_OK;
}

/*
 * R0471 (ADR-0055 Amendment A1, ratified 2026-09-19) - THE FIRE BUTTONS.
 *
 * THE SECOND NAMED CALLER OF am_cia_port_a_input_bits, and the one D5
 * wrote its structural clause in anticipation of: "(m-5: the HAL includes
 * am_cia.h, and a future fire-button driver would write PA6/PA7)". That
 * driver is this release, so the fence is amended deliberately rather than
 * routed around.
 *
 * THE MASK IS A LITERAL AT THE CALL, never forwarded from a parameter.
 * check_disk_sense_structure.sh reads each call's arguments from its own
 * line and fails closed on anything it cannot read that way - by design,
 * so that the two callers stay pinned to their two disjoint masks: the
 * disk derivation to 0x3Cu, which keeps PA0, PA1, PA6 and PA7 out of its
 * reach, and this one to 0xC0u, which keeps it out of the disk's.
 *
 * Active low: node0183, "A 0 here indicates the switch is closed". PA6 is
 * port 0 and PA7 is port 1 - five witnesses, against node010C's prose,
 * which contradicts its own Figure E-1.
 */
am_status_t am_chipset_fire_pins(am_chipset_t *chipset, uint8_t value)
{
    if (chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    value = (uint8_t)(value & 0xC0u);
    return am_cia_port_a_input_bits(&chipset->cia_a, 0xC0u, value);
}

int am_chipset_serial_tx(const am_chipset_t *chipset)
{
    if (chipset == NULL || !chipset->initialized) {
        /*
         * A defensive read of a line nobody is driving, never a crash
         * path - am_cia_port_a_pin's own sentence, applied to the other
         * end of the machine. MARK is the level an undriven serial line
         * idles at, and it is also what `ser_tsr`'s reset posture
         * produces, so an absent chipset and a quiet one agree.
         */
        return 1;
    }
    /*
     * UARTBRK IS A MASK ON THIS PIN AND NOTHING ELSE (ADR-0032 D2).
     * node0012's own words are "Forces a UART break (clears TXD) if
     * true" - a statement about the OUTPUT LINE - so the shifter
     * underneath keeps shifting, and releasing the bit resumes the
     * shifter's own level at whatever bit it has reached by then. A
     * break that stopped the shifter would be a break the transmitter
     * could not recover from without a reload, which no source
     * describes.
     */
    if ((chipset->adkcon & AM_CHIPSET_ADKCON_UARTBRK) != 0u) {
        return 0;
    }
    /*
     * THE PIN IS BIT 0 OF THE SHIFT REGISTER - node01A4's
     * "bit-shifted-out position", read directly. At rest `ser_tsr` is
     * $0001, so this returns 1: the MARK idle level, with no separate
     * idle case to keep in step.
     */
    return (int)(chipset->ser_tsr & 1u);
}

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
    case AM_CHIPSET_CUSTOM_VPOSR: {
        int field_is_long = 0;
        am_status_t field_status;

        /*
         * F-AG7 / F-AG16, composed: LOF(15) : chip ID(14-8) : 0(7-1) :
         * V8(0). Bit 0 is the line counter's ninth bit, which "allows
         * PAL line counts (313) to appear in PAL versions of the Amiga"
         * - and SINCE R0431 that gloss is load-bearing rather than
         * theoretical: a long PAL field HAS a line 312, whose low byte
         * is 56, and V8 is the only bit that tells it from line 56.
         *
         * LOF COMES FROM THE MASTER CLOCK'S FIELD FLOP (ADR-0040 D4),
         * through the query rather than the struct field, so that `lof`
         * has a public reader on the production path and is not a
         * hidden flag (ADR-0013's own pre-commitment). The status is
         * propagated because this function already propagates its own;
         * it can fail only on a NULL or uninitialized clock, and both
         * are rejected above.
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
        field_status = am_timing_field_is_long(timing, &field_is_long);
        if (field_status != AM_OK) {
            return field_status;
        }
        chip_id = (timing->standard == AM_TIMING_STANDARD_NTSC)
                      ? (uint16_t)AM_CHIPSET_VPOSR_CHIP_ID_NTSC
                      : (uint16_t)AM_CHIPSET_VPOSR_CHIP_ID_PAL;
        *out_value = (uint16_t)(((uint16_t)(field_is_long ? 1u : 0u) << 15)
                                | (uint16_t)(chip_id << 8)
                                | (uint16_t)((timing->vpos >> 8) & 0x0001u));
        return AM_OK;
    }
    default:
        /* A select this entry point does not own - including all four of
         * R0407's - is a caller routing defect, rejected exactly as
         * am_chipset_custom_read rejects a beam select. */
        return AM_ERROR_INVALID_ARGUMENT;
    }
}

/*
 * ====================================================================
 * R0410 - THE BITPLANE FETCH ENGINE (ADR-0026 Decisions 2, 3 and 5).
 *
 * Agnus's first real piece of work. What it produces is a CLAIM on a
 * colour clock, a word in a latch, and a pointer that has moved - the
 * only observables R0410 itself asserted, because there was no Denise
 * then. SINCE R0427 THE PIXELS ARE den_tick'S (ADR-0037): this engine's
 * plane-1 landing calls den_load, which is why the one line below that
 * does so is here at all, and everything downstream of the latch -
 * serializing, the delay tap, the colour lookup - belongs to the
 * Denise block at the end of this file, not to this one.
 * ====================================================================
 */

/*
 * THE HARDWARE CLAMP (F-BP9, node0085, verbatim): "Strictly speaking,
 * the hardware sets a rightmost limit to DDFSTOP of ($D8) and a
 * leftmost limit to DDFSTRT of ($18)."
 *
 * It is not only fidelity. The clamp is what BOUNDS THE BUS'S DENIAL
 * LOOP: a clamped window always ends by $DF (lores) or $DB (hires), so
 * [R0565 (ADR-0026 Amendment A3): "ends by $DF in either mode" - at a
 * clamped hires stop of $D8 the unit after the stop is fetched and the
 * window ends at $E0; $DF < $E2 and hpos $00-$17 are not reached, so
 * the argument holds as written]
 * hpos $00-$17's twelve even slots are CPU-eligible on every line no
 * matter what a program writes into the two registers. Without it a
 * pathological DDF pair could deny the 68000 an entire line, and the
 * arbiter's new consultation would have no upper bound at all.
 */
#define AM_CHIPSET_DDF_MIN 0x0018u
#define AM_CHIPSET_DDF_MAX 0x00D8u

/*
 * THE PLANE-PER-CELL PATTERNS - Figures 6-11 and 6-12's own cells
 * (F-BP12, node012B), transcribed as DATA because the pattern IS the
 * source's presentation (Alternative E rejected a 227-entry per-CCK
 * table: it would be derived from this anyway and would hide the phase
 * anchor).
 *
 * Lores repeats every 8 CCK. The ODD cells carry planes 4, 2, 3, 1 -
 * which is why a display of four planes or fewer "rides slots the 68000
 * never had" and steals nothing. The EVEN cells 2 and 6 carry planes 6
 * and 5 - which is the theft, and exactly what "if there are more than
 * four bitplanes, bitplane DMA will begin to steal cycles from the
 * 68000" (F-BP3) means, located. Figure 6-11's own `+` and `*` axis
 * marks sit on those four even cells, `+` on the two free ones and `*`
 * on the two that carry a plane - the source's own visual statement of
 * the parity reading.
 *
 * Hires repeats every 4 CCK and every cell carries a plane, so four
 * hires planes claim the window's whole span: the lockout, and
 * node012B's "160 time slots" for that case.
 */
static const uint8_t k_bpl_cell_plane_lores[8] = { 0u, 4u, 6u, 2u, 0u, 3u, 5u, 1u };
static const uint8_t k_bpl_cell_plane_hires[4] = { 4u, 2u, 3u, 1u };

/*
 * Does the ACTIVE PATTERN give this plane a cell at all?
 *
 * Derived from the tables above rather than written as "plane <= 4 in
 * hires", so the pattern has ONE spelling: if a figure's cells ever
 * change, this answer changes with them instead of silently disagreeing
 * with them. The modulo boundary is its only caller, at most six times
 * per line.
 */
static int bpl_plane_has_cell(uint8_t plane, int hires)
{
    unsigned i;

    if (hires) {
        for (i = 0u; i < 4u; i++) {
            if (k_bpl_cell_plane_hires[i] == plane) {
                return 1;
            }
        }
        return 0;
    }
    for (i = 0u; i < 8u; i++) {
        if (k_bpl_cell_plane_lores[i] == plane) {
            return 1;
        }
    }
    return 0;
}

typedef struct bpl_window {
    uint16_t start;   /* first CCK of the first unit, masked AND clamped */
    uint16_t end;     /* one past the last CCK the window covers */
    uint16_t unit;    /* 8 CCK lores, 4 CCK hires */
    int      valid;   /* 0 when the window is inverted after clamping */
} bpl_window_t;

/*
 * THE DDF -> COLOUR-CLOCK MAPPING, AND THE ONLY PLACE IT IS SPELLED.
 *
 * Four facts, each with its own source, composed in this order:
 *
 *  1. THE MASK IS HARDWARE, not a recommendation (F-BP8, node0092
 *     verbatim): "Bits 7-2 - pixel position H8-H3 (bit H3 only respected
 *     in Hires Mode.)" - so lores keeps bits 7-3 ($F8) and hires bits
 *     7-2 ($FC), and the register value read as an 8-bit number IS the
 *     colour-clock index (corroborated by node002C's own standard-value
 *     table: $28/$30/$38/$40 and $C8/$D0/$D8).
 *  2. THE CLAMP IS HARDWARE (F-BP9): start >= $18, stop <= $D8.
 *  3. THE UNITS ARE 8 CCK LORES AND 4 CCK HIRES. F-BP2 states the
 *     lengths outright - "a programming resolution of 16 pixels (8
 *     clocks in low resolution mode, 4 clocks in high resolution mode)"
 *     - and its LEAD ASYMMETRY pins both the lengths AND the phase
 *     anchor: display start minus DDFSTRT is 8.5 colour clocks in lores
 *     and 4.5 in hires, i.e. ONE UNIT PLUS HALF A CLOCK IN EACH MODE.
 *     Any other anchor breaks that relation. The anchor is nonetheless
 *     a LABELLED INFERENCE, not a transcription (ADR-0026 D3), and the
 *     `+`/`*` marks corroborate its parity rather than proving it.
 *  4. THE LAST UNIT IS THE ONE STARTING AT THE CLAMPED STOP, plus - IN
 *     HIRES ONLY - one further unit, suppressed when it would start
 *     past the $D8 clamp. This is what makes F-BP9's "only one word is
 *     fetched at this limit" MECHANICAL rather than a named exception:
 *     at stop $D8 the pair's second unit would start at $DC, so it does
 *     not happen; at stop $D4 it starts at $D8 and does.
 *     [R0565 (ADR-0026 Amendment A3, RATIFIED 2026-11-22, his Q4 a):
 *     EXCEPT WHEN THE MASKED-CLAMPED DDFSTOP ITSELF IS $D8 - then the
 *     further unit IS fetched, at $DC, and the window ends at $E0:
 *     node0072's "DDFSTRT = DDFSTOP - (4 * (word count - 2)) for high
 *     resolution", 44 words at $30/$D8 (Lionheart) and 50 at $18/$D8.
 *     node0085's "only one word is fetched at this limit" is the
 *     recorded dissent, R-DDF-D8. A stop of $D4-$D7 that A1's rounding
 *     lands on $D8 keeps the suppression ($38/$D4 = 41).]
 *
 * TWO PROPERTIES THIS COMPUTATION HAS, both load-bearing elsewhere:
 *
 *   THE EVEN ANCHOR. $F8 and $FC both clear bit 0, and both clamp
 *   bounds are even, so `start` is ALWAYS EVEN - which makes cell
 *   parity equal hpos parity. The entire theft model rests on that, by
 *   construction rather than by observation.
 *
 *   NO TRUNCATION. $F8 makes start and stop multiples of 8 and $FC
 *   multiples of 4, and both clamp bounds ($18 and $D8) are multiples
 *   of 8 - so (stop - start) is always an exact multiple of the unit,
 *   in either mode, and "the last unit is the one starting at stop"
 *   never has a partial-unit case to decide.
 *
 * The rule is checked against SEVEN cases in the design's Sec 4 and
 * reproduced by the acceptance suite's group 5, including the two the
 * earlier revisions of this rule got wrong (hires $3C/$D0 = 39 and the
 * AHRM's own hires scroll $38/$D4 = 41).
 */
static bpl_window_t bpl_ddf_window(const am_chipset_t *chipset, int hires)
{
    bpl_window_t w;
    uint16_t mask = hires ? 0x00FCu : 0x00F8u;
    uint16_t start = (uint16_t)(chipset->ddfstrt & mask & 0x00FFu);
    uint16_t stop = (uint16_t)(chipset->ddfstop & mask & 0x00FFu);
    uint16_t clamped_stop;
    uint16_t last;

    w.unit = hires ? 4u : 8u;
    if (start < AM_CHIPSET_DDF_MIN) {
        start = AM_CHIPSET_DDF_MIN;
    }
    if (stop > AM_CHIPSET_DDF_MAX) {
        stop = AM_CHIPSET_DDF_MAX;
    }
    clamped_stop = stop;   /* R0565 (ADR-0026 A3): the masked-clamped stop, before A1's rounding */
    w.start = start;
    if (stop < start) {
        /* CONVENTION CC-15, re-scoped to the genuine residue: a window
         * INVERTED AFTER CLAMPING claims nothing. Deterministic, and
         * numbered rather than left to fall out of the arithmetic. */
        w.end = start;
        w.valid = 0;
        return w;
    }
    /*
     * R0465, ADR-0026 AMENDMENT A1 (RATIFIED 2026-09-17): THE STOP IS
     * FIRST ROUNDED UP TO THE DDFSTRT-ANCHORED 8-CCK BLOCK GRID, unless
     * the rounded stop would pass the $D8 clamp, in which case it
     * stands unrounded. Fact 4 above then runs on that stop, unchanged.
     * [R0565 (ADR-0026 A3): fact 4 runs on it with A3's one clause - the
     * further hires unit is also fetched when the CLAMPED stop (kept
     * below as clamped_stop, before this rounding) is $D8.]
     *
     * IT IS PLACED HERE, AFTER CC-15's RETURN, AND THE ORDER IS THE
     * RULE: an INVERTED window is never rounded, because rounding one
     * would pull it back into validity and claim colour clocks CC-15
     * says it must not. (A1's condition C-1, raised by two of the four
     * blind Gate 2 attempts.)
     *
     * THE LORES NO-OP NEEDS NO `hires` TEST, and deliberately has none:
     * $F8 makes both masked values multiples of 8 and both clamp bounds
     * are multiples of 8, so in lores (stop - start) is ALREADY a
     * multiple of 8 and the round-up returns it unchanged. The
     * arithmetic states that property instead of a mode test asserting
     * it.
     */
    {
        uint16_t rounded = (uint16_t)(start + (((stop - start) + 7u) & 0xFFF8u));

        if (rounded <= AM_CHIPSET_DDF_MAX) {
            stop = rounded;
        }
    }
    last = stop;
    /* R0565 (ADR-0026 A3): the further hires unit, suppressed past the $D8
     * clamp except at a masked-clamped stop of $D8 itself (node0072's
     * formula; node0085 the dissent). There the rounding never moved the
     * stop ($D8 is on the grid, or the rounding would pass $D8), so
     * stop == clamped_stop == $D8 and last is $DC. */
    /* ADR-0026 A3, addendum D-A3.1 (A3.2) (R0565 Gate 4; RATIFIED by
     * Francesco 2026-11-22, "a: ratifico (Recommended)"): THE NEW MACHINE
     * WRITES D's CLAUSE IN AN EQUIVALENT FORM, ON PURPOSE. The spec's
     * "stop + unit <= $D8 || clamped_stop == $D8" is written here as
     * "stop + unit <= $D8 + unit * (clamped_stop == $D8)". The two are the
     * same function: stop is at most $D8 at this point, so with a clamped
     * stop of $D8 both are true, and otherwise both read stop + unit <= $D8.
     * Checked exhaustively: every DDFSTRT and DDFSTOP from 0 to 1023, in both
     * modes, gives the same window (R0565 tests/host/check_d_addendum_equiv.sh,
     * 0 of 2,097,152 differ). The reason is not behaviour. With the spec's
     * text the board compiler (GCC 15.2.1, -O3, LTO) lays out the inlined
     * per-colour-clock function (enter_one_cck.part.0) differently, the audio
     * arcs placed behind cop_tick and spr_tick, and on Spooky Town rule L
     * failed at t = 10 (-9,905 us, boot 1 of R0565's sitting); this text gives
     * back R0563's sat layout there. That the layout costs the time is
     * INFERRED, not established (R0565 docs/gate4/t10_investigation.md). The
     * Frozen Reference keeps the spec's text; check_r0565_twins.sh declares
     * this one substitution. */
    if (hires && (uint16_t)(stop + w.unit) <= (uint16_t)(AM_CHIPSET_DDF_MAX + (uint16_t)((clamped_stop == AM_CHIPSET_DDF_MAX) * w.unit))) {
        last = (uint16_t)(stop + w.unit);
    }
    w.end = (uint16_t)(last + w.unit);
    w.valid = 1;
    return w;
}

/*
 * THE VERTICAL GATE (ADR-0026 D1). node002C: "the vertical bitplane DMA
 * timing is identical to the display windows", so DIWSTRT/DIWSTOP's
 * vertical halves gate the fetch and no separate register exists.
 *
 * VSTART is DIWSTRT bits 15-8, eight bits, 0..255. VSTOP is DIWSTOP
 * bits 15-8 plus THE COMPLEMENT RULE (F-BP7, node0071): "the hardware
 * ... forcing the MSB of the stop position to be the complement of the
 * next MSB" - so V8 is the complement of V7, which is what lets the
 * historical PAL pair $2C81/$2CC1 mean lines 44..299 (V half $2C, bit 7
 * clear, V8 forced to 1 -> 256 + 44 = 300) while NTSC's $2C81/$F4C1
 * means 44..243 (V half $F4, bit 7 set, V8 forced to 0 -> 244). Both
 * give the standards' own line counts, which is the check on the rule.
 */
static int bpl_vertical_open(const am_chipset_t *chipset, uint16_t vpos)
{
    /* R0518 (ADR-0066 D2, D7 check 6): ONE spelling of node0071's rule,
     * shared with Denise's process - the bus side reads its live copy of
     * DIWSTRT/DIWSTOP, Denise her private image, through the same function */
    return am_den_vertical_open(chipset->diwstrt, chipset->diwstop, vpos);
}

/*
 * ONE COLOUR CLOCK OF BITPLANE DMA.
 *
 * THE FIVE-STEP GATE, cheapest first (ADR-0026 D2):
 *   1. DMAEN and BPLEN both set - evaluated AT EACH SLOT, which is the
 *      whole of the answer to CC-13's question: a mid-line disable
 *      stops the NEXT fetch, takes back nothing, and leaves the
 *      pointers where they stand. Deterministic, per-CCK, and the only
 *      reading a per-CCK tick can honestly give.
 *   2. BPU is neither 0 nor 7. BPU=000 shows "only a background colour"
 *      and BPU=111 is "Value not used" (F-BP4) - CONVENTION CC-14
 *      renders the second like the first, and clamp-to-6 was weighed
 *      and rejected because it invents a seventh-plane rule the sources
 *      refuse.
 *      [R0556 / ADR-0026 Amendment A2, RATIFIED 2026-11-08: CC-14
 *      RE-DECIDED. In LORES, BPU=111 fetches as BPU=4 - the remap at the
 *      head of bpl_tick below, so the gate, the plane test and the
 *      modulo boundary all read 4: planes 5 and 6 take no slot, their
 *      pointers do not advance and no modulo is added to them. In HIRES
 *      it still fetches nothing (this gate). Read per slot from the live
 *      BPLCON0, so mid-line 6 -> 7 stops planes 5 and 6 at the next
 *      slot, 7 -> 6 starts them, 7 lores -> hires stops every plane.
 *      Clamp-to-6 stays rejected. Base: Francesco's "1.si" on one
 *      original-hardware photograph (ECS Agnus, the EHB case), the
 *      WinUAE/vAmiga hypothesis and Spooky Town's intent (A2.1); OCS =
 *      ECS, the frozen pointers and modulo of planes 5 and 6 and the
 *      mid-line edges are recorded hypotheses.]
 *   3. The vertical window is open.
 *   4. hpos is inside the clamped-masked horizontal window, computed
 *      from the registers AS THEY ARE THIS COLOUR CLOCK.
 *   5. This cell carries a plane, and that plane is within the count.
 *
 * THE MODULO BOUNDARY, and its two settled edges (ADR-0026 D2):
 *
 *   It fires at the first colour clock where a fetch is outstanding and
 *   the window is NOT active - which in the ordinary case is the clock
 *   after the last unit, i.e. F-BP11's "when the end-of-line condition
 *   is reached (DEFINED BY THE DATA-FETCH REGISTER, DDFSTOP) the modulo
 *   is added to the bitplane pointers". Not the line wrap: the span
 *   from there to the wrap is the hardware's own pointer-reload window,
 *   which is what the Copper will use.
 *
 *   (i)  IT IS EVALUATED INDEPENDENTLY OF THE ENABLE GATE. The enables
 *        gate FETCHING; the boundary is the window's own geometry. A
 *        mid-line disable therefore does not swallow a pending add.
 *   (ii) UNDER MID-LINE REWRITES IT MAY FIRE MORE THAN ONCE PER LINE -
 *        a DDF or HIRES write that moves the window's edge behind hpos
 *        fires it at the very next clock. Deterministic, per-CCK
 *        honest, and BPLxPT reflects every add: stated as the
 *        observable it is rather than smoothed away.
 *
 *   THE PLANE GATE IS MODE-AWARE: the modulo goes to the planes the
 *   ACTIVE PATTERN gives a cell AND whose number is within BPU. A bare
 *   `plane <= bpu` would drift planes 5 and 6's pointers by a modulo
 *   per line in HIRES, where the pattern has no cell for them and not
 *   one word is ever fetched into them - CONVENTION CC-16, covering
 *   hires with BPU=5 or 6, which is unsourced hardware territory.
 *
 *   THE LINE-WRAP DISJUNCT (`hpos == 0`) IS A BACKSTOP, AND IT IS
 *   DEFENSIVE AND UNREACHABLE. Proof, both modes: the $D8 clamp puts
 *   the last unit's start at $D8 at the latest, so the window ends by
 *   $DB in hires (4-CCK unit) and $DF in lores (8-CCK unit) - both
 *   [R0565 (ADR-0026 A3): "$DF in either mode" - a clamped hires stop
 *   of $D8 fetches its further unit at $DC and the window ends at $E0]
 *   short of the 227/228-CCK line, so the ordinary clause above has
 *   always fired long before hpos reaches 0 again. It is kept as
 *   defence and NAMED as unreachable (Manifest Sec 7.2), not presented
 *   as a rule the hardware has.
 *
 * `bpl_claimed` is cleared here, at the head, and set only on a claim -
 * so the arbiter's predicate always describes THIS colour clock.
 */
static void bpl_tick(am_chipset_t *chipset, const struct am_timing *timing,
                     const struct am_memory *storage)
{
    int hires = (chipset->bplcon0 & AM_CHIPSET_BPLCON0_HIRES) != 0u;
    uint8_t bpu = (uint8_t)((chipset->bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);
    uint16_t hpos = timing->hpos;
    bpl_window_t w;
    int in_window;
    int gate_open;

    /* R0556 / ADR-0026 Amendment A2 (CC-14 re-decided, see step 2 above):
     * lores BPU = 7 fetches as BPU = 4 - every later use of `bpu` in this
     * function (the gate, the plane test, the modulo boundary) reads 4.
     * Hires BPU = 7 is untouched: the gate below still shuts it. */
    if (bpu == 7u && !hires) {
        bpu = 4u;
    }
    chipset->bpl_claimed = 0u;

    gate_open = ((chipset->dmacon & (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_BPLEN))
                     == (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_BPLEN))
                && bpu != 0u && bpu != 7u
                && bpl_vertical_open(chipset, timing->vpos);

    /*
     * THE QUIET COLOUR CLOCK, which is the overwhelming majority of
     * them: with the gate shut and no fetch outstanding, neither the
     * window computation nor the boundary can do anything, and this
     * early return is EXACTLY equivalent to running both. It is what
     * keeps the idle cost of this release to the three tests above.
     */
    if (!gate_open && chipset->bpl_fetched == 0u) {
        return;
    }

    w = bpl_ddf_window(chipset, hires);
    in_window = w.valid && hpos >= w.start && hpos < w.end;

    if (gate_open && in_window && storage != NULL) {
        uint16_t cell = (uint16_t)((hpos - w.start) & (uint16_t)(w.unit - 1u));
        uint8_t plane = hires ? k_bpl_cell_plane_hires[cell]
                              : k_bpl_cell_plane_lores[cell];

        if (plane != 0u && plane <= bpu) {
            uint16_t word = 0u;

            /*
             * The one call on this path, and the status is discarded on
             * a STRUCTURAL argument rather than a hopeful one: the
             * pointer is masked to AM_CHIPSET_BPL_PT_MASK after every
             * update, so it is inside the 512 KB chip window by
             * construction; `storage` is non-NULL by the test above and
             * initialized because the only wiring site is
             * am_machine_init. The accessor has no other failure mode.
             * Were it ever to fail, `word` stays $0000 and the latch
             * takes that - no invented datum, and the colour clock is
             * not lost, which is what the tick-path infallibility rule
             * requires.
             *
             * OVERLAY-BLIND, by design: am_memory_storage_read16 never
             * consults OVL (ADR-0016 U10). That is CORRECT for a DMA
             * participant - the overlay is a processor-address-space
             * decode property, and Agnus fetches physical chip RAM.
             */
            (void)am_memory_storage_read16(storage, chipset->bpl_pt[plane - 1u], &word);
            chipset->bpl_dat[plane - 1u] = word;
            if (plane == 1u) {
                /*
                 * R0427 (ADR-0037 D3 step 0 / D6) - THE PARALLEL-TO-
                 * SERIAL TRIGGER, and the SECOND of its exactly two
                 * call sites (the other is the BPL1DAT case of
                 * am_chipset_custom_write).
                 *
                 * F-DN5, node0023: "The parallel-to-serial conversion is
                 * triggered whenever bitplane #1 is written, indicating
                 * the completion of all bitplanes for that word (16
                 * pixels)." Plane 1 is the LAST cell of every fetch unit
                 * in both frozen tables above (F-BP12), so this landing
                 * IS the sentence's event, and by then planes 2-6 hold
                 * this unit's words.
                 *
                 * A DIRECT CALL AND NOT A FLAG, argued in ADR-0037 D6
                 * because it is this project's first: every other
                 * inter-engine fact travels through a recorded scalar
                 * (bpl_claimed, cop_claimed, dma_slot_taken) that a
                 * later reader consults, but a per-colour-clock flag
                 * would MERGE a DMA landing and a same-colour-clock
                 * Copper MOVE to BPL1DAT into one load, and node0023
                 * triggers a conversion on EACH write (C-DN7). This
                 * call carries an event, not a fact.
                 *
                 * R0446 (ADR-0054 D1) - AND SINCE THE DEFERRAL IT IS
                 * LOGGED RATHER THAN EXECUTED, which is D2's whole
                 * precondition: a landing that flushed would end every
                 * quiet run at the first fetch of the line.
                 *
                 * The index is THE PENDING CLOCK THE LANDING PRECEDES -
                 * this clock's den_tick is appended after bpl_tick, in
                 * the same tick, by the engine order coupling (a) the
                 * header names - and the payload is the six words
                 * bpl_dat holds NOW, so the replay converts exactly what
                 * this landing saw even though later landings will have
                 * overwritten bpl_dat by then.
                 *
                 * WHICHEVER OF THE LOG OR THE CLOCK APPEND FIRST OBSERVES
                 * AN EMPTY RUN SETS ITS ORIGIN. Two landings cannot both
                 * precede one appended clock: there is one plane-1
                 * landing per colour clock, and any two clocks are
                 * separated by an append unless hpos 0 intervened, which
                 * flushes.
                 *
                 * ON OVERFLOW - the 50th landing of a line the DDF clamps
                 * to at most 49 - the run is flushed and the landing
                 * [R0565 (ADR-0026 A3): at most 50 - $18/$D8 hires
                 * lands 50 times, ending at $E0; 64 still covers it]
                 * loads directly. Still exact; see the header for why 64
                 * is not a load-bearing constant.
                 */
                den_record_landing(chipset);   /* R0518 (ADR-0066 D1 (b)) */
            }
            chipset->bpl_pt[plane - 1u] =
                (uint32_t)(chipset->bpl_pt[plane - 1u] + 2u) & AM_CHIPSET_BPL_PT_MASK;
            chipset->bpl_fetched = 1u;
            chipset->bpl_claimed = 1u;
        }
    }

    if (chipset->bpl_fetched != 0u && (!in_window || hpos == 0u)) {
        uint8_t plane;

        for (plane = 1u; plane <= 6u; plane++) {
            int16_t modulo;

            if (!bpl_plane_has_cell(plane, hires) || plane > bpu) {
                continue;
            }
            /* F-BP1: BPL1MOD for the odd planes, BPL2MOD for the even
             * ones - "odd/even planes separately". Re-masked after the
             * add, exactly as the increment is: a negative modulo
             * underflows uint32 and would otherwise point at ROM. */
            modulo = ((plane & 1u) != 0u) ? chipset->bpl1mod : chipset->bpl2mod;
            chipset->bpl_pt[plane - 1u] =
                (uint32_t)(chipset->bpl_pt[plane - 1u] + (uint32_t)(int32_t)modulo)
                & AM_CHIPSET_BPL_PT_MASK;
        }
        chipset->bpl_fetched = 0u;
    }
}

/*
 * ====================================================================
 * R0411 - THE COPPER (ADR-0027 Decisions 3, 4 and 5).
 *
 * The machine's first GUEST-PROGRAMMABLE agent: three instructions, two
 * words each, fetched from chip RAM through the same threaded view the
 * bitplane engine reads (R0410's argument, consumed unchanged). It runs
 * AFTER bpl_tick in the tick, and that ordering is a CONTRACT rather
 * than an accident - see cop_tick's own note.
 * ====================================================================
 */

/*
 * THE COMPARISON, AND ITS MASK - the release's single most contested
 * line, and revision 1 got it wrong (Gate 2's first grave blocker).
 *
 *   mask   = $8000 | (IR2 & $7F00) | (IR2 & $FE)
 *   beam   = ((vpos & $FF) << 8) | (hpos & $FE)
 *   target = (IR1 & $FF00) | (IR1 & $FE)
 *   satisfied  iff  (beam & mask) >= (target & mask)
 *
 * BIT 15 OF THE MASK IS FORCED, and four primary passages make it
 * unmaskable rather than one: node002A, "Note that the V7 comparison
 * cannot be masked"; node005A, "you can not mask the most significant
 * bit in WAIT or SKIP instructions"; node004E, "Bits 14-1 are normally
 * set to all 1s" - a FOURTEEN-bit enable field; and node005F's own
 * encoding table, where IR1 bit 15 is VP7 and IR2 bit 15 is BFD, so no
 * VE7 exists to clear. The manual's own listings are the arithmetic
 * check: with bit 15 forced, `DC.W $9601,$FF00` waits for line 150 as
 * node0054 says; without it, for line 22 (F-CP10).
 *
 * BIT 0 IS NEVER COMPARED ON EITHER SIDE, and that is structural, not
 * masked: IR1 bit 0 is the WAIT/SKIP flag, IR2 bit 0 the SKIP flag, and
 * the beam has no H0 to offer - "the least significant bit is not used
 * in the comparison" (node004C), the register's own resolution being
 * one colour clock.
 *
 * V8 IS NOT COMPARABLE, and it is SOURCED rather than a limitation of
 * this model: "line 256 will appear as a zero in the comparison"
 * (node004B), the vertical counter offering "only eight bits of
 * resolution" (node004D). A WAIT for line 44 is therefore satisfied at
 * line 300 as well, on the 8-bit wrap.
 *
 * The comparison is ONE unsigned >= over a 16-bit composite -
 * node005A's if-and-only-if rule on the maskable bits, plus node004B's
 * "equal to (or greater than)".
 */
static int cop_condition_met(const am_chipset_t *chipset,
                             const struct am_timing *timing)
{
    uint16_t mask = (uint16_t)(0x8000u
                               | (uint16_t)(chipset->cop_ir2 & 0x7F00u)
                               | (uint16_t)(chipset->cop_ir2 & 0x00FEu));
    uint16_t beam = (uint16_t)(((uint16_t)(timing->vpos & 0x00FFu) << 8)
                               | (uint16_t)(timing->hpos & 0x00FEu));
    uint16_t target = (uint16_t)((uint16_t)(chipset->cop_ir1 & 0xFF00u)
                                 | (uint16_t)(chipset->cop_ir1 & 0x00FEu));

    return (uint16_t)(beam & mask) >= (uint16_t)(target & mask);
}

/*
 * THE BLITTER-FINISHED GATE (R0426, ADR-0036 Decision 8), the OTHER half
 * of a WAIT's and a SKIP's condition.
 *
 * IR2 bit 15 is BFD, "not part of the beam counter comparison mask"
 * (node0059/node005A) precisely because it is not a beam question at
 * all: with BFD = 0 the Copper additionally waits for the blitter to
 * finish, and with BFD = 1 it does not. ONE RULE FOR WAIT AND SKIP
 * ALIKE - convention C-BL7 - because node0059 names the bit for the
 * SKIP word and then cross-references node005D's definition rather than
 * giving a second one.
 *
 * IT READS `blt_busy` AS OF THE CURRENT COLOUR CLOCK, and cop_tick runs
 * BEFORE blt_tick, so a blit that ends in colour clock c releases a
 * waiting Copper in c+1. That is a one-colour-clock ordering
 * consequence of ADR-0036 D6's engine order, recorded rather than tuned,
 * and the acceptance suite asserts it as an exact count.
 *
 * BEFORE R0426 THIS FUNCTION WOULD HAVE BEEN VACUOUS: with no blitter,
 * blitter-finished was always true (interpretation I-7's own BBUSY = 0),
 * which is why ADR-0027 could defer the bit's semantics without changing
 * an observable - and why C-15 holds now for a machine that never blits.
 */
static int cop_blitter_gate(const am_chipset_t *chipset)
{
    return ((chipset->cop_ir2 & 0x8000u) != 0u) || (chipset->blt_busy == 0u);
}

/*
 * THE CDANG GATE - convention SRC-2, resolved on node0052's ranges:
 * "The registers that the Copper can always affect are numbered $80
 * through $FF inclusive. Those it cannot affect at all are numbered $00
 * to $3E inclusive. ... The rest of the registers, from $40 to $7E, are
 * protected by ... CDANG."
 *
 * TWO THINGS ARE RECORDED RATHER THAN SILENTLY SMOOTHED. First, the
 * printed CEILING "$FF" is contradicted by the manual's own sample list
 * (node0054 MOVEs to BPLCON0 $100 and COLOR00 $180 with CDANG never
 * set), so the working reading is "$80 and above" - stated, because
 * reading a source against itself is exactly what Sec 7.2 asks to be
 * visible. Second, node004A prints a different set of ranges entirely
 * ($10/$20); it is the recorded dissent, thinner and at odds with
 * Appendix B's layout, and node00AC prints a third ($03E-$07E) whose
 * subtext is ECS. Discharge: hardware evidence.
 *
 * COPCON'S OWN ADDRESS $02E IS INSIDE THE NEVER RANGE - the source's
 * own irony, and an observable: a Copper list cannot grant itself
 * CDANG.
 */
static int cop_move_allowed(const am_chipset_t *chipset, uint16_t offset)
{
    if (offset >= 0x0080u) {
        return 1;
    }
    if (offset >= 0x0040u) {
        return (chipset->copcon & AM_CHIPSET_COPCON_CDANG) != 0u;
    }
    return 0;
}

/*
 * DECODE AND EXECUTE, at IR2 time - the only place the three
 * instructions differ.
 *
 * F-CP2/F-CP4: IR1 bit 0 = 0 is MOVE; with it set, IR2 bit 0 chooses
 * WAIT (0) or SKIP (1).
 *
 * A REFUSED MOVE HALTS THE COPPER - convention CC-18', R0458 (ADR-0027
 * Amendment A1, ratified 2026-09-11), replacing CC-18 ("suppressed, and
 * the Copper continues"). The primary sources are silent on what follows
 * a refused MOVE: node0052 gates the write, node0057 names the
 * documented stops without saying "only". Kickstart 1.3 points COP2LC
 * at a list whose first pair is a MOVE to $000 (copinit + $A0) and boots
 * cleanly on the machine; under CC-18 the Copper walked 68 KB of chip RAM
 * per frame and executed garbage (the green HAM frame, the $780/$380
 * bands). WinUAE and vAmiga halt too (secondary, pinned commits in the
 * ADR). The halted Copper leaves only at the vertical-blank reload or a
 * CPU access to COPJMP1/2; a halted Copper executes nothing, so it cannot
 * strobe itself. Discharge: a Copper bus trace on an OCS A500.
 *
 * A REFUSED MOVE STILL COSTS ITS TWO SLOTS, which is not an implementation
 * convenience: node002A's own cycle note - "RD = RAM data moved by MOVE
 * instruction at IR2 time directly from RAM to the address given by the
 * DA field" - makes the fetch and the write ONE cycle, so the gate can
 * block the destination and never the cycle. Both slots are claimed by
 * the fetches above before this function is reached.
 *
 * ADVANCE-THEN-COMMIT, stated because a self-strobe depends on it: the
 * PC has already advanced past both words and the state is settled to
 * FETCH1 BEFORE the write is dispatched, so a MOVE to COPJMP1/2 - the
 * documented programmed-jump idiom (F-CP6) - leaves the reloaded PC
 * standing and the next fetch comes from the NEW list.
 */
static void cop_execute(am_chipset_t *chipset, const struct am_timing *timing)
{
    if ((chipset->cop_ir1 & 0x0001u) == 0u) {
        /* MOVE: the destination is IR1's DA8-1 field, a register offset
         * in the $000-$1FE window (F-CP2). */
        uint16_t offset = (uint16_t)(chipset->cop_ir1 & 0x01FEu);

        if (!cop_move_allowed(chipset, offset)) {
            chipset->cop_state = (uint8_t)AM_CHIPSET_COP_HALTED;   /* CC-18' (R0458) */
            return;
        }
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;
        (void)am_chipset_custom_write_offset(chipset, offset, chipset->cop_ir2);
        return;
    }
    if ((chipset->cop_ir2 & 0x0001u) == 0u) {
        /* WAIT: off the bus from here until the comparison is satisfied
         * (F-CP3, "While waiting, the Copper is off the bus and not
         * using memory cycles"). */
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_WAITING;
        return;
    }
    /*
     * SKIP: the same comparison, evaluated ONCE, now (F-CP4). The skip
     * distance is exactly one instruction - four bytes - because every
     * Copper instruction is two words (F-CP1).
     *
     * R0426 (ADR-0036 D8) - BFD NOW GATES THE SKIP EXACTLY AS IT GATES
     * THE WAIT, one rule and no special case (convention C-BL7). The
     * note this comment used to carry - "BFD has no effect this release
     * ... the blitter release owns its real semantics" - retires here,
     * and so does ADR-0027's matching sentence (that ADR is annotated in
     * place).
     *
     * The uniform reading is the sourced one: node0059 names bit 15 "The
     * blitter-finished-disable bit" for the SKIP word and
     * cross-references "Using the Copper with the Blitter", node005D's
     * definition, rather than defining a second meaning. Trigger for
     * C-BL7: a source or a trace distinguishing SKIP's BFD from WAIT's.
     */
    /* R0505 (C-CP-A2): NOT evaluated here. The comparison is made three
     * Copper cycles after IR2, in cop_tick's SKIP_CMP state; `timing` is
     * consulted there. State of the Art's per-line loops exit on a SKIP
     * whose IR2 lands at hpos 4 with a target of hpos 8: the hardware
     * skips (compares at hpos 10), a compare at the fetch did not. */
    (void)timing;
    chipset->cop_state = (uint8_t)AM_CHIPSET_COP_SKIP_IDLE1;
}

/*
 * ONE COLOUR CLOCK OF COPPER.
 *
 * THE ORDER INSIDE, and every step of it is a decision:
 *
 *  1. `cop_claimed` is cleared at the head, so the arbiter's predicate
 *     always describes THIS colour clock - bpl_claimed's own pattern.
 *
 *  2. THE VERTICAL-BLANK RELOAD, UNCONDITIONAL and ahead of the enable
 *     gate. "COP1LC is automatically used at the beginning of each
 *     vertical blank time" (node002A), and the INSTANT is sourced:
 *     node0169 puts line 0 at the start of vertical blank, which is the
 *     frame wrap this tick already observes for VERTB. It re-arms a
 *     WAITING Copper, which is the stop idiom's own release mechanism
 *     (F-CP7), and it runs whatever DMACON holds because the beam
 *     counter is not one of the channels DMAEN enables. node0050's
 *     "end of vertical blanking" sentence is the recorded outlier,
 *     reconciled by node005B: that restart is a SOFTWARE act by the
 *     graphics interrupt handler.
 *
 *     THE RELOAD IS NOT A BUS CYCLE - it is an internal transfer - so
 *     the same colour clock's slot is still the Copper's to fetch from,
 *     and the frame's first FETCH1 lands at hpos 0 when nothing else
 *     claims it. Stated rather than left to be inferred.
 *
 *  3. The enable gate, one mask test: DMAEN and COPEN both set (F-AG5's
 *     Table 7-6; node0057 names COPEN as one of only two ways to stop a
 *     Copper). Evaluated AT EACH SLOT, exactly as the fetch engine's
 *     is - a mid-line disable stops the next cycle and takes nothing
 *     back.
 *
 *  4. WAITING IS OFF THE BUS (F-CP3): its comparison runs every colour
 *     clock, free, claiming nothing. On satisfaction the state becomes
 *     WAKEUP and execution FALLS THROUGH to the slot test below, which
 *     is ADR-0027 D4's "the wake-up claims the first eligible slot AT
 *     OR AFTER satisfaction" - and at-or-after is usually AT, because
 *     the composite can only change at an even hpos (it is built from
 *     `hpos & $FE`, and vpos changes at hpos 0), so the satisfying edge
 *     always lands on a slot of the Copper's own class.
 *
 *  5. THE SLOT RULE (ADR-0027 D3, the F-13 resolution applied whole):
 *     an EVEN hpos not already claimed by a bitplane cell. Even,
 *     because Figure 6-9's open boxes are labelled "Slots available for
 *     Blitter, Copper and 68000" and the 68000's class is the even one
 *     (F-6); because node012B locks "the 68000 (as well as the blitter
 *     or Copper)" out together under a hires display; and because
 *     node002A's "needs (and has) priority over only the blitter and
 *     microprocessor" is vacuous unless they compete for the same
 *     slots. node0048's "odd memory cycles" sentence - printed twice,
 *     near-verbatim in node002A - is F-13's recorded outlier, ruled
 *     against whole. Bitplane-first, because display DMA outranks the
 *     Copper (F-AG1) and bpl_tick has already recorded its claim for
 *     this colour clock.
 *
 *  6. THE WAKE-UP CYCLE: one claimed slot, no storage access - F-CP1's
 *     "it takes one extra memory cycle to wake up", confirmed a real
 *     bus cycle by node002A's statement that the Copper puts COPINS on
 *     the address bus every cycle it has.
 *
 *  7. THE FETCHES: one word per claimed slot, PC advanced and masked
 *     after each. A NULL storage view fetches NOTHING AND CLAIMS
 *     NOTHING - bpl_tick's own bench posture, and the answer is
 *     CPU-timing-visible, so it is stated rather than left to a crash.
 *
 * THE PLACEMENT AFTER bpl_tick IS A CONTRACT: a Copper MOVE to a fetch
 * register at colour clock N is first seen by the fetch engine at N+1.
 * That is deterministic and it is where the hardware's own write lands
 * (node002A: the MOVE's data reaches its destination at IR2 time). The
 * INTREQ MOVE needs no such note: it reuses am_chipset_custom_write's
 * existing derive_ipl tail, so ADR-0023 Decision 3's "exactly two
 * derivation points" survives this release untouched - a new caller,
 * not a new point.
 *
 * INFALLIBLE, like everything else on this path: the only call that can
 * fail is am_memory_storage_read16, and the pointer handed to it is
 * masked to AM_CHIPSET_BPL_PT_MASK - inside the 512 KB chip window by
 * construction - on a view this function has already tested for NULL.
 * Were it ever to fail, `word` stays $0000 and the instruction register
 * takes that: no invented datum, and the colour clock is not lost.
 */
static void cop_tick(am_chipset_t *chipset, const struct am_timing *timing,
                     const struct am_memory *storage)
{
    uint16_t word = 0u;

    chipset->cop_claimed = 0u;

    if (timing->hpos == 0u && timing->vpos == 0u) {
        chipset->cop_pc = chipset->cop1lc & AM_CHIPSET_BPL_PT_MASK;
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;
    }

    if ((chipset->dmacon & (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_COPEN))
            != (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_COPEN)) {
        return;
    }

    /* R0458 (ADR-0027 A1, CC-18'): a halted Copper is off the bus - no
     * slot claim, no fetch, no compare. Tested AFTER the VB reload above,
     * which (with a CPU strobe) is its only exit. */
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_HALTED) {
        return;
    }

    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_WAITING) {
        /* R0426 (ADR-0036 D8): the beam comparison AND the
         * blitter-finished gate. `cop_ir2` is retained state, so BFD is
         * available at every re-test without a scalar of its own. */
        if (!cop_condition_met(chipset, timing) || !cop_blitter_gate(chipset)) {
            return;
        }
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_WAKEUP;
    }

    /* The slot rule. AM_SLOT_CPU_ELIGIBLE is the parity rule's one
     * spelling (R0396); the Copper consults it because it shares that
     * class, not because it is the CPU. */
    if (!AM_SLOT_CPU_ELIGIBLE(timing->hpos) || chipset->bpl_claimed != 0u) {
        return;
    }

    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_WAKEUP) {
        chipset->cop_claimed = 1u;
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;
        return;
    }
    /* R0505 (C-CP-A2): the SKIP's two idle cycles and its comparison cycle.
     * Each needs a free even slot (the eligibility test above) and claims
     * nothing - "free cycle needed, cycle not allocated". IR1 follows on
     * the next eligible slot. */
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_SKIP_IDLE1) {
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_SKIP_IDLE2;
        return;
    }
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_SKIP_IDLE2) {
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_SKIP_CMP;
        return;
    }
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_SKIP_CMP) {
        if (cop_condition_met(chipset, timing) && cop_blitter_gate(chipset)) {
            /* R0585 (ADR-0027 A2, CC-50): a taken SKIP does not step over a
             * MOVE the Copper may not write. The PC stays at that MOVE; it is
             * fetched (its two slots are spent) and refused by cop_execute,
             * which halts the Copper (CC-18'). */
            uint16_t next = 0u;

            if (storage != NULL) {
                (void)am_memory_storage_read16(storage, chipset->cop_pc, &next);
            }
            if (storage == NULL || (next & 0x0001u) != 0u
                    || cop_move_allowed(chipset, (uint16_t)(next & 0x01FEu))) {
                chipset->cop_pc = (uint32_t)(chipset->cop_pc + 4u) & AM_CHIPSET_BPL_PT_MASK;
            }
        }
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH1;
        return;
    }

    if (storage == NULL) {
        return;
    }

    (void)am_memory_storage_read16(storage, chipset->cop_pc, &word);
    chipset->cop_pc = (uint32_t)(chipset->cop_pc + 2u) & AM_CHIPSET_BPL_PT_MASK;
    chipset->cop_claimed = 1u;
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_FETCH1) {
        chipset->cop_ir1 = word;
        chipset->cop_state = (uint8_t)AM_CHIPSET_COP_FETCH2;
        return;
    }
    chipset->cop_ir2 = word;
    cop_execute(chipset, timing);
}

/*
 * ====================================================================
 * R0412 - THE EIGHT SPRITE CHANNELS (ADR-0028 Decisions 2 and 4).
 *
 * The machine's FIRST FIXED-GRID DMA client. Unlike the bitplane engine
 * and the Copper, these channels claim nothing and deny nobody: their
 * slots are the sixteen ODD positions of $18-$37, which the 68000 never
 * had (F-6) and the Copper does not share (F-CP11). The traffic runs
 * one way - the bitplane engine denies THEM (F-BP12) - which is why
 * this release touches neither am_bus.c nor the arbiter.
 *
 * What this engine produces is a word in POS, CTL, DATA or DATB, a
 * pointer that has moved, an armed flag that has flipped, and a state
 * that has advanced - the only observables R0412 asserted. SINCE R0428
 * THOSE WORDS BECOME PIXELS (ADR-0038), and they do so at the other end
 * of this file: den_sprites compares HSTART against the beam's lores
 * position, dumps spr_data/spr_datb into the two converters at a match
 * and merges the winning colour into the Display Representation.
 * NOTHING HERE CHANGED FOR IT - not one line - because the division is
 * the hardware's own: node0060 gives these registers columns A and D,
 * so this engine writes Agnus's half and reads their VERTICAL
 * comparison, while Denise reads their HORIZONTAL one. The deferral is
 * discharged; the engine is what it was.
 * ====================================================================
 */

/*
 * THE SLOT MAP, IN ONE SPELLING (interpretation I-9).
 *
 * Sprite n owns slot A = $15 + 4n and slot B = $17 + 4n, n = 0..7 -
 * sprite 0 at ($15,$17) through sprite 7 at ($31,$33), which is exactly
 * the sixteen odd positions R0395's frozen grid classes
 * AM_SLOT_CLASS_SPRITE.
 *
 * (R0426, ADR-0036 D11, Gate 2 attempt-2 condition C5: this paragraph
 * still read "$19 + 4n ... sprite 7 at ($35,$37)" - R0413's
 * pre-re-anchor spelling, contradicted since R0414 by the two constants
 * seven lines below and by ADR-0030. Comment only, no behaviour. It is
 * corrected HERE, inside a release that would otherwise not touch it,
 * for one specific reason: R0426 is the first release whose model
 * DEPENDS on $35/$37 being open, and a Gate 3 implementer reading the
 * prose first would have been misled - Manifest Sec 7.2.) Two words per channel per line and no more
 * (F-SP1, node012B's "16 cycles for sprite DMA (2 words per channel)";
 * F-SP8's reuse rule is the manual's own corroboration - a blank line
 * is needed between two usages "because only two DMA cycles per
 * horizontal scan line are allotted to each of the eight channels").
 *
 * ARITHMETIC, NOT A TABLE, for R0410 Alternative E's reason: a
 * sixteen-entry table would be derived from this closed form anyway,
 * and two spellings of one map is how the two would eventually
 * disagree. The acceptance suite asserts all sixteen positions against
 * am_chipset_slot_class, so the formula and the frozen grid cannot part
 * company silently.
 *
 * WHICH CHANNEL GETS WHICH PAIR is interpretation I-9, not a reading:
 * Figure 6-9's resolution never showed the individual indices (H-5),
 * so the region and the count are sourced and the ASSIGNMENT - sprite 0
 * lowest, sprite 7 highest - is corroborated (node0089's DDFSTRT $30
 * disables sprite 7, the TOP of the region, not sprite 0; audio's own
 * "channels 0-3 in order") rather than transcribed. Row at freeze; it
 * carries SRC-1's migrated residual, and if it ever inverts the steal
 * table and CC-21's demonstration move with it.
 *
 * Returns 1 when `hpos` is a sprite slot, with the channel in
 * *out_channel and *out_slot_b set for the pair's SECOND word.
 */
#define AM_CHIPSET_SPR_SLOT_FIRST 0x0015u   /* sprite 0's slot A (Figure 6-9 as read, ADR-0030) */
#define AM_CHIPSET_SPR_SLOT_LAST  0x0033u   /* sprite 7's slot B - $35/$37 are FREE */

/*
 * R0557 (ADR-0028 Amendment A1, RATIFIED by Francesco 2026-11-10 - "R0557: S1a a, S1b a, S1c a, S2 a, S3" then "S3 b"): CC-21 REV 2,
 * THE LINE OF A FIELD'S FIRST SPRITE CONTROL FETCH. The pointer-update interval of the vertical blank "starts at line 0 and ends at
 * line 20 for NTSC or line 25 for PAL" (node0169), and node00BE tells a program to rewrite the sprite pointers in it; the first
 * control fetch is on the line at which that interval ends: 25 on PAL, 20 on NTSC (S3 b: one rule, two constants). The two numbers
 * are the manual's; that the fetch is AT the interval's end and not at the line after it is a convention (hypothesis-grade: the
 * demo's intent bound 25..43 and WinUAE/vAmiga, counted as one hypothesis; A1.2). Its discharge trigger stands: a primary statement
 * of the fetch-start line, or hardware evidence.
 */
#define AM_CHIPSET_SPR_CTRL_LINE_PAL  25u
#define AM_CHIPSET_SPR_CTRL_LINE_NTSC 20u

static int spr_slot_owner(uint16_t hpos, unsigned *out_channel, int *out_slot_b)
{
    uint16_t delta;

    if (hpos < AM_CHIPSET_SPR_SLOT_FIRST || hpos > AM_CHIPSET_SPR_SLOT_LAST) {
        return 0;
    }
    delta = (uint16_t)(hpos - AM_CHIPSET_SPR_SLOT_FIRST);
    if ((delta & 1u) != 0u) {
        return 0;       /* an EVEN hpos: never a fixed channel's (F-6) */
    }
    *out_channel = (unsigned)(delta >> 2);          /* $15+4n / $17+4n (ADR-0030) */
    *out_slot_b = (int)((delta >> 1) & 1u);
    return 1;
}

/*
 * THE TWO BEAM COMPARISONS, DERIVED FROM THE REGISTERS EVERY TIME THEY
 * ARE ASKED FOR (F-SP3, ADR-0028 D1's derived-not-stored rule).
 *
 * VSTART = SV8:SV7-0 = (CTL bit 2) << 8 | POS bits 15-8
 * VSTOP  = EV8:EV7-0 = (CTL bit 1) << 8 | CTL bits 15-8
 *
 * Nine bits each, compared against a nine-bit vpos - so no wrap case
 * exists and none is invented. Recomputed rather than cached because a
 * CPU write, a Copper MOVE or the channel's own control fetch can move
 * either of them between two colour clocks, and a cached copy would be
 * a second value that could disagree with the register.
 *
 * HSTART (POS bits 7-0 as SH8-1, plus CTL bit 0 as SH0) is deliberately
 * NOT derived here, and since R0428 the sentence has a destination
 * instead of a deferral: it is DENISE'S horizontal comparison and it is
 * derived in den_sprites, at the far end of this file, once per lores
 * pixel per channel (ADR-0038 D3). The raw registers hold it and this
 * engine never needed it, which is why nothing on this side changed
 * when the other side started reading it.
 */
static uint16_t spr_vstart(const am_chipset_t *chipset, unsigned channel)
{
    return (uint16_t)((uint16_t)(((chipset->spr_ctl[channel] >> 2) & 1u) << 8)
                      | (uint16_t)((chipset->spr_pos[channel] >> 8) & 0x00FFu));
}

static uint16_t spr_vstop(const am_chipset_t *chipset, unsigned channel)
{
    return (uint16_t)((uint16_t)(((chipset->spr_ctl[channel] >> 1) & 1u) << 8)
                      | (uint16_t)((chipset->spr_ctl[channel] >> 8) & 0x00FFu));
}

/*
 * ONE FETCHED WORD, DELIVERED THROUGH THE WRITE PATH (ADR-0028 D3).
 *
 * `kind` is 0 POS, 1 CTL, 2 DATA, 3 DATB - the same (select -
 * SPR0POS) & 3 arithmetic am_chipset_custom_write derives the register
 * from, composed here instead of decomposed there. THE CHANNEL DOES NOT
 * ASSIGN THE FIELD ITSELF, and that is the decision rather than a
 * detour: node00C8 says the pointers "write these words into SPRxPOS
 * and SPRxCTL", so the arm/disarm semantics have to be the same ones a
 * CPU or a Copper MOVE gets - one dispatch, three writers. A local
 * assignment here would be the second spelling ADR-0028's Alternative D
 * rejects.
 *
 * The status is discarded on a structural argument, not a hopeful one:
 * the select is composed from a channel index this file has just
 * derived from the slot arithmetic, on a chipset am_chipset_tick has
 * already established is initialized, so am_chipset_custom_write's only
 * failure mode - a select it does not own - is unreachable.
 */
static void spr_deliver(am_chipset_t *chipset, unsigned channel, unsigned kind,
                        uint16_t word)
{
    uint8_t select = (uint8_t)((unsigned)AM_CHIPSET_CUSTOM_SPR0POS
                               + channel * 4u + kind);

    (void)am_chipset_custom_write(chipset, select, word);
}

/*
 * ONE COLOUR CLOCK OF SPRITE DMA.
 *
 * THE MACHINE IS BEAM-DRIVEN (convention CC-20 revision 2, and the
 * release's central decision). node00C8's comparisons are comparisons
 * against the BEAM, and they are evaluated AT THE CHANNEL'S OWN SLOTS -
 * at most eight per LINE, never per colour clock. State transitions are
 * therefore bound to slot POSITIONS PASSING, never to fetch success: a
 * slot denied by the bitplane engine (`bpl_claimed`, F-BP12), or a NULL
 * storage view fetches nothing and advances no pointer, but the line's
 * positional sequencing proceeds. [R0557 / ADR-0028 A1: the lines before
 * the field's control line are not that: the engine does nothing at all
 * there, see CC-21 rev 2 below. Was: "a colour clock on line 0" in this
 * list.] That is
 * what makes every channel reach its VSTOP transition even under theft.
 * The rejected rival is on ADR-0028's record: fetch-driven sequencing
 * leaves a persistently denied channel - sprite 7 under DDFSTRT $30 is
 * the release's own flagship case - stalled forever, walking memory to
 * the frame wrap.
 *
 * THE GATE IS DIFFERENT FROM DENIAL, and the distinction is C-17's:
 * `DMAEN | SPREN` is evaluated AT EACH SLOT, and a SHUT GATE FREEZES
 * THE CHANNEL ENTIRELY - no fetch, no pointer advance, and NO
 * positional sequencing either. node00BE is the source of the freeze
 * reading: DMA turned off mid-display "will continue to display the
 * line of sprite data that was most recently fetched", so the registers
 * are not cleared and the channel resumes where it stood. A DENIED slot
 * sequences; a GATED-OFF one does not.
 *
 * CONVENTION CC-21 REV 2, THE FIELD RESTART, IN TWO CLAUSES - not an
 * equivalence, because a channel still ACTIVE at the wrap (any VSTOP
 * beyond the current field's last line, or VSTOP < VSTART) is reachable
 * and the two clauses say different things about it. (This read "any
 * VSTOP >= 312" until R0431: 312 is the PAL SHORT field's count, and in
 * a long field VSTOP = 312 is a DISPLAYED line - the field's last
 * one - so the bound is the field's, not the standard's.):
 *   (1) every channel returns to FETCH_CONTROL at the vpos 0 -> 1
 *       boundary, ungated by DMACON (unchanged by R0557);
 *   (2) [R0557 / ADR-0028 A1. Was: "the engine performs NO FETCH ON
 *       LINE 0, whatever its state".] the engine does NOTHING on the
 *       lines before the field's control line - lines 0 to 24 on PAL,
 *       0 to 19 on NTSC: no fetch, no pointer advance, no state
 *       transition and no claim of the slot - and the field's first
 *       control pair is fetched on the control line (25 PAL, 20 NTSC,
 *       AM_CHIPSET_SPR_CTRL_LINE_*).
 * node00BE/00C0 source the POINTER-rewrite duty ("must be initialized
 * by the processor or Copper every vertical blank time", F-SP7), and
 * node0169 gives the interval in which it is done: it "starts at line 0
 * and ends at line 20 for NTSC or line 25 for PAL". A fetch at line 1,
 * which CC-21 (rev 1) had, read pointers the manual's procedure had not
 * yet updated for a rewrite at lines 2-24; Spooky Town's Copper loads
 * SPR4PT..SPR7PT at line 24 and its credits' and columns' sprites came
 * out broken (R0557, the Gate 0 findings). That the fetch is AT the
 * interval's end (25) and not after it is the convention, hypothesis-
 * grade, stated in AM_CHIPSET_SPR_CTRL_LINE_PAL's comment. The manual's
 * own sprite_display.asm (node02D2) loads all sixteen pointer halves on
 * line 0 and is consistent with it: every channel's control pair is
 * read at line 25 from FRESH pointers. [Was: "its first control fetch
 * lands at its line-1 slots, from FRESH pointers".]
 *
 * CLAUSE (2) IS AN EARLY RETURN, placed after the DMACON gate and the
 * slot-owner test and before the channel's state is read (R0557, D-A1.2
 * (2)). It is below clause (1)'s reset, which is ungated and must still
 * happen at the 0 -> 1 boundary for a channel ACTIVE at the wrap, and
 * the DMACON gate returns with no side effect, so the order of the two
 * returns is not observable below the control line (a mutant that swaps
 * them is equivalent, and the notes say so). [Was: "a fetch suppression
 * and not an early return, observably identical", true while the clause
 * covered line 0 alone, where nothing but `spr_state` could move and
 * clause (1) erased it: lines 1-24 would carry a pair fetch, a pointer
 * advance and a claimed slot, which a suppression of the fetch alone
 * would not stop.]
 *
 * PER STATE, as (slot, action) - node00C8's own three phases:
 *
 *   FETCH_CONTROL  slot A: word -> POS. slot B: word -> CTL (which
 *                  disarms, through the write path). The pointer
 *                  advances by 2, masked, per SUCCESSFUL fetch. Slot
 *                  B's POSITION passing -> WAIT_VSTART.
 *   WAIT_VSTART    slot A ONLY: vpos == VSTART? No -> the slot stays
 *                  open (node012B). Yes -> ACTIVE, and ACTIVE's slot-A
 *                  action runs ON THIS SAME LINE. A VSTART already
 *                  below the beam never matches again this field -
 *                  node00BD's own termination, needing no special case,
 *                  and the reason the recommended all-zero terminator
 *                  works. Disclosed edge: a VSTART equal to the
 *                  control-fetch line cannot match, because that line's
 *                  evaluation point has already passed - and the one
 *                  case it would cost is one node00C4 forbids outright
 *                  ("the sprite channel needs the time during the blank
 *                  line to fetch the control word describing the next
 *                  usage").
 *   ACTIVE         slot A evaluates vpos == VSTOP FIRST. TRUE (which
 *                  includes the zero-height case VSTOP == VSTART, on
 *                  the very line the WAIT matched): the pair is a
 *                  CONTROL pair - slot A -> POS, slot B -> CTL - and
 *                  slot B's position passing returns the channel to
 *                  WAIT_VSTART. This is reuse and termination in one
 *                  mechanism (F-SP4). FALSE: slot A -> DATA (which
 *                  arms), slot B -> DATB.
 *
 * WHY SLOT B RE-EVALUATES vpos == VSTOP rather than remembering slot
 * A's answer: the beam-driven reading says the comparison is made at
 * the channel's own slots, and no eighth per-channel field exists to
 * remember anything in (ADR-0028 D1 fixes the seven). The answer is
 * STABLE between the two slots by construction - vpos cannot change
 * inside a line, and VSTOP comes from CTL, which slot A never writes
 * in either branch. The one way it can differ is a CPU or Copper write
 * to SPRxCTL at the single even colour clock between the pair, which
 * is a program changing the channel's terminating line mid-pair and
 * gets the deterministic per-slot answer this model gives everywhere
 * else.
 *
 * WORKED CHECK, the manual's own spaceship (F-SP10): control pair at
 * line 25 [R0557; was line 1: its VSTART 109 is far below either], the WAIT matches at line 109 slot A, data pairs on lines
 * 109-113 (the structure's five), the VSTOP 114 pair loads the
 * all-zero terminator into POS/CTL, and VSTART 0 is below every later
 * evaluation point - 2 + 10 + 2 = 14 fetches, exactly the fourteen
 * words the printed structure contains.
 *
 * INFALLIBLE, on the same terms as its two predecessors: the gate, the
 * slot arithmetic and the comparisons are arithmetic on this struct's
 * own fields and the clock's; the fetch is ONE am_memory_storage_read16
 * on a pointer masked to AM_CHIPSET_BPL_PT_MASK - inside the 512 KB
 * chip window by construction - on a view already tested for NULL; and
 * the delivery is am_chipset_custom_write on a select this file
 * composes. Were the read ever to fail, `word` stays $0000 and the
 * register takes that: no invented datum, and the colour clock is not
 * lost.
 */
static void spr_tick(am_chipset_t *chipset, const struct am_timing *timing,
                     const struct am_memory *storage)
{
    unsigned channel = 0u;
    int slot_b = 0;
    int can_fetch;
    uint8_t state;

    /* CC-21 clause (1): the vpos 0 -> 1 boundary, and it runs AHEAD of
     * the enable gate for the reason the Copper's own vertical-blank
     * reload does - the beam counter is not one of the channels DMAEN
     * enables (F-AG5's Table 7-6 enumerates what it is), so the field
     * restart is not something SPREN can switch off. */
    if (timing->hpos == 0u && timing->vpos == 1u) {
        unsigned n;

        for (n = 0u; n < 8u; n++) {
            chipset->spr_state[n] = (uint8_t)AM_CHIPSET_SPR_FETCH_CONTROL;
        }
    }

    /* The gate, evaluated at each slot: shut = the channel is FROZEN,
     * not merely fetchless (C-17, node00BE). */
    if ((chipset->dmacon & (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_SPREN))
            != (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_SPREN)) {
        return;
    }

    if (!spr_slot_owner(timing->hpos, &channel, &slot_b)) {
        return;
    }

    /* CC-21 rev 2 clause (2) (R0557, ADR-0028 A1 D-A1.2 (2), S3 b): nothing happens on the lines before the field's control line
     * - no fetch, no pointer advance, no state change, no slot taken. The reset above stays at the vpos 0 -> 1 boundary. */
    if (timing->vpos < ((timing->standard == AM_TIMING_STANDARD_PAL) ? AM_CHIPSET_SPR_CTRL_LINE_PAL
                                                                       : AM_CHIPSET_SPR_CTRL_LINE_NTSC)) {
        return;
    }

    /*
     * The three things that suppress a FETCH while the sequencing below
     * proceeds regardless (CC-20 rev 2): CC-21 clause (2)'s line 0 [R0557: dead since the
     * early return above - no line below the control line reaches here, line 0 included;
     * kept, not removed: smallest change], the bitplane engine's precedence for this colour clock (F-BP12 -
     * `bpl_claimed`, recorded by bpl_tick, which is why spr_tick must
     * run after it), and the bench posture's absent storage view.
     */
    can_fetch = (timing->vpos != 0u)
                && chipset->bpl_claimed == 0u
                && storage != NULL;

    state = chipset->spr_state[channel];

    if (state == (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART) {
        if (slot_b) {
            return;     /* evaluated at slot A ONLY */
        }
        if (timing->vpos != spr_vstart(chipset, channel)) {
            return;     /* the slot stays open (node012B) */
        }
        /* Matched: ACTIVE from here, and ACTIVE's slot-A action runs on
         * THIS line - node00BD's own reading, and what makes the
         * zero-height case terminate on the line it started. */
        chipset->spr_state[channel] = (uint8_t)AM_CHIPSET_SPR_ACTIVE;
        state = (uint8_t)AM_CHIPSET_SPR_ACTIVE;
    }

    /*
     * R0426 (ADR-0036 Decision 6) - THE SLOT IS SPENT, in ONE place that
     * covers BOTH fetch sites below, and the placement is exact rather
     * than convenient: every path that reaches this line goes on to
     * exactly one of the two `if (can_fetch)` blocks - the display-word
     * fetch or the control-pair fetch - so the channel transfers in this
     * colour clock IF AND ONLY IF `can_fetch` is true here. The paths
     * that fetch nothing (WAIT_VSTART with no match, a shut gate, a
     * non-sprite hpos) have all returned above, and their slots stay
     * OPEN for the blitter, which is node012B's own rule.
     *
     * A DENIED slot (bpl_claimed) and a line-0 slot are inside
     * `can_fetch` already [R0557: a slot on a line before the control line
     * never gets here, the early return above has left; it takes no claim
     * either], so a sprite that fetches nothing because the
     * bitplane engine took the colour clock does not also mark the slot
     * spent - the bitplane engine's own `bpl_claimed` is what closes it,
     * through the blitter's third open-slot test.
     */
    if (can_fetch) {
        chipset->dma_slot_taken = 1u;
    }

    if (state == (uint8_t)AM_CHIPSET_SPR_ACTIVE
            && timing->vpos != spr_vstop(chipset, channel)) {
        /* The display lines: first word to DATA (which arms), second to
         * DATB (node00C8, F-SP4). */
        if (can_fetch) {
            uint16_t word = 0u;

            (void)am_memory_storage_read16(storage, chipset->spr_pt[channel], &word);
            spr_deliver(chipset, channel, slot_b ? 3u : 2u, word);
            chipset->spr_pt[channel] =
                (uint32_t)(chipset->spr_pt[channel] + 2u) & AM_CHIPSET_BPL_PT_MASK;
        }
        return;
    }

    /*
     * A CONTROL PAIR - and the two states that fetch one share this
     * code because they are the same two words in the same two slots:
     * FETCH_CONTROL (the field's first pair, and every pair after a
     * restart) and ACTIVE at vpos == VSTOP (the reuse/termination pair,
     * F-SP4). Slot B's POSITION passing is what returns the channel to
     * WAIT_VSTART - fetch success has nothing to do with it.
     */
    if (can_fetch) {
        uint16_t word = 0u;

        (void)am_memory_storage_read16(storage, chipset->spr_pt[channel], &word);
        spr_deliver(chipset, channel, slot_b ? 1u : 0u, word);
        chipset->spr_pt[channel] =
            (uint32_t)(chipset->spr_pt[channel] + 2u) & AM_CHIPSET_BPL_PT_MASK;
    }
    if (slot_b) {
        chipset->spr_state[channel] = (uint8_t)AM_CHIPSET_SPR_WAIT_VSTART;
    }
}

/*
 * ====================================================================
 * R0413 - THE FOUR AUDIO CHANNELS (ADR-0029 Decisions 2, 3, 4, 7, 9).
 *
 * The machine's THIRD ENGINE CLASS, and the differences from the two
 * before it are what make it one:
 *
 *   IT RAISES A REQUEST AND WAITS. The bitplane engine and the sprite
 *   channels decide at their slot whether to fetch; an audio channel
 *   raises AUDxDR when its own state machine says so and the request
 *   is SERVED later, at the channel's one slot per line ($0D + 2x -
 *   R0414's transcription). A request that finds no storage view stays
 *   pending.
 *
 *   IT COUNTS ITS OWN TIME. Period and length are counted inside the
 *   channel, at CCK rate, and every software-visible interval in this
 *   release is governed by those counters rather than by the beam.
 *
 *   IT BOTH WRITES AND READS THE INTERRUPT LATCH. AUDxIR goes out on
 *   INTREQ bit 7+x; AUDxIP is that same bit read back live, and two of
 *   Figure 5-8's arcs branch on it. That is the whole reason this stage
 *   runs BEFORE the derive block instead of after it (D7).
 *
 * THE SPECIFICATION IS ADR-0029 D2's ARC TABLE, and this file
 * transcribes it rather than paraphrasing it: every action below is one
 * of the table's bracketed entries and every branch is one of its
 * causes. Where the model departs from the FIGURE, the ADR names the
 * divergence and so does the code - SRC-5 on 010->011, SRC-6 on
 * 101->010, and D9's re-raise at the moment of service.
 *
 * THERE IS NO DAC. volcntrld and penhi have no effect here and are
 * marked where they would act; aud_outbuf receives pbufld's word and
 * nobody consumes it (ADR-0029 D8 - the platform-audio trigger has not
 * fired). The observables of this release are the slot fetches, the
 * pointer cadence, the counters, the interrupts and the attach
 * dataflow.
 * ====================================================================
 */

/*
 * AUDxON = DMAEN AND AUDxEN - node00E0's own sentence, "When both DMAEN
 * and AUDxEN are set, the DMA will start for channel x", with Table
 * 5-3's own bit numbering (channel x is DMACON bit x, corroborated by
 * F-AG5's Table 7-6).
 *
 * EVALUATED FRESH AT EVERY ARC, never cached: a CPU write or a Copper
 * MOVE to DMACON lands between two colour clocks, and the exit arcs
 * exist precisely to be taken the clock after the gate shuts.
 */
static int aud_on(const am_chipset_t *chipset, unsigned channel)
{
    uint16_t want = (uint16_t)(AM_CHIPSET_DMACON_DMAEN
                               | (uint16_t)(AM_CHIPSET_DMACON_AUD0 << channel));

    return (chipset->dmacon & want) == want;
}

/*
 * AUDxIP - the channel's own INTREQ bit (7+x), READ LIVE at this
 * stage's point in the colour clock (ADR-0029 D7 / M-4).
 *
 * Not a copy and not a snapshot: it is the latch itself. The
 * consequence is the ordering contract stated in am_chipset.h - a
 * Copper MOVE into INTREQ, or a CPU write, lands LATER in the same
 * colour clock (through the write path, after cop_tick), so the machine
 * first sees it at N+1.
 */
static int aud_ip(const am_chipset_t *chipset, unsigned channel)
{
    return (chipset->intreq & (uint16_t)(AM_CHIPSET_INT_AUD0 << channel)) != 0u;
}

/*
 * napnav, from the figure's own glossary: napnav = (/AUDxAV AND
 * /AUDxAP) OR AUDxAV - "condition for normal DMA and interrupt
 * requests". It is
 * FALSE in exactly one configuration, attach-period-without-
 * attach-volume, which is the configuration in which node00F2 moves the
 * channel's requests onto the 010->011 arc.
 *
 * The two attach bits are node0012's own: AUDxAV is ADKCON bit x
 * (USE(x)V(x+1)) and AUDxAP is bit 4+x (USE(x)P(x+1)).
 */
static int aud_av(const am_chipset_t *chipset, unsigned channel)
{
    return (chipset->adkcon & (uint16_t)(AM_CHIPSET_ADKCON_ATVOL0 << channel)) != 0u;
}

static int aud_ap(const am_chipset_t *chipset, unsigned channel)
{
    return (chipset->adkcon & (uint16_t)(AM_CHIPSET_ADKCON_ATPER0 << channel)) != 0u;
}

static int aud_napnav(const am_chipset_t *chipset, unsigned channel)
{
    return aud_av(chipset, channel) || !aud_ap(chipset, channel);
}

/*
 * AUDxIR - one interrupt, raised on the latch and folded into the SAME
 * colour clock's derivation (ADR-0029 D7).
 *
 * `changed` is am_chipset_tick's own flag, threaded in as a pointer
 * because this stage runs BEFORE the derive block and must feed it. The
 * latch semantics are R0407's, unchanged: INTREQ is a latch (F-II1),
 * INTENA gates presentation and never latching, and nothing here reads
 * either.
 */
static void aud_ir(am_chipset_t *chipset, unsigned channel, int *changed)
{
    chipset->intreq =
        (uint16_t)(chipset->intreq | (uint16_t)(AM_CHIPSET_INT_AUD0 << channel));
    *changed = 1;
}

/*
 * AUDxDR, WITH dmasen's RULE ATTACHED (ADR-0029 D1, the figure's own
 * NOTE): "Except for this case, dmasen is true only when LENFIN=1. Also,
 * AUDxDSR = AUDxDR * dmasen."
 *
 * So every request-raising arc except 000->001 latches dmasen if and
 * only if lenfin holds AT THAT ARC - evaluated on the counter's value
 * BEFORE the arc's own lencntrld/lencount, because the figure's causes
 * and conditions are combinational on the state being left. dmasen is
 * cleared where the NOTE's equation puts it: at the SERVICE, which is
 * where AUDxDSR actually goes out.
 *
 * It is a FIELD and not a derivation from lenfin (Alternative E,
 * rejected): 000->001 sets it OUTSIDE the lenfin case, so a derivation
 * would have to special-case exactly where the source does not.
 */
static void aud_raise_dr(am_chipset_t *chipset, unsigned channel, int lenfin_now)
{
    chipset->aud_dr[channel] = 1u;
    if (lenfin_now) {
        chipset->aud_dmasen[channel] = 1u;
    }
}

/*
 * ONE FETCHED OR WRITTEN WORD, DELIVERED THROUGH THE WRITE PATH
 * (ADR-0029 D5, ADR-0028 D3's precedent).
 *
 * The select is composed from the channel index with the same
 * arithmetic am_chipset_custom_write decomposes it with - AUD0LCH + 6x,
 * plus the register's own position in F-AU2's order. The channel does
 * NOT assign aud_dat itself, because the AUDxDAT write is a machine
 * EVENT and a local assignment here would be the second spelling of it.
 *
 * The status is discarded on a structural argument: the select is
 * composed from a channel index this file derived from its own slot
 * arithmetic, on a chipset am_chipset_tick has established is
 * initialized, so am_chipset_custom_write's only failure mode - a
 * select it does not own - is unreachable.
 */
static void aud_deliver(am_chipset_t *chipset, unsigned channel, unsigned kind,
                        uint16_t word)
{
    uint8_t select = (uint8_t)((unsigned)AM_CHIPSET_CUSTOM_AUD0LCH
                               + channel * 6u + kind);

    (void)am_chipset_custom_write(chipset, select, word);
}

/*
 * THE ATTACH DATAFLOW (ADR-0029 Decision 4 / F-AU8, node00E7).
 *
 * "A channel with ATPERx/ATVOLx set stops producing sound, and its data
 * words are written into the NEXT channel's period/volume latches each
 * time the modulator's period times out." The DELIVERY INSTANT is
 * therefore the modulator's own period timeout, not its fetch arrival
 * (F-5's repair) - which in Figure 5-8's terms is exactly pbufld:
 *
 *   pbufld1 -> VOLUME, at all THREE of its sites (M-9): 011->010, the
 *              steady cadence, and the two entry loads 101->010 and
 *              000->010.
 *   pbufld2 -> PERIOD, at 010->011, its only site.
 *
 * WHICH WORD: the one in the holding latch, i.e. the word pbufld is
 * loading into the output buffer at that instant. When BOTH bits are
 * set the requests ride BOTH arcs (napnav is true because AUDxAV is),
 * so two words arrive per word period and the deliveries ALTERNATE
 * volume-then-period by themselves - which is node0012's own NOTE
 * ("First word xxxxxxxx V6-V0, Second word P15-P0") falling out of the
 * arcs rather than being arranged.
 *
 * IT GOES THROUGH THE WRITE PATH, because node00E7's target IS the next
 * channel's period/volume latch and the glossary says percntrld "can
 * also be written by attach mode": one spelling of the store, whoever
 * writes it.
 *
 * CHANNEL 3 DELIVERS NOTHING. node0012 prints both of its bits as
 * "modulate nothing", so there is no wrap case here and none is
 * invented; setting them still disables channel 3's own output, which
 * this release has no way to observe and does not pretend to.
 */
static void aud_attach(am_chipset_t *chipset, unsigned channel, int period)
{
    /*
     * R0559's rework F1 (2026-11-15; the fix inside R0559 by Francesco's
     * "Q1 a"). The test is `channel >= 3u` spelled as a bit of the mask of
     * the channels that HAVE a target (0-2: bits 0-2 of 0x7): the same truth
     * value on every channel any caller passes (0-3; on 0-31 in fact), so
     * nothing observable changes. The spelling is for the board compiler:
     * with `channel >= 3u`, inlined through aud_arc -> aud_pbufld1/2 into
     * aud_tick's channel loop, GCC's -fsplit-loops (on at -O3) split that
     * loop at channel == 3, two copies of the arc path ran every colour
     * clock at period 1, and Spooky Town's t = 10 window ran late on the
     * board (research-t10b d610df52; the F1 boot read -1,810 us where the
     * unsplit R0559 read -33 ms). A compiler heuristic is not a guarantee:
     * releases/R0559_Lazy_Audio/tests/target/check_audio_loop_split.sh
     * reads the LTO link's loop-split record and fails if a split comes back.
     */
    if (((0x7u >> channel) & 1u) == 0u) {
        return;         /* USE3VN / USE3PN - "modulate nothing" */
    }
    if (period) {
        if (!aud_ap(chipset, channel)) {
            return;
        }
        aud_deliver(chipset, channel + 1u, 3u, chipset->aud_dat[channel]);
    } else {
        if (!aud_av(chipset, channel)) {
            return;
        }
        aud_deliver(chipset, channel + 1u, 4u, chipset->aud_dat[channel]);
    }
}

/*
 * pbufld1 and pbufld2, in one place each.
 *
 * pbufld1 loads the output buffer from the holding latch - the DAC's
 * two samples, STORED AND NOT CONSUMED here - and carries the attach
 * VOLUME delivery. pbufld2 carries the attach PERIOD delivery and
 * touches no buffer: it is the arc at which the DAC switches from the
 * high byte to the low byte of the word already loaded (penhi), and
 * with no DAC there is nothing else for it to do.
 */
static void aud_pbufld1(am_chipset_t *chipset, unsigned channel)
{
    chipset->aud_outbuf[channel] = chipset->aud_dat[channel];
    /*
     * R0437 (ADR-0045 D3/C1/C7): the freshly loaded word's HIGH byte is
     * the sample state 010 will output. All three aud_pbufld1 call
     * sites set aud_state := AM_CHIPSET_AUD_OUT_HI (010) immediately
     * after this returns, so storing the high byte here is correct for
     * every one of them. The byte is selected EXPLICITLY from aud_outbuf
     * - not by reading aud_state, which is still the PRE-arc value at
     * this instant (C7's off-by-one). node00DA: the first sample is at
     * the lowest byte address, and the chip word read is big-endian, so
     * the high byte is the first sample (D1). Signed 8-bit (node00D7).
     */
    chipset->aud_outsample[channel] =
        (int8_t)(chipset->aud_outbuf[channel] >> 8);
    aud_attach(chipset, channel, 0);
}

static void aud_pbufld2(am_chipset_t *chipset, unsigned channel)
{
    aud_attach(chipset, channel, 1);
}

/*
 * THE 000->010 ARC, ON THE WRITE PATH (ADR-0029 D2's last row, D5).
 *
 * "(AUDxDAT-write * /AUDxON * /AUDxIP) [volcntrld, percntrld, pbufld1,
 * AUDxIR]" - direct (interrupt-driven) mode entering the main loop
 * through the SAME machine, which is the whole point of the row: there
 * is no separate manual-mode path in this model because there is none
 * in the figure.
 *
 * Returns 1 if the arc fired, which is the caller's signal that INTREQ
 * changed and the presented level owes a re-derivation.
 *
 * THE `otherwise` BRANCH IS THE OTHER HALF OF THE EVENT: the write is a
 * holding-latch reload, and the reload is what the arcs read as their
 * `AUDxDAT` cause - the deviation field am_chipset.h documents.
 *
 * volcntrld has no effect: no volume counter exists, because the DAC
 * path is deferred. Marked rather than silently dropped (Manifest
 * Sec 7.2).
 */
static int aud_dat_write_event(am_chipset_t *chipset, unsigned channel)
{
    if (chipset->aud_state[channel] == (uint8_t)AM_CHIPSET_AUD_IDLE
            && !aud_on(chipset, channel)
            && !aud_ip(chipset, channel)) {
        chipset->aud_percnt_stored[channel] = chipset->aud_per[channel];   /* percntrld */
        aud_pbufld1(chipset, channel);                              /* pbufld1   */
        chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_OUT_HI;
        chipset->intreq = (uint16_t)(chipset->intreq
                                     | (uint16_t)(AM_CHIPSET_INT_AUD0 << channel));
        return 1;                                                   /* AUDxIR    */
    }
    chipset->aud_datpend[channel] = 1u;
    return 0;
}

/*
 * THE FETCH SERVICE (ADR-0029 Decision 3 + Decision 9).
 *
 * A pending AUDxDR is served at the channel's own slot if AUDxON. With
 * aud_dmasen pending the working pointer is reloaded from the LOCATION
 * register FIRST - that is AUDxDSR, the restart request, and node00DB's
 * "each time the system retrieves the last audio word, it uses the
 * contents of these location registers" is what it implements. Then one
 * word is read, the pointer advances by two, and both flags clear.
 *
 * CC-22, the disclosed timing posture: the word is delivered THE SAME
 * COLOUR CLOCK as the slot. The source's "the data comes back about 14
 * clock cycles later" (node00F2) is ambiguous between a skew after the
 * slot and the latency from the per-line request transfer TO the slot
 * (F-AU15 records both readings); under the second, serve-at-slot is
 * exact and nothing is compressed. Only the arrival CCK relative to the
 * slot could differ, and no software-visible interval depends on it.
 *
 * D9's SERVICE RULE, the Agnus pipeline: node00F2 says that when state
 * 101 is entered "a request for the next data word has already gone
 * out". A fetch served while the machine is in state 001 therefore
 * RE-RAISES the request immediately - and "in state 001" is evaluated
 * AT THE MOMENT OF SERVICE, before any arrival-driven transition of the
 * same colour clock (M-10's pin). In every other state, requests come
 * only from the arcs.
 *
 * A NULL STORAGE VIEW LEAVES THE REQUEST PENDING (the bench posture):
 * nothing is fetched, no pointer moves, and no restart is consumed, so
 * a chipset ticking with no machine around it behaves exactly as it did
 * before the audio channels existed.
 */
static void aud_service(am_chipset_t *chipset, unsigned channel,
                        const struct am_memory *storage)
{
    int reraise;
    uint16_t word = 0u;

    if (chipset->aud_dr[channel] == 0u || !aud_on(chipset, channel)) {
        return;
    }
    if (storage == NULL) {
        return;         /* the request stays pending */
    }
    reraise = (chipset->aud_state[channel] == (uint8_t)AM_CHIPSET_AUD_DMA_START);
    if (chipset->aud_dmasen[channel] != 0u) {
        /* AUDxDSR = AUDxDR * dmasen: the back-up location copy. */
        chipset->aud_ptr[channel] = chipset->aud_lc[channel] & AM_CHIPSET_BPL_PT_MASK;
    }
    (void)am_memory_storage_read16(storage, chipset->aud_ptr[channel], &word);
    /*
     * R0426 (ADR-0036 Decision 6) - THE SLOT IS SPENT, set at the point
     * the channel ACTUALLY TRANSFERS. aud_service IS aud_tick's transfer
     * point: a channel with no request pending, a shut gate or a NULL
     * view has already returned above, and its slot stays OPEN for the
     * blitter (node012B). D11.7 names `aud_tick`; the assignment is one
     * function deeper because that is where the transfer is, and the
     * alternative - a return value the caller needs only for a grep -
     * would change a signature to satisfy a check. Recorded as a bounded
     * deviation in the release's Gate 3 notes;
     * tests/check_blitter_structure.sh names this function in the
     * writer set.
     */
    chipset->dma_slot_taken = 1u;
    chipset->aud_ptr[channel] =
        (uint32_t)(chipset->aud_ptr[channel] + 2u) & AM_CHIPSET_BPL_PT_MASK;
    chipset->aud_dr[channel] = 0u;
    chipset->aud_dmasen[channel] = 0u;
    if (reraise) {
        chipset->aud_dr[channel] = 1u;      /* D9 */
    }
    /* The arrival IS an AUDxDAT write - one spelling, three writers. */
    aud_deliver(chipset, channel, 5u, word);
}

/*
 * ONE COLOUR CLOCK OF ONE CHANNEL'S STATE MACHINE - ADR-0029 D2's arc
 * table, transcribed arc by arc.
 *
 * EXACTLY ONE ARC PER COLOUR CLOCK. The state is read once at the top
 * and the branch taken is the only one; a channel that arrives in 101
 * at the same clock its word arrives does not also leave 101 until the
 * next clock. That is the figure's own semantics (one clocked
 * transition per CCK) and it is what makes the discard cost a colour
 * clock rather than being optimized away.
 *
 * TERMINAL COUNT AT VALUE 1 (F-AU14c): lenfin and perfin are true when
 * the counter READS 1, the value itself counted as one tick. The
 * manual's own 124-ticks arithmetic requires it, and it is why a
 * counter loaded with 0 wraps and runs 65,536 counts (F-17) instead of
 * firing at once.
 */
static void aud_arc(am_chipset_t *chipset, unsigned channel, int *changed)
{
    int on = aud_on(chipset, channel);
    int napnav = aud_napnav(chipset, channel);
    int lenfin = (chipset->aud_lencnt[channel] == 1u);
    int perfin = (chipset->aud_percnt_stored[channel] == 1u);
    int dat = (chipset->aud_datpend[channel] != 0u);

    switch (chipset->aud_state[channel]) {
    case (uint8_t)AM_CHIPSET_AUD_IDLE:
        if (on) {
            /* 000->001 (AUDxON): [lencntrld, AUDxDR, dmasen,
             * percntrld]. The figure's NOTE makes this the ONE arc that
             * sets dmasen outside the lenfin case - the forced restart
             * that gives the first fetch its back-up location copy. */
            chipset->aud_lencnt[channel] = chipset->aud_len[channel];
            chipset->aud_dr[channel] = 1u;
            chipset->aud_dmasen[channel] = 1u;
            chipset->aud_percnt_stored[channel] = chipset->aud_per[channel];
            chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_DMA_START;
        } else {
            /* 000 self: [percntrld]. */
            chipset->aud_percnt_stored[channel] = chipset->aud_per[channel];
        }
        return;

    case (uint8_t)AM_CHIPSET_AUD_DMA_START:
        if (!on) {
            /* 001->000 (/AUDxON). */
            chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_IDLE;
        } else if (dat) {
            /*
             * 001->101 (AUDxON * AUDxDAT): [AUDxIR - the LATCH
             * INTERRUPT, lencount if /lenfin] - THE PIPELINING DISCARD.
             * "The first data word must be thrown away" (node00F2), and
             * the interrupt that fires here is node00E5's "immediately
             * after the copy": one instant, two tellings (F-AU14a), the
             * copy being the AUDxDSR restart this same fetch performed.
             * The word is NOT loaded into the output buffer - the arc
             * carries no pbufld - and it DOES consume a length count.
             */
            aud_ir(chipset, channel, changed);
            if (!lenfin) {
                chipset->aud_lencnt[channel]--;
            }
            chipset->aud_datpend[channel] = 0u;
            chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD;
        }
        return;

    case (uint8_t)AM_CHIPSET_AUD_FIRST_DISCARD:
        if (!on) {
            /* 101->000 (/AUDxON). */
            chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_IDLE;
        } else if (dat) {
            /*
             * 101->010 (AUDxON * AUDxDAT): [volcntrld, percntrld,
             * pbufld1, AUDxDR if napnav; lencount if (/lenfin *
             * AUDxDAT)].
             *
             * THE LAST ACTION IS SRC-6, THE ONE PLACE THIS MODEL
             * DIVERGES FROM THE FIGURE'S OWN ARC, and it is recorded
             * rather than absorbed. The figure prints no lencount here.
             * node00F2's prose is explicit and universal - "The length
             * counter counts down once with each word that comes in" -
             * and the figure itself counts the 001->101 arrival, so the
             * omission is an asymmetry rather than a statement. Read
             * literally, every first pass would read ONE WORD PAST the
             * block's end: an observable no document describes. The
             * decrement is gated exactly as its siblings on 011->010
             * are (M-13): ungated, LEN 2 drives the counter through 0
             * and no block-done ever fires. Winner: the prose. Trigger:
             * hardware evidence. Owner: the milestone release flow.
             *
             * lenfin is read BEFORE the decrement, which is what makes
             * the LEN 2 edge behave as ADR-0029 D9 derives it.
             *
             * volcntrld has no effect - no volume counter exists while
             * the DAC path is deferred.
             */
            chipset->aud_percnt_stored[channel] = chipset->aud_per[channel];
            aud_pbufld1(chipset, channel);
            if (!lenfin) {
                chipset->aud_lencnt[channel]--;                     /* SRC-6 */
            }
            if (napnav) {
                aud_raise_dr(chipset, channel, lenfin);
            }
            chipset->aud_datpend[channel] = 0u;
            chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_OUT_HI;
        }
        return;

    case (uint8_t)AM_CHIPSET_AUD_OUT_HI:
        if (!perfin) {
            /* 010 self: [percount], [penhi]. penhi selects the word's
             * HIGH byte for the DAC and has no effect here. */
            chipset->aud_percnt_stored[channel]--;
            return;
        }
        /*
         * 010->011 (perfin): [pbufld2 if AUDxAP; AUDxDR if (AUDxAP *
         * AUDxON); percntrld; AUDxIR if intreq2-occurred * AUDxAP *
         * AUDxON; AUDxIR if (AUDxAP * AUDxON)].
         *
         * THE CAUSE IS DERIVED, not printed (M-2a): no cause appears on
         * this arc in the figure, and node00F2's "transitions ... occur
         * whenever the period counter counts down to one" supplies it.
         *
         * THE LAST ACTION IS SRC-5, THE SECOND RECORDED DIVERGENCE -
         * except that here the LITERAL PRINT is what is implemented and
         * the tempting symmetry is what is refused. The figure prints
         * AUDxON WITHOUT an overbar (proven three ways by the Gate 2
         * reviewer: de-rotated contrast stretch, raw crop, numerical
         * column scan), where the 011->010 manual-mode word interrupt
         * has /AUDxON. So in attach-period DMA mode AUDxIR fires on
         * EVERY 010->011 - once per word period, not once per block -
         * and the acceptance suite asserts exactly that. Winner: the
         * literal print (Manifest Sec 6.4). Residual: the symmetry
         * question and node00F2's silence on manual-mode attach
         * interrupts. Trigger: hardware evidence.
         */
        if (aud_ap(chipset, channel)) {
            aud_pbufld2(chipset, channel);
            if (on) {
                aud_raise_dr(chipset, channel, lenfin);
                if (chipset->aud_intreq2[channel] != 0u) {
                    chipset->aud_intreq2[channel] = 0u;
                    aud_ir(chipset, channel, changed);
                }
                aud_ir(chipset, channel, changed);              /* SRC-5 */
            }
        }
        /*
         * R0437 (ADR-0045 D3/C1/C7): state 011 begins outputting the
         * SAME word's LOW byte (its second sample). This arc runs no
         * pbufld1, so aud_outbuf is unchanged since the high-byte store;
         * the byte is selected explicitly from it, not from aud_state.
         */
        chipset->aud_outsample[channel] =
            (int8_t)(chipset->aud_outbuf[channel] & 0xFFu);
        chipset->aud_percnt_stored[channel] = chipset->aud_per[channel];
        chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_OUT_LO;
        return;

    default:
        /*
         * 011 - and `default` rather than a case label because the
         * three unused sq2-0 codes (100, 110, 111) are UNREACHABLE
         * under this encoding: the figure's own text sends them to 000
         * and no arc above can produce them. Landing here with one
         * would behave as 011 does, which is the figure's continue/exit
         * pair - a defined outcome rather than an invented recovery.
         */
        if (!perfin) {
            /* 011 self: [percount], [/penhi] - the LOW byte. */
            chipset->aud_percnt_stored[channel]--;
            return;
        }
        if (!on && aud_ip(chipset, channel)) {
            /*
             * 011->000, transcribed LITERALLY (F-2): the figure prints
             * perfin * /(AUDxON + /AUDxIP), one De Morgan step from
             * perfin * /AUDxON * AUDxIP - the exact complement of the
             * continue arc's cause as the draftsman wrote it. The
             * node's prose agrees: "as long as the interrupt is cleared
             * in time ... remains in the main loop; otherwise ... idle".
             *
             * The consequence, which the acceptance suite asserts in
             * both directions: a channel whose DMA is switched off does
             * NOT leave the main loop unless its interrupt is still
             * pending. That is node00E1's "for less than 2 sampling
             * periods it may stay on" with its own mechanism - the exit
             * can only happen at a word boundary, which is two sampling
             * periods, and no timer is invented to produce it.
             */
            chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_IDLE;
            return;
        }
        /*
         * 011->010 (perfin * (AUDxON + /AUDxIP)): [lencntrld if (lenfin
         * * AUDxON * AUDxDAT); lencount if (/lenfin * AUDxON *
         * AUDxDAT); intreq2 if (lenfin * AUDxON * AUDxDAT); pbufld1;
         * AUDxDR if (AUDxON * napnav); percntrld; AUDxIR if
         * intreq2-occurred * AUDxON * napnav; AUDxIR if (napnav *
         * /AUDxON)].
         *
         * THE BLOCK-DONE INSTANT LIVES HERE, in the intreq2 pipeline,
         * and it is the release's most contested single fact (attempt
         * 3's B-6, re-resolved with node0013 in the tiebreak). intreq2
         * is SET at the lenfin boundary - where the last word starts
         * its output, and where the restart request also goes out
         * (node00F2's own sentence, its true referent) - and CONSUMED
         * at the NEXT 011->010, ONE FULL WORD PERIOD LATER, which is
         * the glossary's own "Request comes out after the next 011->010
         * transition" and node0013's "words outputted = length". All
         * three sources reconcile at that instant.
         *
         * intreq2 is read and cleared FIRST, before the arc can set it
         * again: it is a one-shot pipeline register, not a level.
         *
         * pbufld1 is DERIVED (M-2b): the figure prints a bare `pbufld`
         * here, and the glossary defines pbufld2 as the 010->011 signal
         * only, so the bare one can only be pbufld1.
         *
         * The last action is F-1's correction: napnav is NOT overlined
         * on the figure, so the everyday interrupt-driven word
         * interrupt - node00F2's "interrupts are generated on every
         * word transition" in manual mode - fires here, once per word.
         */
        {
            int consumed = (chipset->aud_intreq2[channel] != 0u);

            chipset->aud_intreq2[channel] = 0u;
            if (on && dat) {
                if (lenfin) {
                    chipset->aud_lencnt[channel] = chipset->aud_len[channel];
                    chipset->aud_intreq2[channel] = 1u;
                } else {
                    chipset->aud_lencnt[channel]--;
                }
                chipset->aud_datpend[channel] = 0u;
            }
            aud_pbufld1(chipset, channel);
            if (on && napnav) {
                aud_raise_dr(chipset, channel, lenfin);
            }
            chipset->aud_percnt_stored[channel] = chipset->aud_per[channel];
            if (consumed && on && napnav) {
                aud_ir(chipset, channel, changed);      /* block done */
            }
            if (napnav && !on) {
                aud_ir(chipset, channel, changed);      /* manual, per word */
            }
            chipset->aud_state[channel] = (uint8_t)AM_CHIPSET_AUD_OUT_HI;
        }
        return;
    }
}

/*
 * R0432 (ADR-0041 Decision 2) - THE ONE PLACE A QUIESCENCE BIT IS EVER
 * SET, and the one place the predicate is spelled.
 *
 * The mask is a CACHE of a definition, so the definition exists exactly
 * once, in this function, and every other site only CLEARS. A reader
 * who wants to know what `aud_quiet` means reads these three
 * conditions and nothing else.
 *
 * IT IS CALLED AFTER aud_arc, NEVER BEFORE. The arc is what moves the
 * channel; re-deriving before it would cache the answer to last colour
 * clock's question. Called from aud_tick alone, immediately after the
 * one aud_arc call site there is - which is what lets ADR-0029 D2's
 * arc-by-arc transcription, with its eight returns, stay untouched
 * (Gate 2 attempt 1's C-3).
 *
 * The third condition is the one worth reading twice: see the field's
 * own comment in am_chipset.h for why an equality between two counters
 * belongs in a predicate about idleness.
 */
static void aud_requiet(am_chipset_t *chipset, unsigned channel)
{
    uint8_t bit = (uint8_t)(1u << channel);

    if (chipset->aud_state[channel] == (uint8_t)AM_CHIPSET_AUD_IDLE
            && !aud_on(chipset, channel)
            && chipset->aud_percnt_stored[channel] == chipset->aud_per[channel]) {
        chipset->aud_quiet |= bit;
    } else {
        chipset->aud_quiet &= (uint8_t)~bit;
    }
}

/*
 * R0559 (ADR-0041 Amendment A1 D4, RATIFIED 2026-11-15) - THE PAYMENT. For
 * each channel whose quiet bit is clear, the stored counter is decremented
 * by the debt (modulo 2^16, as the decrement is), and the debt becomes 0.
 * aud_lazy_left is NOT touched: a payment changes the representation, not
 * the horizon. Called from exactly three places, all in this file: the
 * evaluated colour clock in aud_tick (O1), the AUDx case (O2) and the DMACON
 * clause (O3) of am_chipset_custom_write; no other code pays
 * (check_audio_lazy_structure.sh (b)2). The debt is owed by exactly the
 * channels that are non-quiet now, because both sites that change the
 * non-quiet set pay first (A1 D4, D7.5).
 */
static void aud_lazy_pay(am_chipset_t *chipset)
{
    uint32_t debt = chipset->aud_lazy_debt;
    unsigned channel;

    if (debt == 0u) {
        return;
    }
    for (channel = 0u; channel < 4u; channel++) {
        if ((chipset->aud_quiet & (uint8_t)(1u << channel)) == 0u) {
            chipset->aud_percnt_stored[channel] = (uint16_t)(chipset->aud_percnt_stored[channel] - debt);
        }
    }
    chipset->aud_lazy_debt = 0u;
}

/*
 * R0559 (ADR-0041 Amendment A1 D4, D5 O7) - THE EXACT COUNTER, without
 * paying: the declaration in am_chipset.h carries the contract.
 */
uint16_t am_chipset_aud_percnt(const am_chipset_t *chipset, unsigned channel)
{
    uint16_t stored = chipset->aud_percnt_stored[channel];

    if ((chipset->aud_quiet & (uint8_t)(1u << channel)) != 0u) {
        return stored;
    }
    return (uint16_t)(stored - chipset->aud_lazy_debt);
}

/*
 * R0559 (ADR-0041 Amendment A1 D5 O5): am_chipset_state_equal's three ranges
 * end at aud_lazy_debt, so the two representation fields must stay the
 * struct's last bytes - nothing may follow aud_lazy_left, not a member and
 * not padding, or it would fall outside the comparison unseen.
 *   [R0561, 2026-11-15 - ADR-0022 Amendment A1 D2, RATIFIED with his "R0561:
 *   ratifico; Q1 a; Q2 a; Q3 b; Q4 a" (Q4 a amends ADR-0041 A1 D2 and D5
 *   O5): the paragraph above is SUPERSEDED. The audio pair is no longer the
 *   struct's last bytes: cia_lazy_debt and cia_lazy_left follow it, and the
 *   assertion below, which said "aud_lazy_debt and aud_lazy_left must be
 *   am_chipset_t's last bytes (ADR-0041 A1 D5 O5)" and pinned
 *   offsetof(aud_lazy_left) + 4 == sizeof(am_chipset_t), is RESTATED to pin
 *   the ADJACENCY of the four representation fields - aud_lazy_left follows
 *   aud_lazy_debt (R0559's own order, kept), cia_lazy_debt follows
 *   aud_lazy_left, cia_lazy_left follows cia_lazy_debt - and that
 *   cia_lazy_left ends the struct with no padding after it. Pinning only the
 *   end would let a member inserted between aud_lazy_left and cia_lazy_debt
 *   fall outside every compared range, unseen: am_chipset_state_equal's last
 *   range still ends at aud_lazy_debt (ADR-0022 A1 D5 O6). Annotated, not
 *   deleted.]
 */
_Static_assert(offsetof(am_chipset_t, aud_lazy_left) == offsetof(am_chipset_t, aud_lazy_debt) + sizeof(uint32_t)
               && offsetof(am_chipset_t, cia_lazy_debt) == offsetof(am_chipset_t, aud_lazy_left) + sizeof(uint32_t)
               && offsetof(am_chipset_t, cia_lazy_left) == offsetof(am_chipset_t, cia_lazy_debt) + sizeof(uint32_t)
               && offsetof(am_chipset_t, cia_lazy_left) + sizeof(uint32_t) == sizeof(am_chipset_t),
               "aud_lazy_debt, aud_lazy_left, cia_lazy_debt, cia_lazy_left must be adjacent and am_chipset_t's last bytes "
               "(ADR-0041 A1 D5 O5 as amended by ADR-0022 A1 D2)");

/*
 * R0561 (ADR-0022 Amendment A1 D3, D4, RATIFIED 2026-11-15: "R0561: ratifico;
 * Q1 a; Q2 a; Q3 b; Q4 a") - THE CIAs' DEFERRED E TICKS: the payment, the
 * horizon, and the three entries through which everything outside this file
 * reaches a CIA's deferred state.
 *
 * THE PAYMENT applies the debt to BOTH CIAs (one E stream feeds both) through
 * am_cia_advance - exactly debt applications of am_cia_e_tick, Lemma L1 - and
 * clears it. It does NOT touch cia_lazy_left: a payment changes the
 * representation, not the horizon (findings 5.2, L2 (b)). `static`, and
 * called from exactly three places, all in this file: the evaluated E tick
 * in am_chipset_tick (O1), am_chipset_cia_read (O2) and am_chipset_cia_write
 * (O3); no other code pays (tests/check_cia_lazy_structure.sh (b)).
 */
static void cia_lazy_pay(am_chipset_t *chipset)
{
    if (chipset->cia_lazy_debt == 0u) {
        return;
    }
    am_cia_advance(&chipset->cia_a, chipset->cia_lazy_debt);
    am_cia_advance(&chipset->cia_b, chipset->cia_lazy_debt);
    chipset->cia_lazy_debt = 0u;
}

/*
 * THE HORIZON (A1 D3): H = the earlier of the two CIAs' horizons; the next
 * min(H - 1, AM_CIA_LAZY_CAP) E ticks are pure and the one after is
 * evaluated (the event's own tick when left = H - 1; a cap evaluation when
 * the cap binds). Armed only on the exact state: after the evaluated tick
 * (which pays first) and after a write (which pays first).
 */
static void cia_lazy_arm(am_chipset_t *chipset)
{
    uint32_t ha = am_cia_horizon(&chipset->cia_a);
    uint32_t hb = am_cia_horizon(&chipset->cia_b);
    uint32_t h = (ha < hb) ? ha : hb;

    chipset->cia_lazy_left = (h - 1u < AM_CIA_LAZY_CAP) ? h - 1u : AM_CIA_LAZY_CAP;
}

/*
 * O2 - the 68000's CIA read: pay, then read that chipset's own CIA `which`.
 * A read of ICR clears icr_data and irq_line, which do not change the
 * horizon (A1 invariant 1): no re-arm. am_chipset.h states the contract.
 */
am_status_t am_chipset_cia_read(am_chipset_t *chipset, unsigned which, uint8_t reg, uint8_t *out)
{
    if (chipset == NULL || which >= 2u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    cia_lazy_pay(chipset);
    return am_cia_read((which == 0u) ? &chipset->cia_a : &chipset->cia_b, reg, out);
}

/*
 * O3 - the 68000's CIA write: pay, write, RE-ARM, in that order (D7.3: a
 * barrier can follow the write with no E tick in between, and the exact view
 * is exact there only because the debt was paid on the state BEFORE the
 * write and the horizon re-derived from the state AFTER it). The re-arm runs
 * whether or not the write succeeded; the write's status is returned
 * unchanged (am_memory.c's early return keeps its test on it).
 */
am_status_t am_chipset_cia_write(am_chipset_t *chipset, unsigned which, uint8_t reg, uint8_t value)
{
    am_status_t status;

    if (chipset == NULL || which >= 2u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    cia_lazy_pay(chipset);
    status = am_cia_write((which == 0u) ? &chipset->cia_a : &chipset->cia_b, reg, value);
    cia_lazy_arm(chipset);
    return status;
}

/*
 * O8 - THE EXACT CIA, without paying: the stored CIA `which` advanced by the
 * debt, in a copy. The one function that reads the representation to produce
 * an exact view; non-mutating.
 */
am_status_t am_chipset_cia_exact(const am_chipset_t *chipset, unsigned which, am_cia_t *out)
{
    if (chipset == NULL || out == NULL || which >= 2u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    memcpy(out, (which == 0u) ? &chipset->cia_a : &chipset->cia_b, sizeof(*out));
    am_cia_advance(out, chipset->cia_lazy_debt);
    return AM_OK;
}

/*
 * ONE COLOUR CLOCK OF AUDIO DMA - four channels, service then arc.
 *
 * THE ORDER WITHIN THE COLOUR CLOCK IS SERVICE FIRST (M-10's pin): a
 * word delivered at the slot is available to the arcs of the SAME
 * colour clock, which is CC-22's same-CCK delivery, and D9's "in state
 * 001" is read before any arrival-driven transition can change it.
 *
 * THE ORDER AMONG THE FOUR CHANNELS IS ASCENDING, AND IT IS
 * LOAD-BEARING. Until R0432 this comment said the order was FREE and
 * gave a reason - "a back-up latch neither channel's arcs read within
 * the same colour clock, because both are consumed at reload points of
 * the receiving channel's own later arcs". THAT REASON IS FALSE, and
 * the claim it supported is false with it. Channel x's attach delivery
 * writes channel x+1's PERIOD or VOLUME latch, and the receiving
 * channel's 000 self-arc IS a reload point and IS in the same colour
 * clock; so is its own percntrld at 010->011. Rebuilding this loop
 * DESCENDING and changing nothing else makes two attach-linked
 * channels at equal periods diverge on 321 of 600 colour clocks and
 * never re-converge - a guest-observable difference (R0432's Gate 2
 * attempt 2). The order was therefore already load-bearing at R0413,
 * before this release existed, and ADR-0029 D7's "their order among
 * themselves is FREE - stated, not accidental" is AMENDED (a
 * ratification act of 2026-09-04, taken together with ADR-0041's).
 *
 * The parts of the old reasoning that ARE true survive: the channels
 * touch disjoint INTREQ bits (7+x), disjoint state, and disjoint slots
 * ($0D + 2x, so at most one channel can be served in any colour clock).
 * The attach delivery is the one thing that crosses channels, and it is
 * exactly what the order settles.
 *
 * R0432 ADDS A SECOND DEPENDENCY ON THE SAME ORDER: `aud_quiet` is read
 * PER ITERATION and never snapshotted before the loop, so the delivery -
 * which routes through am_chipset_custom_write and clears the receiving
 * channel's bit there - lands before channel x+1's own iteration reads
 * the mask. Snapshot the mask and the receiving channel is skipped for
 * one colour clock; the ungated model does not skip it.
 *
 * No enable gate wraps this loop, and the absence is still deliberate:
 * AUDxON is a PER-CHANNEL condition on the arcs themselves (the
 * figure's own causes), not a freeze switch like SPREN. A channel whose
 * DMA is turned off in mid-output stays in the main loop until its own
 * exit arc fires - node00E1's documented behaviour, and it would be
 * lost to an early return keyed on the enable.
 *
 * WHAT R0432 ADDS IS NOT AN ENABLE GATE (ADR-0041, amending ADR-0029's
 * reasoning in place rather than contradicting it). The gate is keyed
 * on QUIESCENCE - the channel's own STATE being 000, its DMA being off
 * AND its period counter already equalling its period register - so a
 * channel in the main loop with DMA off is not quiescent and runs
 * exactly as before, and a channel in 000 whose AUDxON has just become
 * true has had its bit cleared by the DMACON write itself. For a
 * quiescent channel the ungated colour clock does precisely one thing,
 * `aud_percnt := aud_per`, which is a no-op exactly when the third term
 * holds; aud_service returns at its first line (aud_dr == 0 ||
 * !aud_on - the second holds by definition) before any side effect,
 * including the dma_slot_taken write. So the skip is an EQUIVALENCE at
 * every instant, not an approximation.
 *
 * R0559 (ADR-0041 Amendment A1, RATIFIED 2026-11-15: "R0559 A1: ratifico;
 * ordine audio; Q1 a; Q2 a; Oracolo no; Q3 b") - THE COUNTDOWN DEFERRED. One
 * quantity only (A1 D1): the period counter's decrement of a NON-QUIET
 * channel in state 010 or 011 whose counter is neither 1 nor 0 - exactly the
 * case R0481 proved is aud_arc's whole effect (below). Every arc, transition,
 * request, aud_service and its slot claim, AUDxIR raise and the IPL of the
 * same tick, sample change, aud_requiet and every write is still evaluated at
 * the Reference's own colour clock. The state is two counts of CALLS of this
 * function, no clock read (A1 D2, D7.1): aud_lazy_debt (skipped colour clocks
 * not yet subtracted from the non-quiet channels' stored counters) and
 * aud_lazy_left (how many more may be skipped).
 *
 *   - A SKIPPED colour clock (left != 0, hpos outside the slot window) moves
 *     one from left to debt and returns: nothing else happens on it in the
 *     model (A1 D3).
 *   - THE SLOT WINDOW, $0D..$13 (AM_CHIPSET_AUD_SLOT0 + 2 x (4 - 1)), is
 *     always evaluated: aud_service runs at $0D + 2x and may take the slot
 *     (dma_slot_taken, which the Blitter reads). The window is fixed (A1 D3).
 *   - AN EVALUATED colour clock pays the debt FIRST (aud_lazy_pay: every
 *     counter exact again), runs the loop below UNCHANGED, and then sets the
 *     horizon: a channel whose counter reads p performs percnt-- on the next
 *     p - 1 colour clocks and its arc on the p-th, so left = min(p) - 1 over
 *     the non-quiet channels skips only clocks on which no arc fires, and the
 *     p-th clock is evaluated with the counter exact - the arc sees perfin at
 *     the same colour clock as before. left = 0 when no non-quiet channel
 *     remains, or when one is not in 010/011, or when one's counter is 0 (a
 *     period register of 0 wraps and runs 65,536 counts, F-17; counter 1
 *     gives min - 1 = 0 by the formula).
 *
 * Correct for EVERY period the model stores, 0 and 1 included (ADR-0029
 * D2/F-17: AUDxPER is stored raw). The writes that can change the horizon's
 * premises pay and clear it (the AUDx case, the DMACON clause: O2, O3);
 * INTREQ, INTENA and ADKCON writes change inputs read only at an arc. The
 * closed set of observation points is A1 D5's table, held by
 * tests/check_audio_lazy_structure.sh; aud_tick stays ONE function, and in
 * it nothing reads aud_percnt_stored before the payment.
 */
static void aud_tick(am_chipset_t *chipset, const struct am_timing *timing,
                     const struct am_memory *storage, int *changed)
{
    unsigned channel;
    uint32_t horizon;

    if (chipset->aud_quiet == 0x0Fu) {
        return;         /* all four in 000, DMA off, counters loaded */
    }
    if (chipset->aud_lazy_left != 0u
            && (unsigned)((unsigned)timing->hpos - (unsigned)AM_CHIPSET_AUD_SLOT0)
               > 2u * (4u - 1u)) {
        chipset->aud_lazy_left--;   /* a pure-countdown colour clock (A1 D3) */
        chipset->aud_lazy_debt++;
        return;
    }
    aud_lazy_pay(chipset);          /* O1: the debt, now (A1 D4) */
    for (channel = 0u; channel < 4u; channel++) {
        if ((chipset->aud_quiet & (uint8_t)(1u << channel)) != 0u) {
            continue;
        }
        if (timing->hpos
                == (uint16_t)(AM_CHIPSET_AUD_SLOT0 + (uint16_t)(2u * channel))) {
            aud_service(chipset, channel, storage);
        }
        /*
         * R0481 - THE COUNTDOWN FAST PATH, and it changes NOTHING observable.
         *
         * In the two output states (010 and 011) with the period counter not
         * yet at 1, aud_arc's whole effect is `aud_percnt--`: both cases open
         * with `if (!perfin) { percnt--; return; }`. But it reached that line
         * only after evaluating `on`, `napnav` (two ADKCON tests), `lenfin`
         * and `dat` - ALL PURE READS - and was followed by aud_requiet, which
         * in an output state can only re-clear a quiet bit that is already
         * clear (a channel with its bit set never gets here: the `continue`
         * above skips it, and the bit is set only in 000 with DMA off).
         *
         * So this performs the SAME decrement at the SAME colour clock and
         * skips only computations with no side effect. Every field of the
         * channel holds the same value after every colour clock as before
         * this release; nothing is deferred, batched or made lazy, which is
         * why no ADR moves. Equivalence is argued here and PROVED in the
         * release: the audio suite unchanged, and a per-step hash of the
         * audio state over 10,000 frames of a four-channel demo, identical
         * between the two builds.
         * [R0559 / ADR-0041 Amendment A1, RATIFIED 2026-11-15, annotated in
         * place and not deleted: "nothing is deferred, batched or made lazy"
         * is true of R0481 and FALSE OF R0559, which defers exactly this
         * decrement between observation points (the header of this function);
         * A1 is the amendment R0481 said such a change would need. This fast
         * path still runs, on the evaluated colour clocks.]
         *
         * WHY IT MATTERS: a channel's state changes once per period - at
         * least 124 colour clocks - yet this loop ran the full arc every
         * colour clock for every active channel.
         * [R0559 / ADR-0041 A1.1: "at least 124 colour clocks" is node0016's
         * ADVICE (the smallest period that SHOULD be placed in AUDxPER), not a
         * hardware clamp: the model stores and runs any period, 0 and 1
         * included (AUDxPER's case in am_chipset_custom_write, ADR-0029
         * D2/F-17).] On Capricorn One that was
         * about a quarter of the machine's whole cost, and the measured bound
         * on removing it took the demo's worst phase from 0.87x to ~1.25x on
         * the board (docs/research/2026-09-21_performance_evaluation.md).
         */
        {
            uint8_t st = chipset->aud_state[channel];

            if ((st == (uint8_t)AM_CHIPSET_AUD_OUT_HI
                        || st == (uint8_t)AM_CHIPSET_AUD_OUT_LO)
                    && chipset->aud_percnt_stored[channel] != 1u) {
                chipset->aud_percnt_stored[channel]--;
                continue;
            }
        }
        aud_arc(chipset, channel, changed);
        aud_requiet(chipset, channel);
    }
    /*
     * R0559 (ADR-0041 Amendment A1 D3) - THE HORIZON, on the state the loop
     * leaves (every counter exact: the debt was paid above). min(counter) - 1
     * over the non-quiet channels; 0 if any non-quiet channel is not in
     * 010/011 or has a counter of 0, and 0 if none is non-quiet.
     */
    horizon = UINT32_MAX;
    for (channel = 0u; channel < 4u; channel++) {
        uint8_t st;

        if ((chipset->aud_quiet & (uint8_t)(1u << channel)) != 0u) {
            continue;
        }
        st = chipset->aud_state[channel];
        if ((st != (uint8_t)AM_CHIPSET_AUD_OUT_HI && st != (uint8_t)AM_CHIPSET_AUD_OUT_LO)
                || chipset->aud_percnt_stored[channel] == 0u) {
            horizon = 0u;
            break;
        }
        if ((uint32_t)chipset->aud_percnt_stored[channel] - 1u < horizon) {
            horizon = (uint32_t)chipset->aud_percnt_stored[channel] - 1u;
            if (horizon == 0u) {
                /*
                 * P1 - THE PASS STOPS AT THE FLOOR (R0559's rework,
                 * 2026-11-15, after the board visit of 2026-11-15 and
                 * Francesco's "Q1 a"). 0 is the least value the horizon can
                 * take: a later channel either lowers it (it cannot go below
                 * 0) or sets it to 0 by the branch above, so the value D3
                 * states is unchanged and the remaining channels need not be
                 * read. Why it matters: on Spooky Town's t = 10 (about 79
                 * fields) all four channels run at AUDxPER = 1, every counter
                 * is 1 and the horizon 0 on every colour clock, nothing is
                 * skipped, and this pass walked all four channels after
                 * reaching 0 on the first - work the unchanged machine did
                 * not do, on 227 colour clocks a line (the research on branch
                 * research-t10, c15c7539, docs/research/t10_spooky/
                 * findings.md; on the board R0559 F read lead_min_us -37 ms
                 * there, against -1.3 ms before R0559). Held by
                 * tests/check_audio_lazy_structure.sh (e).
                 */
                break;
            }
        }
    }
    chipset->aud_lazy_left = (horizon == UINT32_MAX) ? 0u : horizon;
}

/*
 * ONE COLOUR CLOCK OF DISK DMA (R0416, ADR-0031 Decisions 3 and 4) -
 * THE MODEL'S FIRST MEMORY-WRITING DMA CHANNEL, and the reason this
 * release's storage view is no longer const (D9).
 *
 * THE RUN CONDITION, attempt 1's B-3 and node0193's own DMAON: the
 * TRANSFER acts only while the controller is ARMED and BOTH DMACON bits
 * are set. A mid-transfer clear of either SUSPENDS it - words stop
 * moving, `dsk_active`, `dsk_lencnt` and `dsk_synced` all hold, and
 * re-setting the bits resumes - because DMAON is a live three-way AND
 * and the transfer tracks it. This is a THIRD gate shape beside BPLEN's
 * per-slot skip and SPREN's whole-channel freeze, and it is stated
 * rather than assumed.
 *
 * THE INPUT PATH IS NOT HERE, and that is M-6 rather than an omission:
 * arriving words are am_chipset_disk_input's, ungated by arming or by
 * DMACON. Only what happens AT THE SLOT is this function's.
 *
 * ONE WORD PER SLOT, three slots per line ($07/$09/$0B - R0414's
 * corrected anchors, whose first consumer this is). The rate that
 * results is an ALLOCATION CEILING, never a fidelity claim (D8, m-8):
 * the physical MFM rate is drive-side and unmodelled.
 *
 * IT NEEDS NO `bpl_claimed`, for the same structural reason the audio
 * channels do not (ADR-0029 D6, applied again): the three disk slots
 * are ODD - so the 68000 and the Copper never had them (F-6/F-CP11) -
 * and they sit structurally below any DDF program's first fetch cell
 * ($0B < $18, R0414's clamp invariant), so no bitplane claim can ever
 * reach them. It denies nobody and nobody denies it.
 *
 * INFALLIBILITY (design Sec 3's rule) HOLDS, and the argument is the
 * WRITER's now rather than the reader's: the gate, the direction test
 * and the counter are arithmetic on this struct's own fields and the
 * clock's; the transfer is ONE am_memory_storage_read16 or ONE
 * am_memory_storage_write16 on a pointer masked to
 * AM_CHIPSET_BPL_PT_MASK - inside the 512 KB chip window BY
 * CONSTRUCTION - on a view already tested for NULL; and
 * am_memory_storage_write16 decodes through resolve_cycle, which is
 * bus-blind, chipset-blind and overlay-blind (ADR-0016 U10), WHICH IS
 * WHY it cannot re-enter (M-13). No new failure mode reaches the
 * real-work path.
 *
 * A NULL STORAGE VIEW TRANSFERS NOTHING (the bench posture): nothing is
 * fetched or moved, the counter does not move, and a chipset ticking
 * with no machine around it behaves exactly as it did before the disk
 * controller existed. The input path stays live regardless, so on a
 * READ the FIFO fills and `dsk_overflows` climbs; on a WRITE the
 * serializer never starts, because only a fetch can start it, and
 * `writing` stays 1 for as long as the write is armed (A1.2 item 9).
 *
 * ====================================================================
 * R0464 (ADR-0031 Amendment A1, RATIFIED 2026-09-16) - WHAT CHANGED.
 *
 * The ratified engine moved ONE word per slot through a ONE-WORD
 * buffer. At a real drive's rate - one word per 112 CCK against three
 * slots on a 227-CCK line - that loses 48.9 % of read words and 65.5 %
 * of write words. A1 puts a THREE-WORD FIFO between the serializer and
 * the slots, and gives the write serializer ITS OWN CLOCK.
 *
 * SO THIS FUNCTION NOW HAS TWO STEPS, IN THIS ORDER (A1.2 item 6):
 *
 *   1. THE SLOT STEP, which is the ratified engine's work, gated as
 *      ratified: a read slot moves the OLDEST queued word to chip RAM;
 *      a write slot FETCHES one word into the queue while words remain
 *      and the queue has room. An empty queue (read) or a full one
 *      (write) leaves the slot OPEN - ADR-0036 D6's own rule, with one
 *      new observable on the write side.
 *   2. THE SERIALIZER BOUNDARY STEP, which is new, runs EVERY colour
 *      clock, and therefore CANNOT sit behind the ratified early
 *      returns: a write must complete on its own clock even when the
 *      controller is off-slot, suspended by DMACON, or handed a NULL
 *      storage view. That is why the gate, slot and NULL tests below
 *      are CONDITIONS ON THE SLOT STEP rather than returns from the
 *      function (specification Sec 2 constraint 5). No ratified
 *      behaviour moves with them, and `dma_slot_taken` still has
 *      exactly ONE set site in this function, so
 *      tests/check_blitter_structure.sh check (3) still counts four
 *      writers and ADR-0036 D11.7 is not amended.
 *
 * THE ORDER IS LOAD-BEARING: a start made by this colour clock's fetch
 * must have its first boundary in the SAME colour clock, which is what
 * the acceptance suite's oracle models.
 */

/*
 * THE SERIALIZER'S PERIOD, 112 CCK per word: ADKCON FAST's "two
 * microseconds per bit cell (usually MFM)" quantised at 7 CCK per cell
 * (G2b, ADR-0060 S6). C-F3, a CONVENTION: ADKCON FAST = 0 (four
 * microseconds, GCR) is NOT modelled - the serializer runs at 112 CCK
 * whatever FAST holds, because the drive's period is fixed at 112 and a
 * 224-CCK serializer would have every word stored twice.
 */
#define AM_CHIPSET_DSK_WSER_PERIOD 112u

/*
 * ONE SERIALIZER BOUNDARY (R0464, A1.2 item 6), and the three steps are
 * in the ADR's own order.
 *
 * WHO CLOCKS IT: the CONTROLLER, never the drive. Flow control is
 * Paula's, the drive interface has no handshake line, and ADKCON FAST
 * sets the bit cell - so a write must finish with DF0 deselected,
 * stopped, empty or ejected. Both emulators agree (WinUAE runs the
 * write serializer with every drive deselected, disk.cpp:4665-4671;
 * vAmiga schedules its byte event with or without a selected drive and
 * writes only `if (drive)`), and so does the ratified R0416 controller,
 * which completed a write with no drive at all.
 */
static void dsk_serializer_boundary(am_chipset_t *chipset, int *changed)
{
    uint16_t gate = (uint16_t)(AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_DSKEN);
    int gate_open = (chipset->dmacon & gate) == gate;
    int writing = (chipset->dsk_len & AM_CHIPSET_DSKLEN_WRITE) != 0u;

    if (chipset->dsk_wser_run == 0u) {
        return;                 /* the clock is stopped: no phase at all */
    }

    if (chipset->dsk_wser_cck == 0u) {
        /*
         * 1. THE PRESENTED WORD HAS FINISHED. It had a full period on
         *    the wire, which is exactly one drive word boundary.
         */
        chipset->dsk_wout_valid = 0u;

        if (chipset->dsk_active != 0u && writing && chipset->dsk_wstarted != 0u
                && chipset->dsk_fifo_n == 0u && chipset->dsk_lencnt == 0u) {
            /*
             * 2. COMPLETION, and it is NOT GATED BY DMACON. At this
             *    boundary nothing is queued and nothing is left to
             *    fetch, and the last presented word has already had its
             *    full period - so there is nothing for a suspend to
             *    suspend. DSKBLK fires ONE PERIOD AFTER THE LAST TAKE,
             *    so the drive has stored the last word before software
             *    can react: vAmiga's own comment rejects its
             *    alternative "because the disk IRQ would be triggered
             *    before the last byte has been written". WinUAE
             *    dissents by one period (DSKBLK at the take); vAmiga
             *    dissents further (at the last fetch). Convention.
             *
             *    `dsk_synced` clears WITH `dsk_active`, as ratified
             *    completion does in both directions.
             */
            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_DSKBLK);
            chipset->dsk_active = 0u;
            chipset->dsk_synced = 0u;
            *changed = 1;
        } else if (chipset->dsk_active != 0u && writing && gate_open
                   && chipset->dsk_wstarted != 0u) {
            /*
             * 3. OTHERWISE THE TAKE, and all four conditions are
             *    required: armed, the write direction, the DMACON gate
             *    (an ungated take would drain the queue during a
             *    suspend - WinUAE disk.cpp:3962) and STARTED. When any
             *    of them fails the boundary presents nothing and counts
             *    nothing.
             */
            if (chipset->dsk_fifo_n > 0u) {
                chipset->dsk_wout = chipset->dsk_fifo[0];
                chipset->dsk_fifo[0] = chipset->dsk_fifo[1];
                chipset->dsk_fifo[1] = chipset->dsk_fifo[2];
                chipset->dsk_fifo_n--;
                chipset->dsk_wout_valid = 1u;
            } else if (chipset->dsk_lencnt > 0u
                       && chipset->dsk_underruns < 0xFFFFu) {
                /*
                 * C-F2, DISCLOSED and SATURATING: the boundary presents
                 * nothing. Reachable under the same condition as C-F1 -
                 * a DMACON suspend covering a disk slot while the
                 * transfer is active, at 76 CCK per word or slower.
                 */
                chipset->dsk_underruns++;
            }
        }
    }

    /*
     * THE RUN CONDITION. The clock continues while a write is active or
     * a word is presented, and stops otherwise - so a write re-armed as
     * a READ stops it once the presented word finishes. A stopped clock
     * keeps no phase (the field is zeroed rather than frozen, so two
     * machines in the same state compare equal), and the next START
     * gives it one.
     */
    if ((chipset->dsk_active != 0u && writing) || chipset->dsk_wout_valid != 0u) {
        chipset->dsk_wser_cck =
            (uint8_t)((chipset->dsk_wser_cck + 1u) % AM_CHIPSET_DSK_WSER_PERIOD);
    } else {
        chipset->dsk_wser_run = 0u;
        chipset->dsk_wser_cck = 0u;
    }
}

static void dsk_tick(am_chipset_t *chipset, const struct am_timing *timing,
                     struct am_memory *storage, int *changed)
{
    uint16_t gate = (uint16_t)(AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_DSKEN);
    int gate_open = (chipset->dmacon & gate) == gate;
    int writing = (chipset->dsk_len & AM_CHIPSET_DSKLEN_WRITE) != 0u;
    int at_slot = (timing->hpos == AM_CHIPSET_DSK_SLOT0
                   || timing->hpos == (uint16_t)(AM_CHIPSET_DSK_SLOT0 + 2u)
                   || timing->hpos == (uint16_t)(AM_CHIPSET_DSK_SLOT0 + 4u));
    int transferred = 0;
    uint16_t word = 0u;

    /*
     * STEP 1 - THE SLOT. The ratified run condition, unchanged in
     * meaning and now spelled as a condition rather than three early
     * returns: the transfer acts only while the controller is ARMED and
     * BOTH DMACON bits are set, only at one of the three fixed slots,
     * and only with a storage view to move words through.
     */
    if (chipset->dsk_active != 0u && gate_open && at_slot && storage != NULL) {
        if (writing) {
            /*
             * THE WRITE ENGINE (F-DK8, D4): "Disk write (RAM -> disk if
             * 1)" (node0192's Table 8-6). One word out of chip RAM into
             * the QUEUE - the fetch is CAPPED by the remaining length
             * and by the room in the queue (WinUAE's cap,
             * disk.cpp:5041-5053), where the ratified engine fetched at
             * every slot. WORDSYNC does not gate a write - node0195
             * scopes it to "disk read of a word" (node0194) - so
             * nothing here consults the sync state.
             *
             * `dsk_dat` TAKES THE FETCHED WORD, which is the ratified
             * site kept exactly (A1.2 item 2); the serializer's take
             * below does not touch it. That is what makes DSKDATR
             * (CC-27) and WORDEQUAL (M-8) follow the FETCH cadence
             * during a write, leading the presented word by up to three.
             */
            if (chipset->dsk_lencnt > 0u && chipset->dsk_fifo_n < 3u) {
                (void)am_memory_storage_read16(storage, chipset->dsk_pt, &word);
                chipset->dsk_dat = word;
                chipset->dsk_fifo[chipset->dsk_fifo_n] = word;
                chipset->dsk_fifo_n++;
                chipset->dsk_pt =
                    (uint32_t)(chipset->dsk_pt + 2u) & AM_CHIPSET_BPL_PT_MASK;
                chipset->dsk_lencnt--;
                transferred = 1;
            }
            /*
             * THE SERIALIZER START (A1.2 item 6), THIS MODEL'S OWN
             * CONVENTION: after a fetch, the serializer starts once the
             * queue holds THREE words, or holds EVERY REMAINING word.
             * Arming falls anywhere in the slot window, so a serializer
             * started earlier underruns - the revision 2 sweep's
             * variant that started at the first $0B slot holding a word
             * gave 1,784 underruns at 112 CCK. WinUAE's nearest
             * analogue starts at the FIRST push and meets an empty FIFO
             * only because its line's three requests are all granted
             * within 4 CCK.
             *
             * A START THAT FINDS THE CLOCK STOPPED puts a boundary at
             * this instant; ONE THAT FINDS IT RUNNING LEAVES THE PHASE
             * ALONE, so a word still presented keeps its full period.
             * Re-phasing instead lost 40,770 presented words over 2.55
             * million measured write re-arms (A1.3). Arming alone never
             * starts it.
             */
            if (chipset->dsk_wstarted == 0u
                    && (chipset->dsk_fifo_n == 3u
                        || (chipset->dsk_lencnt == 0u && chipset->dsk_fifo_n > 0u))) {
                chipset->dsk_wstarted = 1u;
                if (chipset->dsk_wser_run == 0u) {
                    chipset->dsk_wser_run = 1u;
                    chipset->dsk_wser_cck = 0u;
                }
            }
        } else if (chipset->dsk_fifo_n > 0u) {
            /*
             * THE READ ENGINE (D3). The slot moves the OLDEST queued
             * word; a slot that finds the queue empty does nothing at
             * all and leaves itself open.
             *
             * THE WRITE ITSELF - R0416's structural centre, and the
             * FIRST of the two calls to am_memory_storage_write16 in
             * src/machine/ outside its own defining translation unit
             * (R0426's blitter is the second; ADR-0031 Decision 9's
             * "one licensed writer" became "two licensed writers, both
             * in am_chipset.c" at ADR-0036 D5).
             * tests/check_bus_discipline.sh's fourth check sweeps by
             * TRANSLATION UNIT and so still holds unchanged - which is
             * also why keeping the blitter in THIS file is load-bearing
             * rather than merely economical.
             */
            (void)am_memory_storage_write16(storage, chipset->dsk_pt,
                                            chipset->dsk_fifo[0]);
            chipset->dsk_fifo[0] = chipset->dsk_fifo[1];
            chipset->dsk_fifo[1] = chipset->dsk_fifo[2];
            chipset->dsk_fifo_n--;
            /*
             * "After each transfer occurs, the value of the pointer is
             * incremented" (node0192). The LENGTH is not decremented
             * here: on a read it was counted at ADMISSION, which is
             * what lets completion be "the slot that empties the queue
             * with nothing left to admit".
             */
            chipset->dsk_pt =
                (uint32_t)(chipset->dsk_pt + 2u) & AM_CHIPSET_BPL_PT_MASK;
            transferred = 1;
            if (chipset->dsk_fifo_n == 0u && chipset->dsk_lencnt == 0u) {
                /*
                 * DSKBLK, INTREQ bit 1, level 1: "when the DMA data is
                 * finished (length=0) it causes a disk block interrupt"
                 * (node0031). The controller stops and `dsk_synced`
                 * clears WITH `dsk_active`.
                 *
                 * WHAT THE MODEL DOES NOT DO: the manual's step 5 -
                 * "After the DMA is complete, set the DSKLEN register
                 * back to $4000" - is the PROGRAM's, and this function
                 * does not do it for them (m-17). `dsk_len` therefore
                 * still has bit 15 set here, which is why ONE further
                 * bit-15 write re-arms while the full pair is needed
                 * again after the program's own $4000.
                 *
                 * AND THE DISCLOSURE (D5, bug 2): the model ALWAYS
                 * reaches this point after exactly LENGTH words.
                 * node0192 documents that on real hardware "the last
                 * word in a disk-read DMA operation may not come in",
                 * in which case the counter never reaches zero and
                 * DSKBLK NEVER FIRES - software needs a timeout. That
                 * divergence is recorded, not modelled.
                 */
                chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_DSKBLK);
                chipset->dsk_active = 0u;
                chipset->dsk_synced = 0u;
                *changed = 1;
            }
        }

        /*
         * R0426 (ADR-0036 Decision 6) - THE SLOT IS SPENT, set at the
         * ONE site where the channel ACTUALLY TRANSFERS: a read slot
         * that moved a word, or a write slot that fetched one. A read
         * slot with an empty queue, and - NEW, and the one observable
         * A1 adds to the blitter's view - a WRITE slot with a full
         * queue or nothing left to fetch, leave the slot OPEN, which is
         * node012B's own rule ("If a device does not request one of its
         * allocated time slots, the slot is open for other uses").
         */
        if (transferred) {
            chipset->dma_slot_taken = 1u;
        }
    }

    /*
     * STEP 2 - THE SERIALIZER BOUNDARY, outside every one of the slot
     * step's conditions. This is what makes a write complete whatever
     * the drive does, and whatever DMACON does to the last word.
     */
    dsk_serializer_boundary(chipset, changed);
}


/*
 * ====================================================================
 * R0417 - PAULA'S UART (ADR-0032 Decisions 2, 3 and 5).
 *
 * THE MODEL'S FIRST BIT-SERIAL MACHINERY. Every engine before it moves
 * WORDS at slots the DMA grid allocates; this one moves BITS at a rate
 * a register defines, it owns no slot, it asks the arbiter for nothing,
 * and it can run with every DMA channel off. Its clock is node01A1's
 * own sentence and nothing else: "the value in this register, plus
 * one, is the number of color clocks between samples".
 *
 * R0434 (ADR-0043) - THE QUIESCENCE GATE, and the sentence above is
 * UNCHANGED AND SHARPENED by it rather than weakened. "It can run with
 * every DMA channel off" is still true, and the gate does not make it
 * conditional: `ser_quiet` is keyed on the two halves' OWN state -
 * ser_tsr/ser_dat/ser_tx_cnt and ser_rx_cnt/ser_rx_prev/ser_rxd - and
 * reads DMACON nowhere, exactly as this engine never has. A reader who
 * has just met an early return in ser_tick and wonders whether the UART
 * has acquired a DMA dependency is answered here: it has not. What the
 * gate skips is a colour clock on which the half it gates would perform
 * ONE IDEMPOTENT STORE and nothing else (F-SQ1, F-SQ4).
 * ====================================================================
 */

/*
 * THE BIT INTERVAL, in colour clocks, and THE ONLY PLACE THE +1 IS
 * SPELLED. node003E gives RATE as bits 14-0 and node01A1 gives the
 * rule; SERPER is stored raw so that this is the one line that has to
 * be right. A RATE of 0 is one colour clock per bit - the fastest the
 * register can express - and needs no special case, which is why no
 * clamp is invented on the write path either.
 */
static uint16_t ser_bit_interval(const am_chipset_t *chipset)
{
    return (uint16_t)((uint16_t)(chipset->ser_per & AM_CHIPSET_SERPER_RATE) + 1u);
}

/*
 * ONE COLOUR CLOCK OF TRANSMISSION (F-SR2, ADR-0032 Decision 2).
 *
 * THE PIN IS BIT 0 OF `ser_tsr`, which is what makes this whole
 * function fifteen lines: node01A4 says bits "are shifted out ... least
 * significant bit first", and the register's own empty posture is "a 1
 * bit present in the bit-shifted-out position, and the rest of the bits
 * are zeros" - so the bit-shifted-out position IS the pin, and the
 * empty posture IS the idle MARK level. No output latch and no phase
 * flag exist because neither has anything to hold.
 *
 * THE START BIT IS ENCODED BY PREPEND: at the move the shifter takes
 * `ser_dat << 1`, whose bit 0 is 0 and is therefore transmitted first.
 * node01A4's "a start bit is automatically generated" is thus a fact
 * about the shifter's contents rather than a state the machine passes
 * through - Alternative C's argument in its other direction.
 *
 * `ser_tx_cnt` COUNTS THE COLOUR CLOCKS OF THE CURRENT BIT, and 0 means
 * THE SHIFTER IS AT REST. That one convention is what makes a SERDAT
 * write restart transmission with no extra field: at rest every colour
 * clock is a bit boundary, so the first boundary after the write
 * performs the move. This is D2's "from the stopped state the SERDAT
 * write itself restarts the bit counter", with the counter and not a
 * flag as the memory.
 *
 * R0434's gate does not weaken that sentence, and the reason is worth
 * one line here because "every colour clock is a bit boundary" is now
 * true of colour clocks this function may not be called on: a SERDAT
 * write CLEARS `ser_quiet` bit 0 in the write itself (ADR-0043 D2), so
 * the colour clock after the write is always ungated and the first
 * boundary after the write is still the one that performs the move.
 * This function's body is unchanged by that release.
 *
 * THE ORDER AT A BOUNDARY IS CHECK-BEFORE, and it is Gate 2's B-2
 * executed rather than asserted: the terminal condition
 * `ser_tsr == $0001` is tested BEFORE any shift. Check-AFTER would
 * never terminate on the legal word $0001, and it would also emit a
 * phantom start bit, because shifting $0001 gives $0000 and the pin
 * would read 0 for a whole interval with nothing left to send.
 *
 * AND THE MOVE'S CONDITION IS THE SHIFTER HALF ALONE (M-18): the
 * shifter is what has to be empty for a word to enter it. Binding the
 * move to the FULL TSRE predicate - which also requires the buffer to
 * be empty - would deadlock transmission outright, since a pending word
 * makes that predicate false exactly when the move is wanted. TSRE's
 * two-clause predicate belongs to the REGISTER READ (D4), which is
 * where it lives.
 *
 * THE LOAD REPLACES THE SHIFT rather than following it. Doing both at
 * one boundary would truncate the previous word's stop bit; doing the
 * shift first would emit the phantom bit above. So a boundary is
 * exactly one of three things: a shift, a move, or a stop.
 *
 * TBE (INTREQ bit 0) FIRES AT THE MOVE, and that instant is the whole
 * of SRC-8's other half: node01A4 raises the interrupt "when SERDAT is
 * free" and the move is when it becomes free. It is an EDGE - a latch
 * set once - while SERDATR's bit 13 is the LEVEL `ser_dat == 0`, which
 * is why clearing INTREQ bit 0 leaves that bit reading 1.
 *
 * UARTBRK IS NOT HERE, deliberately: it masks the PIN
 * (am_chipset_serial_tx), never the shifter, so a break longer than one
 * character does not desynchronize the transmitter underneath it.
 *
 * ONE EDGE STATED RATHER THAN LEFT TO BE FOUND (Manifest Sec 7.2). The
 * documented SERDAT layout is "0 0 0 0 0 0 S D8...D0" (node003D), so
 * bits 15-10 are printed as zeros and a word with bit 15 set is outside
 * the register's stated format. The prepend below shifts it out, and
 * nothing pretends otherwise. The machine still TERMINATES on such a
 * word - measured, not assumed: $FFFF becomes $FFFE in the shifter and
 * reaches $0001 after fifteen shifts - so an undocumented write costs
 * fifteen bit times and never a hang.
 */
static void ser_tx(am_chipset_t *chipset, int *changed)
{
    if (chipset->ser_tx_cnt > 1u) {
        chipset->ser_tx_cnt = (uint16_t)(chipset->ser_tx_cnt - 1u);
        return;                 /* inside a bit interval - the pin holds */
    }
    /*
     * A BIT BOUNDARY: either the interval's last colour clock (count 1)
     * or the shifter at rest (count 0).
     */
    if (chipset->ser_tsr != AM_CHIPSET_SER_TSR_IDLE) {
        chipset->ser_tsr = (uint16_t)(chipset->ser_tsr >> 1);
        chipset->ser_tx_cnt = ser_bit_interval(chipset);
        return;
    }
    if (chipset->ser_dat == 0u) {
        chipset->ser_tx_cnt = 0u;       /* nothing to send - at rest */
        return;
    }
    chipset->ser_tsr = (uint16_t)(chipset->ser_dat << 1);
    chipset->ser_dat = 0u;
    chipset->ser_tx_cnt = ser_bit_interval(chipset);
    chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_TBE);
    *changed = 1;
}

/*
 * ONE COLOUR CLOCK OF RECEPTION (F-SR3, ADR-0032 Decision 3).
 *
 * THE RECEIVER HUNTS EDGES, NOT LEVELS, and `ser_rx_prev` is the whole
 * of that decision's cost: one byte of memory of the previous colour
 * clock's pin level. The alternative - starting a character whenever
 * the line is found low - is cheaper still and WRONG in a way this
 * release can demonstrate: UARTBRK holds TXD low indefinitely, and a
 * break looped back into RXD must produce ONE character and then
 * silence, not an endless stream of $00 (ADR-0032 D1, B-4).
 *
 * `ser_rx_cnt` IS ALSO THE "am I in a character" STATE, and that is why
 * eleven scalars close the table: 0 means hunting, nonzero means a
 * character is in progress. It is never 0 mid-character, because
 * CC-28's first interval is floor(3*(RATE+1)/2), which is at least 1
 * for every legal RATE.
 *
 * CONVENTION CC-28 - THE SAMPLING PHASE - and it is labelled a
 * convention because the corpus does not contain the answer (M-6:
 * "mid-bit" appears NOWHERE in it). node01A1 gives the INTERVAL between
 * samples and never the phase within a bit. This model takes the first
 * DATA sample floor(3*(RATE+1)/2) colour clocks after the start edge -
 * the start bit's own span plus half a bit, floored for odd intervals -
 * and every following sample one interval later. Trigger: hardware
 * evidence or a primary source on the phase; owner: the milestone
 * release flow.
 *
 * SRC-9 - WHERE THE BITS LAND - is a resolution and not a
 * transcription, because the two sources disagree and Gate 2 decided
 * between them on three grounds (F-SR1). Chapter 8's Table 8-9 wins:
 * with LONG clear the eight data bits land at 7-0 and the stop bit at
 * 8; with LONG set the ninth data bit takes 8 and the stop bit moves up
 * to 9. Both cases are ONE rule here - sample number k lands at bit k -
 * which is what makes the landing uniform rather than two cases: the
 * stop bit is simply the sample after the last data bit.
 *
 * THE STOP BIT IS SAMPLED AND STORED AND NEVER CHECKED (m-14b), and the
 * reason is the register rather than a choice: SERDATR HAS NO FRAMING
 * ERROR BIT. node01A2's "at least one stop bit is expected" invites a
 * check the hardware has nowhere to report, so this model stores what
 * arrived and reports nothing - a program that wants to know reads
 * bit 8 or 9 for itself.
 *
 * OVRUN IS AN INFERENCE AND IS LABELLED ONE (M-5): the manual gives a
 * DURATION - "the program has one character-receive time to read
 * SERDATR before OVERRUN occurs" - and this model renders it as the
 * mechanism that duration describes, namely a character COMPLETING
 * while INTREQ bit 11 is still pending. The overrun character LOADS
 * `ser_datr` and the unread one is destroyed - CONVENTION CC-29, its
 * own row: "another byte of data was received before the previous byte
 * was picked up" does not say which of the two survives, and the new
 * word being present is the deterministic rendering. Trigger: hardware
 * evidence; owner: the milestone release flow.
 *
 * RBF IS RAISED HERE AND NOWHERE ELSE - not at the seam, which raises
 * nothing and adds no derivation point (m-14d). It folds into the
 * tick's own `changed` flag, so ADR-0023 Decision 3's "exactly two
 * derivation points" stays true and unamended.
 */
static void ser_rx(am_chipset_t *chipset, int *changed)
{
    uint8_t level = (uint8_t)((chipset->ser_rxd != 0u) ? 1u : 0u);
    uint16_t interval = ser_bit_interval(chipset);
    uint8_t data_bits =
        (uint8_t)(((chipset->ser_per & AM_CHIPSET_SERPER_LONG) != 0u) ? 9u : 8u);

    if (chipset->ser_rx_cnt == 0u) {
        /* HUNTING. node01A2: a character begins with a start bit, and a
         * start bit is the line LEAVING the mark level. */
        if (chipset->ser_rx_prev != 0u && level == 0u) {
            chipset->ser_rsr = 0u;
            chipset->ser_rx_nbits = 0u;
            chipset->ser_rx_cnt = (uint16_t)((3u * (uint32_t)interval) / 2u);
        }
        chipset->ser_rx_prev = level;
        return;
    }

    chipset->ser_rx_cnt = (uint16_t)(chipset->ser_rx_cnt - 1u);
    if (chipset->ser_rx_cnt != 0u) {
        chipset->ser_rx_prev = level;
        return;                 /* between samples */
    }

    /* A SAMPLE INSTANT. Sample k lands at bit k - SRC-9 as one rule. */
    if (level != 0u) {
        chipset->ser_rsr = (uint16_t)(chipset->ser_rsr
                                      | (uint16_t)(1u << chipset->ser_rx_nbits));
    }
    if (chipset->ser_rx_nbits < data_bits) {
        chipset->ser_rx_nbits = (uint8_t)(chipset->ser_rx_nbits + 1u);
        chipset->ser_rx_cnt = interval;
        chipset->ser_rx_prev = level;
        return;
    }

    /*
     * THAT SAMPLE WAS THE STOP BIT: the character is complete. The
     * overrun test reads INTREQ bit 11 BEFORE this character raises it,
     * because afterwards it would always be pending and every character
     * would overrun.
     */
    if ((chipset->intreq & AM_CHIPSET_INT_RBF) != 0u) {
        chipset->ser_ovrun = 1u;
    }
    chipset->ser_datr = (uint16_t)(chipset->ser_rsr & AM_CHIPSET_SERDATR_DATA);
    chipset->ser_rsr = 0u;
    chipset->ser_rx_nbits = 0u;
    chipset->ser_rx_cnt = 0u;   /* back to hunting */
    chipset->ser_rx_prev = level;
    chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_RBF);
    *changed = 1;
}

/*
 * THE TWO RE-DERIVATIONS (R0434, ADR-0043 D2), AND THEY ONLY EVER SET.
 *
 * Each is called from ser_tick immediately after its own half's arc has
 * run, and each recomputes that half's bit from ADR-0043 D1's own
 * definition - three compares for the transmitter, two for the
 * receiver. This is THE ONLY PLACE EITHER BIT IS SET outside
 * am_chipset_init and am_chipset_reset.
 *
 * THEY ARE `|=`-ONLY AND NEVER CLEAR, and that is a decision rather
 * than a shortcut (ADR-0043 D2, Gate 2 attempt 2's C-6). Each is
 * entered only when its bit is ALREADY 0 - that is precisely the
 * condition under which ser_tick ran the arc - so a set-only helper is
 * exact. Written as a full re-assignment (`flag = predicate ? 1 : 0`)
 * they would behave identically and would introduce a THIRD and a
 * FOURTH place where the flag is cleared, falsifying the statement
 * ADR-0043 D5 pins and the new suite's structural site count checks:
 * ser_quiet is CLEARED in exactly two places (the SERDAT write case and
 * am_chipset_serial_rx) and SET in exactly four. R0433's rendering R-4,
 * applied for the same reason.
 *
 * EACH READS ONLY ITS OWN HALF'S FIELDS, which is what keeps the two
 * halves' order FREE - see ser_tick below. ser_requiet_tx reads
 * ser_tsr, ser_dat and ser_tx_cnt; ser_requiet_rx reads ser_rx_cnt,
 * ser_rx_prev and ser_rxd. The two sets are disjoint, and each is
 * disjoint from the other half's arc's writes, so the gate adds NO
 * CROSS-HALF READ - the opposite of what R0432 found in ADR-0029 D7,
 * and the reason ADR-0043 annotates ADR-0032 D7 rather than amending
 * it.
 *
 * THE COMPARISON ser_rx_prev == ser_rxd IS EXACT, not a truncation:
 * both fields are normalised to 0 or 1 at every writer - the seam
 * stores (level != 0), ser_rx stores its own normalised `level`, and
 * reset and init store 1.
 */
static void ser_requiet_tx(am_chipset_t *chipset)
{
    if (chipset->ser_tsr == AM_CHIPSET_SER_TSR_IDLE
            && chipset->ser_dat == 0u
            && chipset->ser_tx_cnt == 0u) {
        chipset->ser_quiet |= 0x01u;
    }
}

static void ser_requiet_rx(am_chipset_t *chipset)
{
    if (chipset->ser_rx_cnt == 0u
            && chipset->ser_rx_prev == chipset->ser_rxd) {
        chipset->ser_quiet |= 0x02u;
    }
}

/*
 * ONE COLOUR CLOCK OF THE UART (ADR-0032 Decision 7 - CORRECTED FROM
 * "Decision 6" at R0434: item 6 of ADR-0032 is the REGISTER TABLE
 * ("SERDAT $030 W ... Three rows; ADKCON bit 11 consumed") and item 7
 * is the ordering decision this comment is about ("ser_tick with
 * aud/dsk before derive_ipl; ordering among the three FREE"). Both
 * items were read before the citation was changed; Gate 2 attempt 1's
 * O-6 and attempt 2's bounded remediation. The same stale citation
 * survives in tests/machine/test_serial_uart.c, which ADR-0043 D5 puts
 * out of bounds - dispositioned in R0434's sweep, not edited here).
 *
 * Two halves that share a register pair and nothing else, so the order
 * between them is FREE, and it is stated as such (Manifest Sec 16.4):
 * the transmitter touches ser_dat/ser_tsr/ser_tx_cnt and INTREQ bit 0,
 * the receiver touches the other seven fields and INTREQ bit 11, and
 * neither reads anything the other writes within a colour clock. The
 * transmitter runs first because D5's polling contract is written about
 * it.
 *
 * R0434 (ADR-0043 D3) RE-VERIFIED THAT FREEDOM RATHER THAN INHERITING
 * IT, because a gate is exactly the kind of change that erodes an
 * ordering claim quietly: each half's flag is re-derived from THAT
 * HALF'S OWN FIELDS immediately after THAT HALF'S arc, so neither
 * re-derivation reads anything the other half writes, and swapping the
 * two blocks below still gives identical state at every instant. The
 * freedom ADR-0032 D7 gives ser_tick AMONG ITS NEIGHBOURS is untouched
 * for the same reason: this gate reads only serial fields.
 *
 * THE GATE ITSELF (ADR-0043 D1/D3). A transmitter AT REST spends its
 * colour clock performing `ser_tx_cnt = 0`, and a receiver HUNTING ON
 * AN UNCHANGED PIN spends its colour clock performing
 * `ser_rx_prev = ser_rxd`; each is a no-op exactly when the last term
 * of its half's predicate holds, neither sets `changed`, neither raises
 * TBE or RBF, and neither touches any other field (F-SQ1). So a half
 * whose bit is set may be skipped entirely, and when BOTH are set the
 * whole function returns at its first line - which is what an idle
 * machine does on every one of its colour clocks. The measurement that
 * asked for this: the ungated engine cost 87.7 ns/CCK of the idle
 * guest's 1,042 on the reference target, essentially the whole gap the
 * audio and Denise gates left above the floor.
 *
 * INFALLIBILITY (design Sec 3's rule) HOLDS TRIVIALLY, and this is the
 * easiest case the tick has: every line above is arithmetic on this
 * struct's own fields. THE UART TOUCHES NO STORAGE AT ALL - no fetch,
 * no write, not even a NULL view to check - so ADR-0031 Decision 9's
 * read-only-by-discipline residual and tests/check_bus_discipline.sh's
 * fourth check are untouched by this release, and by R0434 too.
 */
static void ser_tick(am_chipset_t *chipset, int *changed)
{
    if (chipset->ser_quiet == 0x03u) {
        return;                         /* at rest AND hunting on an unchanged pin */
    }
    if ((chipset->ser_quiet & 0x01u) == 0u) {
        ser_tx(chipset, changed);
        ser_requiet_tx(chipset);        /* the one place bit 0 is SET */
    }
    if ((chipset->ser_quiet & 0x02u) == 0u) {
        ser_rx(chipset, changed);
        ser_requiet_rx(chipset);        /* the one place bit 1 is SET */
    }
}

/*
 * ====================================================================
 * R0426 - THE BLITTER (ADR-0036 Decisions 3, 4, 5, 6, 7, 8).
 *
 * The machine's LAST Agnus DMA engine and its FOURTH engine class. The
 * five before it are fixed-slot or fixed-class participants; this one is
 * none of those, and the four differences are what made it new
 * architecture rather than another channel:
 *
 *   IT HAS NO SLOT OF ITS OWN. Bitplanes, Copper, sprites, disk and
 *   audio each own positions on R0395's frozen grid. The blitter takes
 *   ANY OPEN SLOT - odd or even, in any class the fixed engines leave
 *   unused this colour clock (node012B: "If a device does not request
 *   one of its allocated time slots, the slot is open for other uses").
 *   Its bus behaviour is therefore a function of EVERY OTHER ENGINE's
 *   behaviour in the same colour clock, which is why blt_tick runs LAST
 *   and why that placement is a CONSTRAINT rather than a convention.
 *
 *   IT IS A PRIORITY PARTICIPANT WITH A YIELD RULE. Display > Copper >
 *   blitter > 68000 (node012B: "The lowest priorities are assigned to
 *   the blitter and the 68000, in that order"), and with BLTPRI = 0 it
 *   releases the next OPEN slot, at either parity, after the 68000 has
 *   been "unsatisfied for three consecutive memory cycles" - three
 *   colour clocks (D7 as amended by A2, R0496, C-BL22). No engine before
 *   it had a decision to make ABOUT the CPU.
 *
 *   IT WRITES MEMORY AT A PROGRAM-CHOSEN ADDRESS STREAM - the SECOND
 *   storage-writing participant after the disk channel, and the first
 *   whose write timing a program can observe with ordinary loads.
 *
 *   ITS PER-WORD CYCLE COUNT VARIES WITH THE CHANNEL MIX (Table 6-2):
 *   two slots to four, with a one-word write pipeline and a terminal
 *   flush.
 *
 * THE SPECIFICATION IS ADR-0036 D3-D8, and this file transcribes it
 * rather than paraphrasing it. Where a decision is a CONVENTION the
 * comment says so and names it (C-BL1 .. C-BL19), so the divergence
 * from silence stays visible in the code and not only in a document.
 *
 * IT STAYS IN am_chipset.c, AND THAT IS LOAD-BEARING RATHER THAN MERELY
 * ECONOMICAL (ADR-0036 D5): tests/check_bus_discipline.sh's fourth
 * check sweeps src/machine/ by TRANSLATION UNIT and exempts this file
 * BY NAME as the licensed storage writer, so a future split into an
 * am_blitter.c would trip the guard. Recorded here so a later
 * maintenance release discovers the coupling in a comment and not in a
 * failing check.
 * ====================================================================
 */

/*
 * THE BLITCON FIELDS, IN ONE SPELLING (ADR-0036 D3/D4, F-BL2/F-BL3).
 *
 * FCI IS BIT 2, and that is an adjudication rather than a reading:
 * node001A's register map prints FCI 02 / IFE 03 / EFE 04, while
 * node0122's prose calls FCI "bit 3". The register summary wins (Gate 0
 * protocol, family B-ii); the prose is the recorded outlier.
 *
 * BLTCON1 BIT 1 IS TWO DIFFERENT BITS depending on bit 0: DESC while
 * LINE = 0, SING (ONEDOT) while LINE = 1. Both names are here, and
 * every consumer tests LINE first.
 */
#define BLT_CON0_ASH(c)   ((uint8_t)(((c) >> 12) & 0x000Fu))
#define BLT_CON1_BSH(c)   ((uint8_t)(((c) >> 12) & 0x000Fu))
#define BLT_USEA          ((uint16_t)0x0800u)
#define BLT_USEB          ((uint16_t)0x0400u)
#define BLT_USEC          ((uint16_t)0x0200u)
#define BLT_USED          ((uint16_t)0x0100u)
#define BLT_LF(c)         ((uint8_t)((c) & 0x00FFu))
#define BLT_EFE           ((uint16_t)0x0010u)  /* BLTCON1 bit 4 */
#define BLT_IFE           ((uint16_t)0x0008u)  /* BLTCON1 bit 3 */
#define BLT_FCI           ((uint16_t)0x0004u)  /* BLTCON1 bit 2 - node001A */
#define BLT_DESC          ((uint16_t)0x0002u)  /* BLTCON1 bit 1, LINE = 0 */
#define BLT_LINE          ((uint16_t)0x0001u)  /* BLTCON1 bit 0 */
#define BLT_SIGN          ((uint16_t)0x0040u)  /* BLTCON1 bit 6, LINE = 1 */
#define BLT_SUD           ((uint16_t)0x0010u)  /* BLTCON1 bit 4, LINE = 1 */
#define BLT_SUL           ((uint16_t)0x0008u)  /* BLTCON1 bit 3, LINE = 1 */
#define BLT_AUL           ((uint16_t)0x0004u)  /* BLTCON1 bit 2, LINE = 1 */
#define BLT_SING          ((uint16_t)0x0002u)  /* BLTCON1 bit 1, LINE = 1 */

/*
 * THE SHIFTER'S ROTATION, ONE SPELLING FOR THREE CALLERS (ADR-0036 D3
 * step 0 and convention C-BL13; Amendment A1, C-BL20): the BLTADAT and
 * BLTBDAT loads call it with the count in force at the write, and
 * blt_start calls it once more with LINE = 1, where the start bit is
 * rot16(blt_adat, START as of BLTSIZE).
 *
 * Both halves of the 32-bit shifter hold the written word and the whole
 * is rotated RIGHT by the count - which is what makes it a rotation
 * rather than a shift, and the reason it is a rotation is the LINE
 * texture: rotatebits.asm loads BLTBDAT with BSH = 15 and needs all
 * sixteen bits to survive, which a zero fill would not allow.
 *
 * THE DIRECTION FOLLOWS DESC AS OF THE CALL (C-BL13, attempt-1 c10),
 * and only while LINE = 0: with LINE = 1 that bit is SING and the
 * rotation is always rightward. That is why blt_start's LINE caller
 * needs no direction of its own (A1.2, C-9): LINE is 1 at that moment,
 * and ror16($8000, START) = $8000 >> START, the pixel's bit.
 */
static uint16_t blt_rot16(const am_chipset_t *chipset, uint16_t value, uint8_t count)
{
    uint8_t n = (uint8_t)(count & 0x0Fu);
    int left = ((chipset->blt_con1 & BLT_LINE) == 0u)
               && ((chipset->blt_con1 & BLT_DESC) != 0u);

    if (n == 0u) {
        return value;
    }
    if (left) {
        return (uint16_t)(((uint32_t)value << n) | ((uint32_t)value >> (16u - n)));
    }
    return (uint16_t)(((uint32_t)value >> n) | ((uint32_t)value << (16u - n)));
}

/*
 * A MODULO, AS THE HARDWARE CONSUMES IT (F-BL5): signed 16-bit with bit
 * 0 ignored - node012D, "The least significant bit of all pointers and
 * modulos is ignored". The clear happens BEFORE the sign extension, so
 * $FFFF is -2 and not -1.
 */
static int32_t blt_modulo(uint16_t raw)
{
    return (int32_t)(int16_t)(uint16_t)(raw & 0xFFFEu);
}

/*
 * THE MINTERM (ADR-0036 D3 step 5, F-BL2's Table 6-1), evaluated
 * BITWISE over all sixteen bits at once.
 *
 * node011C's truth table numbers the LF positions with A as the MSB:
 * bit 7 = ABC, 6 = AB~C, 5 = A~BC, 4 = A~B~C, 3 = ~ABC, 2 = ~AB~C,
 * 1 = ~A~BC, 0 = ~A~B~C. Three checks the corpus supplies for free:
 * $CA = AB + ~AC (node011F's cookie-cut, and rotatebits.asm's $0BCA),
 * $FA = A + C (simpleline.asm's $0BFA), $4A = AB~C + ~AC (node001A's
 * line XOR form).
 */
static uint16_t blt_minterm(uint8_t lf, uint16_t a, uint16_t b, uint16_t c)
{
    uint16_t na = (uint16_t)~a;
    uint16_t nb = (uint16_t)~b;
    uint16_t nc = (uint16_t)~c;
    uint16_t d = 0u;

    if ((lf & 0x80u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & b  & c )); }
    if ((lf & 0x40u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & b  & nc)); }
    if ((lf & 0x20u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & nb & c )); }
    if ((lf & 0x10u) != 0u) { d = (uint16_t)(d | (uint16_t)(a  & nb & nc)); }
    if ((lf & 0x08u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & b  & c )); }
    if ((lf & 0x04u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & b  & nc)); }
    if ((lf & 0x02u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & nb & c )); }
    if ((lf & 0x01u) != 0u) { d = (uint16_t)(d | (uint16_t)(na & nb & nc)); }
    return d;
}

/*
 * THE PER-WORD SLOT TEMPLATE (ADR-0036 D5, F-BL8, node012A's tick rule -
 * four ticks per word, +2 with B, +2 with C and D both; one slot = two
 * ticks = one colour clock).
 *
 *     [A if A in U][B if B in U][C if C in U][D if D in U]
 *     [IDLE x (N - count so far)],   N = 2 + [B in U] + [C in U and D in U]
 *
 * THE TEMPLATE HOLDS N SLOTS FOR EVERY WORD, THE LAST INCLUDED, and that
 * is convention C-BL19 taken against six printed rows of Table 6-2
 * (C, 8, 6, 4, 2, 1) which truncate the last word's trailing idles.
 * node012A's cost rule has no last-word exception, the table calls
 * itself an illustration, and a last-word rule that depends on the USE
 * code - six codes truncate, nine do not - is more state than the
 * uniform template. THE TRUNCATION IS OBSERVABLE and is not hidden:
 * BBUSY's clear and the BLIT latch land up to two colour clocks later
 * under the model than under those six printed rows. Trigger: a hardware
 * bus trace of a blit tail.
 *
 * EVERY ENTRY HOLDS A SLOT, IDLE INCLUDED - C-BL1, REVERSED from the
 * Gate 0 record's draft on two primary statements: BLTPRI is "preventing
 * micro from stealing any bus cycles while blitter DMA is running"
 * (node002F), and with nasty on the blitter will "keep the bus for every
 * available Chip memory cycle" (node012B). Idle cycles are Table 6-2's
 * own "-" entries, part of the blit's cycle; a blit that gave them away
 * would let the micro steal cycles while blitter DMA is running, which
 * is the thing node002F says BLTPRI prevents.
 * [R0549 / ADR-0036 Amendment A3 (decisions of Francesco 2026-11-01,
 * D1 (a)): superseded for the CLAIM - every entry still needs and takes
 * an open slot, but only a step that moves a word claims it; "stealing"
 * is read as taking a cycle the blitter would use, and the A500 shows
 * the 68000 in the idle ones (C-BL1 rewritten; blt_tick's tail).]
 */
static void blt_build_sequence(am_chipset_t *chipset)
{
    uint16_t con0 = chipset->blt_con0;
    uint8_t n;
    uint8_t len = 0u;

    if ((chipset->blt_con1 & BLT_LINE) != 0u) {
        /*
         * LINE MODE: exactly four slots per pixel (node012A: 8 ticks per
         * pixel), [C-fetch or IDLE][IDLE][IDLE][D-write or IDLE] -
         * convention C-BL3, the read-early/write-late shape of the area
         * pipeline with the PIXEL'S OWN WRITE IN ITS OWN CYCLE, which is
         * what lets two consecutive pixels in one word see each other. A
         * and B never reach memory whatever USEA/USEB say (C-BL14). No
         * flush: the blit completes at the last pixel's D slot.
         */
        chipset->blt_seq[0] = (uint8_t)(((con0 & BLT_USEC) != 0u)
                                        ? AM_CHIPSET_BLT_STEP_C
                                        : AM_CHIPSET_BLT_STEP_IDLE);
        chipset->blt_seq[1] = (uint8_t)AM_CHIPSET_BLT_STEP_IDLE;
        chipset->blt_seq[2] = (uint8_t)AM_CHIPSET_BLT_STEP_IDLE;
        chipset->blt_seq[3] = (uint8_t)(((con0 & BLT_USED) != 0u)
                                        ? AM_CHIPSET_BLT_STEP_D
                                        : AM_CHIPSET_BLT_STEP_IDLE);
        chipset->blt_seq[4] = (uint8_t)AM_CHIPSET_BLT_STEP_NONE;
        chipset->blt_seq_len = 4u;
        chipset->blt_seq_pos = 0u;
        return;
    }

    n = (uint8_t)(2u
                  + (((con0 & BLT_USEB) != 0u) ? 1u : 0u)
                  + ((((con0 & BLT_USEC) != 0u) && ((con0 & BLT_USED) != 0u)) ? 1u : 0u));

    if ((con0 & BLT_USEA) != 0u) { chipset->blt_seq[len++] = (uint8_t)AM_CHIPSET_BLT_STEP_A; }
    if ((con0 & BLT_USEB) != 0u) { chipset->blt_seq[len++] = (uint8_t)AM_CHIPSET_BLT_STEP_B; }
    if ((con0 & BLT_USEC) != 0u) { chipset->blt_seq[len++] = (uint8_t)AM_CHIPSET_BLT_STEP_C; }
    if ((con0 & BLT_USED) != 0u) { chipset->blt_seq[len++] = (uint8_t)AM_CHIPSET_BLT_STEP_D; }
    while (len < n) { chipset->blt_seq[len++] = (uint8_t)AM_CHIPSET_BLT_STEP_IDLE; }
    chipset->blt_seq[4] = (uint8_t)AM_CHIPSET_BLT_STEP_NONE;
    chipset->blt_seq_len = len;
    chipset->blt_seq_pos = 0u;
}

/*
 * THE BLTSIZE WRITE (ADR-0036 D2), the one register whose write STARTS
 * something.
 *
 * w = bits 5-0 with 0 meaning 64, h = bits 15-6 with 0 meaning 1024
 * (F-BL4) - the arithmetic that makes the printed listing's own
 * "do a 1024x64 word blit (128K)" a BLTSIZE of $0000.
 *
 * BBUSY IS SET AT THE WRITE, and the chip generation is why: the A500 is
 * a Fat Agnus 8370/8371 (node0005), and node0123's Fat Agnus statement
 * is the one that applies. node0123's double-btst idiom ("The first
 * 'test' of the blitter done bit may not return the correct result, but
 * the second will") is offered for the OLDER Agnus and discriminates
 * nothing here - it is a COMPATIBILITY check in the acceptance suite,
 * not a probe of this instant.
 *
 * blt_a_old AND blt_b_old GO TO ZERO because "For the first word of the
 * blit, zeros are shifted in" (node011F) - and they are NOT reset per
 * row, because "on all other rows the blitter will shift in the bits
 * that it shifted out of the previous row".
 *
 * A WRITE WHILE BBUSY = 1 RESTARTS THE BLIT, by running this same path:
 * convention C-BL6, over node0124's "none of the blitter registers
 * should be written" and node005D's "unpredictable results".
 *
 * WITH LINE = 1 THE START BIT IS SET HERE (ADR-0036 Amendment A1, C-BL20):
 * blt_a_hold := rot16(blt_adat, START), START = BLTCON0 bits 15-12 as in
 * force at this write, through blt_rot16 (rightward, LINE being 1). The
 * rotation the BLTADAT load made (C-BL13) is SUPERSEDED - as D3 step 0
 * already has A's load-time value superseded per word in AREA mode - so
 * a LINE blit starts at START's bit whatever order the program wrote
 * BLTCON0 and BLTADAT in (Kickstart 1.3 writes BLTADAT first) and whether
 * or not it wrote BLTADAT since its previous LINE blit (Kickstart's
 * second-plane blit does not: the continuation case). The ratified D4
 * rendered that order as the load's stale rotation; the ROM draws a
 * closed outline on the machine it shipped in (A1.5's evidence class,
 * admitted by Francesco 2026-09-10 as a secondary source), which that
 * rendering cannot. AN AREA BLTSIZE LEAVES blt_a_hold AS THE LOAD LEFT
 * IT; the first word re-derives it (D3 step 2). Trigger: C-BL20's
 * register row.
 */
static void blt_start(am_chipset_t *chipset, uint16_t size)
{
    uint16_t w = (uint16_t)(size & 0x003Fu);
    uint16_t h = (uint16_t)((size >> 6) & 0x03FFu);

    chipset->blt_width = (uint16_t)((w == 0u) ? 64u : w);
    chipset->blt_height = (uint16_t)((h == 0u) ? 1024u : h);
    chipset->blt_word = 0u;
    chipset->blt_row = 0u;
    chipset->blt_a_old = 0u;
    chipset->blt_b_old = 0u;
    chipset->blt_d_pending = 0u;
    chipset->blt_line_dot_done = 0u;
    chipset->blt_busy = 1u;
    chipset->blt_zero = 1u;
    chipset->blt_deny_count = 0u;
    if ((chipset->blt_con1 & BLT_LINE) != 0u) {
        chipset->blt_a_hold =
            blt_rot16(chipset, chipset->blt_adat, (uint8_t)((chipset->blt_con0 >> 12) & 0x000Fu));
    }
    blt_build_sequence(chipset);
}

/*
 * ONE WORD OF THE AREA DATAPATH (ADR-0036 D3 steps 1-9), evaluated ONCE
 * per word at the instant blt_step fixes.
 *
 * A IS RE-DERIVED PER WORD WHETHER OR NOT USEA IS SET, and that is a
 * FINDING rather than a convention (the Gate 0 record's F-BL6 is
 * annotated with it). node011F's "About disabling" says "Disabling a
 * channel simply turns off the memory fetches for that channel; all
 * other operations are still performed, only from a constant value
 * stored in the channel's data register", and it is written for the A
 * row mask of Figure 6-4, whose "alternative but more subtle way" (A
 * preloaded $FFFF, ASH 5, AFWM $FFFF, ALWM $FE00) the manual states is
 * equivalent to ASH 0 / AFWM $07FF / ALWM $FFF0 on a two-word row. Only
 * this rule reproduces it: word 0 = $07FF, word 1 = $FFF0, the next
 * row's word 0 = $07FF again. The acceptance suite asserts both forms
 * produce identical rows.
 *
 * B IS PRESENTED AS LOADED when USEB is clear - node011F's warning
 * example, "the resulting BDATA that is used is "1<<4"", which is the
 * count at the LOAD and not at use. The two channels therefore follow
 * DIFFERENT rules, each on its own worked example, and the
 * cross-application is C-BL13's conventional residue: the corpus has two
 * general statements that conflict for a disabled channel with a
 * non-zero shift, and exactly one worked example each, on different
 * channels.
 *
 * THE MASKS ARE APPLIED BEFORE THE SHIFTER (Figure 6-13, node011F:
 * "These masks are "anded" with the source data, before any shifts are
 * applied"), and the MASKED word is what feeds "A old" - the figure's
 * mask-OR output goes to both.
 */
static void blt_area_word(am_chipset_t *chipset)
{
    uint16_t con0 = chipset->blt_con0;
    uint16_t con1 = chipset->blt_con1;
    uint8_t ash = BLT_CON0_ASH(con0);
    uint8_t bsh = BLT_CON1_BSH(con1);
    int desc = ((con1 & BLT_DESC) != 0u);
    uint16_t w = chipset->blt_word;
    uint16_t last = (uint16_t)(chipset->blt_width - 1u);
    uint16_t a_src = chipset->blt_adat;
    uint16_t a;
    uint16_t b;
    uint16_t c;
    uint16_t d;
    unsigned ch;

    /* Step 1: the A input and its two masks (w counts words IN FETCH
     * ORDER, so in descending mode the FIRST-word mask lands on the
     * row's rightmost word - node0120). Both apply when W = 1. */
    if (w == 0u) { a_src = (uint16_t)(a_src & chipset->blt_afwm); }
    if (w == last) { a_src = (uint16_t)(a_src & chipset->blt_alwm); }

    /* Step 2: the A barrel shifter, the 32-bit {old, new} window. With
     * ASH = 0 both forms reduce to a_src. */
    if (!desc) {
        a = (uint16_t)((((uint32_t)chipset->blt_a_old << 16) | (uint32_t)a_src) >> ash);
    } else {
        a = (uint16_t)(((((uint32_t)a_src << 16) | (uint32_t)chipset->blt_a_old) << ash) >> 16);
    }
    chipset->blt_a_old = a_src;
    chipset->blt_a_hold = a;

    /* Step 3: B. Shifted per word only when the channel is ENABLED; with
     * USEB clear the load-time value stands (node011F's warning). No
     * masks - the masks are A's alone (Figure 6-13). */
    if ((con0 & BLT_USEB) != 0u) {
        if (!desc) {
            b = (uint16_t)((((uint32_t)chipset->blt_b_old << 16) | (uint32_t)chipset->blt_bdat) >> bsh);
        } else {
            b = (uint16_t)(((((uint32_t)chipset->blt_bdat << 16) | (uint32_t)chipset->blt_b_old) << bsh) >> 16);
        }
        chipset->blt_b_old = chipset->blt_bdat;
        chipset->blt_b_hold = b;
    } else {
        b = chipset->blt_b_hold;
    }

    /* Step 4: C has no shifter and no mask. */
    c = chipset->blt_cdat;

    /* Step 5: the minterm. */
    d = blt_minterm(BLT_LF(con0), a, b, c);

    /*
     * Step 6: AREA FILL (node0122), verified bit-exactly against all
     * four of the manual's own worked words. The carry is reloaded from
     * FCI at word 0 of EVERY ROW - "the starting fill state beginning at
     * the rightmost edge of each line" - and then chains bit 0 upward
     * within the word and word to word within the row.
     *
     * IFE WINS WHEN BOTH IFE AND EFE ARE SET (C-BL15): the corpus
     * defines neither the combination nor a priority, and the inclusive
     * form is the exclusive form OR-ed with the carry, so it is the
     * superset - the reading that invents the least.
     *
     * THE MECHANISM RUNS WHATEVER DESC IS, and the consequence is
     * REPRODUCED RATHER THAN PAPERED OVER (C-BL15's other half): in
     * ascending mode the carry chains from a word to the word to its
     * RIGHT, which is exactly why node012D says fill "only works
     * correctly in descending mode".
     */
    if ((con1 & (BLT_IFE | BLT_EFE)) != 0u) {
        uint16_t out = 0u;
        unsigned i;

        if (w == 0u) {
            chipset->blt_fill_carry = (uint8_t)(((con1 & BLT_FCI) != 0u) ? 1u : 0u);
        }
        for (i = 0u; i < 16u; i++) {
            uint8_t in = (uint8_t)((d >> i) & 1u);
            uint8_t bit = (uint8_t)(((con1 & BLT_IFE) != 0u)
                                    ? (uint8_t)(in | chipset->blt_fill_carry)
                                    : (uint8_t)(in ^ chipset->blt_fill_carry));

            chipset->blt_fill_carry = (uint8_t)(chipset->blt_fill_carry ^ in);
            if (bit != 0u) { out = (uint16_t)(out | (uint16_t)(1u << i)); }
        }
        d = out;
    }

    /*
     * Step 7: ZERO DETECT, on the FILL OUTPUT, on every word, and
     * WHETHER OR NOT USED - node0126: "zero bits for all destination
     * bits, even if those destination bits are not written due to the D
     * DMA channel being disabled".
     */
    if (d != 0u) { chipset->blt_zero = 0u; }

    /*
     * Step 8: the destination pipeline. The WRITE happens in a later
     * slot (D5); what happens now is the latch and the address, and the
     * pointer advances in step 9 so that node0020's "after the blitter
     * is finished, it will contain the last data address (plus increment
     * and modulo)" holds whatever the flush timing.
     */
    if ((con0 & BLT_USED) != 0u) {
        chipset->blt_d_hold = d;
        chipset->blt_d_addr = chipset->blt_pt[3];
        chipset->blt_d_pending = 1u;
    }

    /*
     * Step 9: the pointer advance, for each channel that TRANSFERRED
     * this word. A DISABLED CHANNEL'S POINTER DOES NOT MOVE (C-BL17):
     * "no memory cycles will be executed for that channel" (node011B),
     * and a pointer that is never used has no reason to change.
     */
    for (ch = 0u; ch < 4u; ch++) {
        int32_t delta;

        if ((con0 & (uint16_t)(BLT_USEA >> ch)) == 0u) { continue; }
        delta = desc ? -2 : 2;
        if (w == last) {
            delta += desc ? -blt_modulo(chipset->blt_mod[ch]) : blt_modulo(chipset->blt_mod[ch]);
        }
        chipset->blt_pt[ch] = (uint32_t)((uint32_t)((int32_t)chipset->blt_pt[ch] + delta)
                                         & AM_CHIPSET_BPL_PT_MASK);
    }
}

/*
 * ONE PIXEL OF THE LINE DATAPATH (ADR-0036 D4), evaluated at the pixel's
 * FOURTH slot so that the pixel's own write is in its own cycle.
 *
 * THE MACHINE IS BRESENHAM, AND IT IS SCALE-FREE (C-BL4 as rewritten by
 * ADR-0036 Amendment A1): it follows the SIGN of the accumulator and adds
 * the programmed modulos, so ANY CONSISTENT SETUP TRIPLE draws the same
 * line. node0128/node0129 give a consistent 2x triple (BLTAPTL = 4dy -
 * 2dx, BLTAMOD = 4(dy - dx), BLTBMOD = 4dy); Kickstart 1.3's line routine
 * a consistent 1x one (2dy - dx, 2(dy - dx), 2dy); node0020's "(2Y-X)"
 * with node001F's "(4Y-4X) and (4Y)" pairs a 1x accumulator with 2x
 * modulos, which is consistent at no scale. The accumulator IS BLTAPTL -
 * node0020, "used as an accumulator register" - so the program's
 * initial SIGN is simply the sign of the value it loaded, and a program
 * loading an inconsistent SIGN is followed for the first pixel only.
 *
 * OCTANT DECODING (F-BL3, derived on all eight rows of Table 6-3 against
 * Figure 6-8): SUD = 1 iff the major axis is horizontal, AUL = 1 iff the
 * major step is negative (left, or up), SUL = 1 iff the minor step is
 * negative.
 *
 * THE TEXTURE IS ONE BIT, REPLICATED (C-BL5). Pixel k reads bit 0 of the
 * load-rotated B value, which rotates LEFT one bit after every pixel -
 * unfolded, bit ((BSH - k) mod 16) of the word the program wrote. With
 * BSH = 15 that is bit 15-k, which is what rotatebits.asm's stated
 * purpose requires. The B WORD presented to the minterm is that single
 * bit replicated across all sixteen: a rotation of the whole word cannot
 * place texture bit (15-k) at the pixel position (15-START) for every
 * START, yet the listing transposes correctly for any bit number.
 *
 * TIE RULE: SIGN = 0 for acc = 0 (node0129's "< 0" test), so a zero
 * error term takes the minor step - C-BL4's tie convention, trigger a
 * hardware pixel dump of a line with a zero initial term. THE TIE IS
 * CONSEQUENTIAL FOR THE BOOT SCREEN (Amendment A1): it places one pixel
 * each of Kickstart 1.3's lines #27 (a zero initial term) and #33 (one
 * zero term mid-line), and test_blitter_line_kickstart marks both as
 * asserting the convention, not a hardware fact.
 *
 * THE START BIT IS NOT DERIVED HERE: blt_start sets blt_a_hold for a
 * LINE blit (C-BL20), and this function only moves it.
 */
static void blt_line_pixel(am_chipset_t *chipset, struct am_memory *storage)
{
    uint16_t con0 = chipset->blt_con0;
    uint16_t con1 = chipset->blt_con1;
    uint16_t a = (uint16_t)(chipset->blt_a_hold & chipset->blt_afwm & chipset->blt_alwm);
    uint16_t b = (uint16_t)(((chipset->blt_b_hold & 1u) != 0u) ? 0xFFFFu : 0x0000u);
    uint16_t c = chipset->blt_cdat;
    uint16_t d = blt_minterm(BLT_LF(con0), a, b, c);
    int sud = ((con1 & BLT_SUD) != 0u);
    int aul = ((con1 & BLT_AUL) != 0u);
    int sul = ((con1 & BLT_SUL) != 0u);
    int horiz_left;
    int horiz;
    int vert_up;
    int i;

    if (d != 0u) { chipset->blt_zero = 0u; }

    /*
     * THE WRITE, and ONEDOT suppresses the WRITE ONLY - not the slot and
     * not the pixel. node001A's SING: "Single bit per horizontal line
     * for use with subsequent area fill".
     */
    /* R0504 (2026-09-29, ratified by Francesco in the release document):
     * in LINE mode the write is enabled by USEC, not USED - the corpus
     * prescribes both set and is silent on either alone; WinUAE 975a167c
     * blitter.cpp:729 and vAmiga 7ae95310 SlowBlitter.cpp:1449 agree, and
     * State of the Art's dancers ($xA4A, no USED) are drawn only this way.
     * Convention C-BL23; trigger: a hardware capture of a LINE blit with
     * exactly one of USEC/USED set. */
    if ((con0 & BLT_USEC) != 0u
            && !(((con1 & BLT_SING) != 0u) && chipset->blt_line_dot_done != 0u)) {
        (void)am_memory_storage_write16(storage, chipset->blt_pt[3], d);
        chipset->blt_line_dot_done = 1u;
    }

    /*
     * THE ADVANCE, AFTER the pixel, so pixel 0 is (x1, y1) exactly. The
     * two steps are taken in node0129's own order: the minor step and
     * BLTAMOD when SIGN is clear, BLTBMOD alone when it is set; then the
     * major step always; then SIGN is recomputed from the accumulator.
     *
     * Each of the two steps is applied through the same pair of
     * primitives below, so "which axis" and "which direction" are
     * decided once each, from SUD/AUL/SUL, and never spelled twice.
     */
    for (i = 0; i < 2; i++) {
        int major = (i == 1);

        if (i == 0) {
            if ((con1 & BLT_SIGN) == 0u) {
                chipset->blt_pt[0] =
                    (uint32_t)((uint32_t)((int32_t)chipset->blt_pt[0]
                                          + blt_modulo(chipset->blt_mod[0]))
                               & AM_CHIPSET_BPL_PT_MASK);
            } else {
                chipset->blt_pt[0] =
                    (uint32_t)((uint32_t)((int32_t)chipset->blt_pt[0]
                                          + blt_modulo(chipset->blt_mod[1]))
                               & AM_CHIPSET_BPL_PT_MASK);
                continue;       /* SIGN set: no minor step this pixel */
            }
        }

        horiz = major ? sud : !sud;
        horiz_left = major ? aul : sul;
        vert_up = major ? aul : sul;

        if (horiz) {
            /*
             * A HORIZONTAL STEP MOVES THE PIXEL BIT - node001A, "The A
             * bit is automatically moved across the word by the
             * hardware" - and when the bit leaves the word the C and D
             * pointers follow it to the next word.
             * [R0556 / ADR-0036 Amendment A4 (D4-A4): C follows it; the
             * D moves below are DEAD STORES since A4 - the pixel step's
             * last statement sets D := C - kept, by Francesco's R3 a,
             * as the smallest correct change.]
             */
            if (!horiz_left) {
                chipset->blt_a_hold = (uint16_t)(chipset->blt_a_hold >> 1);
                if (chipset->blt_a_hold == 0u) {
                    chipset->blt_a_hold = 0x8000u;
                    chipset->blt_pt[2] = (uint32_t)((chipset->blt_pt[2] + 2u)
                                                    & AM_CHIPSET_BPL_PT_MASK);
                    chipset->blt_pt[3] = (uint32_t)((chipset->blt_pt[3] + 2u)    /* dead store: D4-A4 */
                                                    & AM_CHIPSET_BPL_PT_MASK);
                }
            } else {
                chipset->blt_a_hold = (uint16_t)((uint32_t)chipset->blt_a_hold << 1);
                if (chipset->blt_a_hold == 0u) {
                    chipset->blt_a_hold = 0x0001u;
                    chipset->blt_pt[2] = (uint32_t)((chipset->blt_pt[2] - 2u)
                                                    & AM_CHIPSET_BPL_PT_MASK);
                    chipset->blt_pt[3] = (uint32_t)((chipset->blt_pt[3] - 2u)    /* dead store: D4-A4 */
                                                    & AM_CHIPSET_BPL_PT_MASK);
                }
            }
        } else {
            /*
             * A VERTICAL STEP MOVES C AND D BY BLTCMOD, BOTH - BLTDMOD
             * IS NOT CONSULTED IN LINE MODE (ADR-0036 Amendment A1,
             * C-BL21). node0129's setup loads BLTCMOD = BLTDMOD, where
             * the two renderings agree; Kickstart 1.3 never writes
             * BLTDMOD (0 in all 28 of its line programs) and draws a
             * closed outline on the machine it shipped in, which D
             * stepped by BLTDMOD = 0 cannot: D would never leave the
             * start row, so a line with vertical steps collapses into it.
             * Trigger: C-BL21's register row (BLTDMOD != BLTCMOD, or
             * BLTCPT != BLTDPT at setup).
             * [R0556 / ADR-0036 Amendment A4, RATIFIED 2026-11-08: C-BL21
             * RE-DECIDED. C still steps by BLTCMOD and BLTDMOD is still
             * not consulted, but D no longer steps from BLTDPT: after
             * every pixel D takes C's value (the last statement of this
             * function), so the D move below is a DEAD STORE, kept by
             * Francesco's R3 a. The trigger is restated in A4.3: a
             * hardware pixel dump of a LINE blit with BLTCPT != BLTDPT
             * at setup (which also decides whether pixel 0 is written)
             * or with BLTDMOD != BLTCMOD; or an original-hardware capture
             * of Spooky Town's LINE scenes.]
             */
            int32_t cm = blt_modulo(chipset->blt_mod[2]);

            if (vert_up) { cm = -cm; }
            chipset->blt_pt[2] = (uint32_t)((uint32_t)((int32_t)chipset->blt_pt[2] + cm)
                                            & AM_CHIPSET_BPL_PT_MASK);
            chipset->blt_pt[3] = (uint32_t)((uint32_t)((int32_t)chipset->blt_pt[3] + cm)    /* dead store: D4-A4 */
                                            & AM_CHIPSET_BPL_PT_MASK);
            chipset->blt_line_dot_done = 0u;    /* a new scan line - ONEDOT */
        }
    }

    /*
     * SIGN IS RECOMPUTED FROM THE ACCUMULATOR'S LOW WORD, and written
     * back into BLTCON1. The register is WRITE-ONLY, so the mutation has
     * no register-read observable; the acceptance suite reads the scalar.
     */
    if (((int16_t)(uint16_t)(chipset->blt_pt[0] & 0xFFFFu)) < 0) {
        chipset->blt_con1 = (uint16_t)(chipset->blt_con1 | BLT_SIGN);
    } else {
        chipset->blt_con1 = (uint16_t)(chipset->blt_con1 & (uint16_t)~BLT_SIGN);
    }

    /* The texture advances one bit per pixel, ONEDOT-suppressed pixels
     * included (C-BL5). */
    chipset->blt_b_hold = (uint16_t)((uint32_t)((uint32_t)chipset->blt_b_hold << 1)
                                     | (uint32_t)(chipset->blt_b_hold >> 15)) ;

    /*
     * R0556 / ADR-0036 Amendment A4 (D4-A4, C-BL21 re-decided; RATIFIED by
     * Francesco 2026-11-08, "R0556: R1 a, ..."): AT THE END OF EVERY PIXEL
     * STEP, after the write (or its suppression by ONEDOT, or its absence
     * with USEC clear) and after C's advance, THE D POINTER TAKES C's
     * VALUE. Pixel 0 is therefore written at BLTDPT as loaded (with the C
     * word read at BLTCPT), every later pixel where D was left - C's
     * address at the start of its step while no pointer is written during
     * the blit (a pointer write during a running LINE blit stays C-BL6's)
     * - and after the blit BLTDPT holds C's final value (node0020's
     * pointers "plus increment and modulo"). Unconditional, octant- and
     * SING-independent. The AHRM prescribes C = D (node0020, node0128,
     * node0129) and is silent on a divergence; the base is Francesco's
     * decision on Spooky Town's intent (a scratch BLTDPT with a moving
     * BLTCPT) plus one emulator hypothesis (WinUAE 975a167c blitter.cpp
     * :933, vAmiga 7ae95310 SlowBlitter.cpp:1474), no original-hardware
     * observation (A4.1, A4.7). Timing is unchanged by construction: no
     * slot or claim decision reads blt_pt[3]. Whether pixel 0 is written
     * at all stays C-BL21's open residue (A4.2).
     */
    chipset->blt_pt[3] = chipset->blt_pt[2];
}

/*
 * THE END INSTANT (ADR-0036 D5/D8): the colour clock in which the last
 * step executes - the flush D, the last pixel's D slot, or the last idle
 * of a blit with no pending destination - is the colour clock in which
 * BBUSY clears and the BLIT interrupt is latched AND PRESENTED.
 *
 * PRESENTED IN THE SAME COLOUR CLOCK is what the derivation block's move
 * to the tail of am_chipset_tick buys, and it is why this function takes
 * `changed`: blt_tick feeds the same flag aud_tick, dsk_tick and
 * ser_tick feed, and the ONE in-tick derive_ipl call now runs after it.
 * ADR-0023 Decision 3 is not amended - still exactly one in-tick call,
 * still after the CIA streams and the edge sampling.
 */
static void blt_finish(am_chipset_t *chipset, int *changed)
{
    chipset->blt_busy = 0u;
    chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_BLIT);
    *changed = 1;
}

/*
 * ONE OBTAINED SLOT: exactly one step of the blit (ADR-0036 D5).
 *
 * WHEN THE WORD'S DATAPATH RUNS - the one ordering rule the ADR's own
 * text needed a reading to compile, recorded in the Gate 3 notes as an
 * open item for Gate 4 (specs/blitter_implementation.md S-4.3):
 *
 *   D5 fixes the BEHAVIOUR - the D-slot writes the PREVIOUS word's
 *   result when any source channel is enabled ("A0 B0 C0 -" then
 *   "A1 B1 C1 D0", node0127's row F), and THIS word's result when none
 *   is ("D0 - D1 - D2", row 1) - but its two sentences about WHERE the
 *   datapath runs cannot both be read literally, because the D-slot
 *   follows the word's fetch slots in the template. The behaviour clause
 *   governs, and the rendering with the least invented state is:
 *
 *     the word's datapath runs at the END of the word's cycle, after the
 *     LAST slot of the sequence has performed its own action - EXCEPT
 *     when no source channel is enabled, when it runs in the D-slot
 *     BEFORE that slot's write.
 *
 *   Neither case needs new state: "last slot" is seq_pos == len - 1, and
 *   "no source" is a test on BLTCON0.
 *
 * INFALLIBILITY (design Sec 3's rule) holds for the same reason the disk
 * channel's does: every fetch and the one write are a single
 * am_memory_storage_read16/write16 on a pointer masked to
 * AM_CHIPSET_BPL_PT_MASK - inside the 512 KB chip window BY CONSTRUCTION
 * - on a view blt_tick has already tested for NULL, and
 * am_memory_storage_write16 decodes through resolve_cycle, which is
 * bus-blind, chipset-blind and overlay-blind (ADR-0016 U10), which is
 * why it cannot re-enter.
 */
static void blt_step(am_chipset_t *chipset, struct am_memory *storage, int *changed)
{
    uint8_t kind = chipset->blt_seq[chipset->blt_seq_pos];
    int line = ((chipset->blt_con1 & BLT_LINE) != 0u);
    int has_source = ((chipset->blt_con0 & (BLT_USEA | BLT_USEB | BLT_USEC)) != 0u);
    /*
     * THE EXCEPTION'S EXACT CONDITION: the datapath runs in the D-slot,
     * before its write, only when there is NO source channel AND there
     * IS a D-slot to run it in. With no channels at all (USE code 0)
     * there is no D-slot, so the word's datapath still runs at the end
     * of the cycle - which is what keeps D3 step 7's zero detect true
     * "on every word, whether or not USED".
     */
    int datapath_at_d = (!has_source && ((chipset->blt_con0 & BLT_USED) != 0u));
    int last_slot;

    /*
     * WHAT `blt_step_kind` RECORDS IS THE TRANSFER, NOT THE TEMPLATE
     * ENTRY, and the distinction shows up in exactly one place: a D-slot
     * that finds nothing pending (word 0 of any sourced blit) and a LINE
     * D-slot whose write ONEDOT suppressed. Both HOLD the slot - C-BL1 -
     * [R0549 / ADR-0036 A3: the first no longer holds it (it moves no
     * word, D5-A3.1); the LINE D-slot still does (C-BL24)]
     * but neither moves a word, and Table 6-2 draws both as "-". Row F's
     * fourth entry is printed "-" for exactly this reason, so recording
     * IDLE there is what makes the acceptance suite's sequences
     * comparable to node0127 as printed rather than to a paraphrase of
     * it. Rendering, recorded in the Gate 3 notes; the SLOT is claimed
     * either way, which is the fact the arbiter cares about.
     */
    chipset->blt_step_kind = kind;

    if (line) {
        if (kind == (uint8_t)AM_CHIPSET_BLT_STEP_C) {
            (void)am_memory_storage_read16(storage, chipset->blt_pt[2], &chipset->blt_cdat);
        }
        if (chipset->blt_seq_pos == 3u) {
            uint8_t dot_before = chipset->blt_line_dot_done;

            blt_line_pixel(chipset, storage);
            if (kind == (uint8_t)AM_CHIPSET_BLT_STEP_D
                    && ((chipset->blt_con1 & BLT_SING) != 0u) && dot_before != 0u) {
                chipset->blt_step_kind = (uint8_t)AM_CHIPSET_BLT_STEP_IDLE;
            }
            chipset->blt_row = (uint16_t)(chipset->blt_row + 1u);
            if (chipset->blt_row >= chipset->blt_height) {
                blt_finish(chipset, changed);
                return;
            }
            blt_build_sequence(chipset);
            return;
        }
        chipset->blt_seq_pos = (uint8_t)(chipset->blt_seq_pos + 1u);
        return;
    }

    last_slot = (chipset->blt_seq_pos == (uint8_t)(chipset->blt_seq_len - 1u));

    switch (kind) {
    case AM_CHIPSET_BLT_STEP_A:
        (void)am_memory_storage_read16(storage, chipset->blt_pt[0], &chipset->blt_adat);
        break;
    case AM_CHIPSET_BLT_STEP_B:
        (void)am_memory_storage_read16(storage, chipset->blt_pt[1], &chipset->blt_bdat);
        break;
    case AM_CHIPSET_BLT_STEP_C:
        (void)am_memory_storage_read16(storage, chipset->blt_pt[2], &chipset->blt_cdat);
        break;
    case AM_CHIPSET_BLT_STEP_D:
        /* The D-only case: this word's own result, computed here, before
         * the write - D5's "D0 - D1 - D2". */
        if (datapath_at_d && chipset->blt_row < chipset->blt_height) {
            blt_area_word(chipset);
        }
        if (chipset->blt_d_pending != 0u) {
            (void)am_memory_storage_write16(storage, chipset->blt_d_addr, chipset->blt_d_hold);
            chipset->blt_d_pending = 0u;
        } else {
            chipset->blt_step_kind = (uint8_t)AM_CHIPSET_BLT_STEP_IDLE;
        }
        break;
    default:
        break;      /* IDLE: an obtained slot with no transfer (C-BL1; R0549 /
                     * ADR-0036 A3: obtained, executed, not claimed) */
    }

    if (!last_slot) {
        chipset->blt_seq_pos = (uint8_t)(chipset->blt_seq_pos + 1u);
        return;
    }

    /*
     * THE END OF A CYCLE. Either this was the FLUSH - one slot, the
     * pending D, immediately after the last word's cycle (C-BL11, the
     * SMALLEST departure from node012A's own formula and what rows F, 7,
     * 5 and 3 draw; rows 9, B and D print an idle slot first and are the
     * recorded outliers) - or it was a word's last slot.
     */
    if (chipset->blt_row >= chipset->blt_height) {
        blt_finish(chipset, changed);
        return;
    }

    if (!datapath_at_d) {
        blt_area_word(chipset);
    }

    chipset->blt_word = (uint16_t)(chipset->blt_word + 1u);
    if (chipset->blt_word >= chipset->blt_width) {
        chipset->blt_word = 0u;
        chipset->blt_row = (uint16_t)(chipset->blt_row + 1u);
    }
    if (chipset->blt_row >= chipset->blt_height) {
        if (chipset->blt_d_pending != 0u) {
            chipset->blt_seq[0] = (uint8_t)AM_CHIPSET_BLT_STEP_D;
            chipset->blt_seq_len = 1u;
            chipset->blt_seq_pos = 0u;
            return;
        }
        blt_finish(chipset, changed);
        return;
    }
    blt_build_sequence(chipset);
}

/*
 * ONE COLOUR CLOCK OF THE BLITTER (ADR-0036 Decisions 5, 6 and 7), and
 * THE ORDER INSIDE IS THE DECISION:
 *
 *  1. `blt_claimed` and `blt_step_kind` are cleared at the head, so the
 *     arbiter's predicate and the observability scalar always describe
 *     THIS colour clock - bpl_claimed's and cop_claimed's own pattern.
 *
 *  2. NO BLIT: both monitor scalars go to zero and nothing else happens.
 *     That is what keeps C-15 true - a machine that never writes BLTSIZE
 *     is byte-identical to the R0425 one, blitter fields included.
 *
 *  3. THE BLS* MONITOR (D7 as amended by A2 - R0496), AT EVERY COLOUR
 *     CLOCK. The bus sets `blt_cpu_denied` in the unsatisfied colour
 *     clock N - a refused even slot OR a waited odd one - AFTER N's own
 *     blt_tick has run, so the flag is consumed here at N+1.
 *
 *     node012B: with BLTPRI = 0 "the DMA manager will monitor the 68000
 *     cycle requests. If the 68000 is unsatisfied for three consecutive
 *     memory cycles, the blitter will release the bus for one cycle";
 *     with BLTPRI = 1 it keeps every available cycle (node002F). The
 *     node's own unit is the colour clock - "A memory cycle is
 *     approximately 280 ns" - so three memory cycles are three colour
 *     clocks, and the release is the next OPEN slot at either parity
 *     (C-BL22). (R0426 had read the count over CPU-eligible clocks
 *     only, twice the source's; R0495 traced the demo's audio gaps to
 *     it.)
 *
 *     THE COUNT SATURATES AT THE THRESHOLD, and the saturation is a
 *     rendering rather than a source (Gate 3 notes, open item): D7 states
 *     no bound, and with BLTPRI = 1 an unbounded uint8_t wraps at 255,
 *     which would make the yield instant after a mid-blit BLTPRI clear
 *     depend on an arbitrary wrap phase - a constant nobody could trace
 *     (Manifest Sec 7.2). Saturating at 3 makes that case yield at the
 *     next eligible colour clock, which invents no number at all.
 *
 *     THE DENIAL IS COUNTED WHOEVER CAUSED IT, bitplanes and Copper
 *     included: "the 68000 is unsatisfied" is a statement about the CPU,
 *     and the release is the blitter's response to it (C-BL2).
 *
 *  4. THE BLTEN/DMAEN GATE (C-BL12): the same AND-of-two BPLEN, COPEN,
 *     SPREN and DSKEN use. A closed gate PAUSES the blit - no claim, no
 *     step, BBUSY unchanged - and re-opening it resumes where the blit
 *     stopped, which is the rendering under which enabling and disabling
 *     are inverses. A BLTSIZE write with the gate closed sets BBUSY and
 *     waits. THE COUNT RUNS ABOVE IT rather than below, and that is
 *     the second rendering this function makes explicit: D5's pause is
 *     written about STEPS, D7's monitor about COLOUR CLOCKS, and running
 *     the count regardless keeps the denial flag from surviving a pause
 *     as stale state. THE RELEASE RUNS BELOW IT (A2 clause i, R0496): a
 *     paused blitter holds nothing and releases nothing, so the 68000
 *     never receives an odd slot from a blit that is not claiming. It
 *     claims nothing either way.
 *
 *  5. AN OPEN SLOT (D6), three tests in this order:
 *       (1) not a REFRESH slot - refresh slots are never open (Figure
 *           6-9, ADR-0030's grid);
 *       (2) `dma_slot_taken` = 0 - the disk, audio or sprite engine that
 *           owns this colour clock's class did not transfer in it
 *           (F-BL11's footnote: a class slot is available whenever "the
 *           associated operation" is not being performed, which is why
 *           $35/$37 and every FREE slot are open by the same test);
 *       (3) `bpl_claimed` = 0 and `cop_claimed` = 0 - display and the
 *           Copper outrank the blitter (node012B), and both scalars
 *           already describe THIS colour clock by the time this runs.
 *
 *     CC-24 IS OBSERVABLE HERE AND IS CARRIED, NOT HIDDEN (D6): the
 *     model's REFRESH class is three positions, $01/$03/$05, while
 *     node0042 states there are four refresh time slots and Figure 6-9
 *     draws the fourth at CCK -1 under its own "adjusted chart"
 *     footnote. Until now the convention cost nothing, because no
 *     participant could take an odd slot outside its own class. The
 *     blitter can, so the model offers a blit ONE MORE open odd slot per
 *     scan line than the hardware would - and since A2 (R0496) a slot the
 *     nasty-off release can land on, one colour clock a line of the
 *     68000's throughput under a blit. Owner and trigger are CC-24's
 *     own (R0414); the acceptance suite's timing assertions are on the
 *     MODEL's grid and claim nothing about the hardware's line length.
 *
 *  6. A NULL STORAGE VIEW CLAIMS NOTHING AND STEPS NOTHING - bpl_tick's
 *     and cop_tick's own bench posture, applied again. The blit stalls
 *     where it stands and BBUSY holds.
 *     The MONITOR and the RELEASE still run (A2 clause iii, R0496): a
 *     release is a fact about the bus, not a step, and is decided before
 *     the storage test below.
 *
 * THE PLACEMENT LAST IN am_chipset_tick IS A CONSTRAINT AND NOT A
 * PREFERENCE (D6): every claim and every `dma_slot_taken` write of this
 * colour clock must precede the open-slot test. Moving it earlier is a
 * defect, and tests/check_blitter_structure.sh asserts the order.
 */
static void blt_tick(am_chipset_t *chipset, const struct am_timing *timing,
                     struct am_memory *storage, int *changed)
{
    uint16_t gate = (uint16_t)(AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_BLTEN);
    am_slot_class_t cls = AM_SLOT_CLASS_FREE;
    int release = 0;

    chipset->blt_claimed = 0u;
    chipset->blt_step_kind = (uint8_t)AM_CHIPSET_BLT_STEP_NONE;
    chipset->blt_released = 0u;

    if (chipset->blt_busy == 0u) {
        chipset->blt_cpu_denied = 0u;
        chipset->blt_deny_count = 0u;
        return;
    }

    /*
     * R0496 (ADR-0036 A2, D7-A2.1): THE MONITOR RUNS AT EVERY COLOUR
     * CLOCK. node012B's unit is the colour clock ("A memory cycle is
     * approximately 280 ns"), so a waited odd slot counts exactly as a
     * refused even one - the bus now reports both. The flag set in
     * clock N (after N's tick) is consumed here in N+1; the count still
     * saturates at 3 (R-3).
     */
    if (chipset->blt_cpu_denied != 0u) {
        if (chipset->blt_deny_count < 3u) {
            chipset->blt_deny_count = (uint8_t)(chipset->blt_deny_count + 1u);
        }
    } else {
        chipset->blt_deny_count = 0u;
    }
    chipset->blt_cpu_denied = 0u;

    if ((chipset->dmacon & gate) != gate) {
        return;                 /* PAUSED - C-BL12; BBUSY unchanged; a
                                 * paused blitter holds nothing and
                                 * releases nothing (spec Sec 4) */
    }

    /*
     * D6's open test, shared by the release (A2) and the claim. A slot
     * that is REFRESH, taken by disk/audio/sprite, or claimed by the
     * bitplanes or the Copper is open to neither.
     */
    if (am_chipset_slot_class(timing->hpos, &cls) != AM_OK
            || cls == AM_SLOT_CLASS_REFRESH) {
        return;
    }
    if (chipset->dma_slot_taken != 0u) {
        return;
    }
    if (chipset->bpl_claimed != 0u || chipset->cop_claimed != 0u) {
        return;
    }

    /*
     * R0496 (ADR-0036 A2, D7-A2.2): THE RELEASED CYCLE is the next OPEN
     * slot once the count has reached 3 with BLTPRI = 0 - at EITHER
     * parity; the bus admits an odd slot to the 68000 on this scalar
     * alone (D7-A2.3). If the count is 3 at a slot that is not open, it
     * HOLDS (saturated) and the release lands on the next open one -
     * the 68000 could not have used a closed slot either. `eligible` is
     * no longer consulted: the parity of the released cycle is the
     * amendment's whole point.
     */
    if ((chipset->dmacon & AM_CHIPSET_DMACON_BLTPRI) == 0u
            && chipset->blt_deny_count >= 3u) {
        chipset->blt_deny_count = 0u;
        chipset->blt_released = 1u;
        release = 1;            /* the released cycle - node012B */
    }
    if (release) {
        return;
    }
    if (storage == NULL) {
        return;                 /* the bench posture: nothing moves */
    }

    /*
     * R0549 (ADR-0036 Amendment A3, decisions of Francesco 2026-11-01):
     * A SLOT CLAIMS ONLY IF A WORD MOVES IN IT (D5-A3.1). The step still
     * needs the open slot tested above and still executes in it, so the
     * blit advances one entry whatever happens next (D5-A3.3, C-BL25: at
     * BLTPRI = 1 its duration does not depend on the 68000); but a step that moved no
     * word - a template IDLE entry, or a D entry that found nothing
     * pending - leaves `blt_claimed` 0, and the 68000 may take the same
     * slot (R0506: the first open slot at either parity). At BLTPRI = 1
     * too (D1 (a)): the blitter never yields a slot it USES. The claim
     * follows `blt_step_kind`, which records the transfer, not the entry.
     *
     * C-BL24 (D3 (a)): in LINE mode a pixel's fourth slot claims whether
     * or not its write happens. The position is read BEFORE blt_step,
     * which advances or rebuilds it: it names the entry being executed.
     */
    {
        int line_d = ((chipset->blt_con1 & BLT_LINE) != 0u) && (chipset->blt_seq_pos == 3u);

        blt_step(chipset, storage, changed);
        chipset->blt_claimed = (uint8_t)((chipset->blt_step_kind != (uint8_t)AM_CHIPSET_BLT_STEP_IDLE
                                          || line_d) ? 1u : 0u);
    }
}

/*
 * ====================================================================
 * R0427 - DENISE: THE PLAYFIELD SERIALIZER, THE COLOUR TABLE AND THE
 * DISPLAY REPRESENTATION (ADR-0037 Decisions 3, 4 and 5),
 * R0428 - AND THE SPRITE SERIALIZERS, ATTACHMENT, VIDEO PRIORITY AND
 * THE MERGE (ADR-0038 Decisions 3, 4 and 5).
 *
 * The machine's FIRST PIXEL-PRODUCING PARTICIPANT, and since R0429 the
 * only source of state a program can read that is derived from pixels.
 * Every engine before it does work that scales with SLOTS - one
 * decision per colour clock, at most one transfer. This one does work
 * that scales with PIXELS: four hires periods per colour clock, six
 * planes shifted and tapped in each, EIGHT sprite comparisons and
 * shifts at each of the two lores boundaries, four pair evaluations and
 * one priority resolution per period, one collision evaluation per
 * period, one colour selected and one entry written per period.
 *
 * SINCE R0433 (ADR-0042) THAT COST IS PAID ONLY WHERE IT BUYS
 * SOMETHING, and the sentence above is re-read here under ADR-0039
 * D5's standing rule rather than left to go quietly false. The four
 * periods, the window test, the two helper entries, the three buffer
 * writes and the hold still happen on EVERY colour clock; what is
 * skipped, and only while the corresponding quiescence flag is set, is
 * the work whose OUTPUT UNDER THAT FLAG'S PREDICATE IS A CONSTANT THE
 * KEPT STEPS WRITE ANYWAY - the six shifts and taps (den_pf_quiet), the
 * eight converter steps and the merge (den_spr_quiet), and the
 * fifteen-bit evaluation whenever code and presence are both 0 (a
 * closed form, gated or not). Nothing about WHAT a period computes
 * changed; only WHEN it is computed.
 *
 * WHAT IT READS: bplcon0 (HIRES, BPU, HOMOD, DBLPF), bplcon1
 * (PF1H/PF2H), bplcon2 (PF2PRI and, since R0428, PF2P/PF1P),
 * diwstrt/diwstop (both halves), den_color[], the eight channels'
 * spr_pos/spr_ctl/spr_data/spr_datb/spr_armed (R0428 - Denise's own
 * registers by node0060's chip columns, see den_sprites), clxcon
 * (R0429, in den_collide), and - through den_load's two call sites only
 * - bpl_dat[]. Plus the timing's hpos and vpos.
 *
 * WHAT IT WRITES: only the ADR-0037 D1, ADR-0038 D1, ADR-0039 D1 and -
 * since R0433 - ADR-0042 D1 scalars; the last but one of those is
 * clxdat, which den_collide ORs into once per period, and the last is
 * the pair of quiescence flags, which NO REGISTER READ CAN SEE and on
 * which no pixel depends. It never touches memory, the bus, an
 * interrupt latch or a claim scalar, which is precisely why D6 may place it anywhere
 * after the fetch engine, the Copper and the sprite channels: it claims
 * nothing, so it can deny nobody, and the derive block after it has
 * nothing to derive from it.
 *
 * (This block header was a SIXTH swept comment site at R0428, which
 * ADR-0038 D8's list of five did not name; ADR-0039 D5 turned that
 * lesson into a standing rule - "every function whose body this release
 * edits has its own header comment re-read, whether or not the sweep
 * matched it" - and this header is re-read and extended under that rule
 * rather than as a departure from D5's bounds.)
 * ====================================================================
 */


/*
 * R0519 (ADR-0067 D1, D2) - THE AUDIO OUTPUT STAGE'S INPUTS, the bus's one
 * read of audio state since the stage moved to Paula's output process
 * (src/machine/am_paula.c, which now carries ADR-0045 A1's filter, its
 * coefficients and its static assertion, and ADR-0045 D2-D4's clamp and
 * side map, moved verbatim). The retired accessor am_chipset_audio_output
 * and the retired am_chipset_audio_filter remain in reference/.
 *
 * A PURE READ of the eight raw values the stage reads at a cadence clock:
 * the four channels' selected output bytes aud_outsample[x] (ADR-0045 D1)
 * and the four volume registers aud_vol[x] UNCLAMPED (the clamp
 * min(v & 0x7F, 64) is the stage's, ADR-0045 D2/D3) - the live values at
 * the clock of the call, which the bus records in the TAP entry. Called
 * from ONE site, the TAP append in am_bus.c's enter_one_cck
 * (tests/check_bus_discipline.sh check (6)). Both arrays are untouched on
 * any error; on a composed machine no error is reachable.
 */
am_status_t am_chipset_audio_inputs(const am_chipset_t *chipset,
                                    int8_t outsample[4], uint16_t vol[4])
{
    unsigned x;

    if (chipset == NULL || outsample == NULL || vol == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    for (x = 0u; x < 4u; x++) {
        outsample[x] = chipset->aud_outsample[x];
        vol[x] = chipset->aud_vol[x];
    }
    return AM_OK;
}

#ifdef AM_ENGINE_PROFILE
/*
 * RESEARCH-ONLY CCK CLASSIFIERS for the per-engine profile (aminds/
 * am_engine_profile.h, session 2). Each returns the class of the colour
 * clock ABOUT TO BE ticked, from the same state and the same expressions
 * the engine itself gates on, evaluated at the call site before the
 * measured interval opens. They read; they change nothing. Compiled into
 * build-rpi4-pmu only - in every other build this block does not exist
 * and the macros that call it expand to nothing.
 */
static unsigned am_ep_aud_class(const am_chipset_t *chipset)
{
    unsigned active = (unsigned)(~chipset->aud_quiet) & 0x0Fu;
    unsigned n = (active & 1u) + ((active >> 1) & 1u)
               + ((active >> 2) & 1u) + ((active >> 3) & 1u);

    return (n > 3u) ? 3u : n;           /* 0 = all quiet: aud_tick's early return */
}

static unsigned am_ep_bpl_class(const am_chipset_t *chipset,
                                const struct am_timing *timing)
{
    int hires = (chipset->bplcon0 & AM_CHIPSET_BPLCON0_HIRES) != 0u;
    uint8_t bpu = (uint8_t)((chipset->bplcon0 >> AM_CHIPSET_BPLCON0_BPU_SHIFT) & 7u);
    int gate_open = ((chipset->dmacon & (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_BPLEN))
                         == (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_BPLEN))
                    && bpu != 0u && (bpu != 7u || !hires)   /* R0556 / ADR-0026 A2: lores 7 fetches as 4 */
                    && bpl_vertical_open(chipset, timing->vpos);
    bpl_window_t w;

    if (!gate_open && chipset->bpl_fetched == 0u) {
        return 0u;                      /* bpl_tick's early return */
    }
    w = bpl_ddf_window(chipset, hires);
    return (w.valid && timing->hpos >= w.start && timing->hpos < w.end) ? 2u : 1u;
}

static unsigned am_ep_cop_class(const am_chipset_t *chipset,
                                const struct am_timing *timing)
{
    if ((chipset->dmacon & (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_COPEN))
            != (AM_CHIPSET_DMACON_DMAEN | AM_CHIPSET_DMACON_COPEN)) {
        return 0u;                      /* DMA off */
    }
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_HALTED) {
        return 0u;                      /* R0458: halted - nothing to do, as DMA off */
    }
    if (chipset->cop_state == (uint8_t)AM_CHIPSET_COP_WAITING
            && (!cop_condition_met(chipset, timing) || !cop_blitter_gate(chipset))) {
        return 1u;                      /* WAIT not met: the beam compare only */
    }
    return 2u;                          /* fetching / executing / waking */
}

#endif /* AM_ENGINE_PROFILE */

am_status_t am_chipset_tick(am_chipset_t *chipset, const struct am_timing *timing,
                            struct am_memory *storage)
{
    /*
     * R0409 (ADR-0025 Decision 5): `changed` is declared HERE, at
     * function scope, where R0407 declared it inside the PORTS/EXTER block
     * below. That block is no longer the only thing that can require a
     * re-derivation - the frame wrap sets VERTB - and ADR-0023 Decision
     * 3's statement that there are exactly TWO derivation points is only
     * true if both inputs feed ONE flag and ONE call. This is the
     * "small real restructuring" the design named; nothing else about
     * the block moved.
     */
    int changed = 0;
    /* R0518 (ADR-0066 D1): the clock the bus is at, and the ENGINE phase of
     * every Denise-visible write made inside this tick */

    if (chipset == NULL || timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /* [R0563, ADR-0023 Amendment A3 (RATIFIED 2026-11-21), D-A3.3: A2's per-colour-clock store of ipl_clock stood
     * here. It is deleted: the register-write note reads the attached clock where the write happens, so the tick
     * writes no window field (check_ipl_text.sh (3)).] */
    /* R0518 (ADR-0066 D1): the clock and phase every append of this tick is stamped with */
    chipset->den_hpos = (uint8_t)timing->hpos;
    chipset->den_tick_phase = 1u;
    /*
     * R0426 (ADR-0036 Decision 6) - THE HEAD CLEAR OF `dma_slot_taken`,
     * and it is HERE because this function OWNS the scalar (Manifest
     * Sec 15.6: one owner, and the owner defines the lifetime). The
     * lifetime is ONE COLOUR CLOCK: cleared before any engine runs, set
     * by whichever fixed-slot engine actually transfers in this colour
     * clock, read by blt_tick at the tail.
     *
     * EXACTLY ONE PRODUCER CAN SET IT PER COLOUR CLOCK, by an invariant
     * rather than by inspection: the three producers' slot ranges are
     * DISJOINT on the R0395 grid - disk $07-$0B, audio $0D-$13, sprites
     * $15-$33 (am_chipset_slot_class) - so at most one of them can
     * transfer at any hpos. A future engine that also writes it must
     * extend this invariant explicitly, and tests/check_blitter_structure.sh
     * asserts the writer set so the extension cannot happen silently
     * (Manifest Sec 16.3).
     *
     * IT ADDS NO OBSERVABLE TO THE THREE ENGINES (C-15): without a blit
     * running, nothing reads it.
     */
    chipset->dma_slot_taken = 0u;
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
     *   [R0561, 2026-11-15 - ADR-0022 Amendment A1 D3, RATIFIED (Amends
     *   (4)): the paragraph above stands for every call it names, and the
     *   two am_cia_e_tick calls are now made only on an EVALUATED E tick. On
     *   a PURE E tick (cia_lazy_left != 0) neither is made: the tick is owed
     *   (cia_lazy_debt) and applied, exactly, by cia_lazy_pay before anything
     *   can observe it - through am_cia_advance, which calls am_cia_e_tick
     *   for every underflow tick and discards its status for the same
     *   structural reason. "The E counter advances unconditionally"
     *   (ADR-0022 D4) is amended to "is owed unconditionally"; the stateless
     *   phase, the cck % 5 test below, is unchanged. Annotated, not
     *   deleted.]
     */
    AM_ENGINE_PROF_BEGIN(CIA, (timing->cck % AM_TIMING_E_PERIOD_CCK == 0u) ? 1u : 0u)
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
        if (chipset->cia_lazy_left != 0u) {
            /* R0561 (A1 D3): a PURE E tick - no enabled source can underflow on it - is owed, not applied */
            chipset->cia_lazy_left--;
            chipset->cia_lazy_debt++;
        } else {
            /* the EVALUATED E tick (O1): pay what is owed, the two reference ticks, then the horizon on the state they leave */
            cia_lazy_pay(chipset);
            (void)am_cia_e_tick(&chipset->cia_a);
            (void)am_cia_e_tick(&chipset->cia_b);
            cia_lazy_arm(chipset);
        }
    }
    AM_ENGINE_PROF_END(CIA)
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

        /*
         * R0418 (ADR-0033 D2/D6) - THE POT STAGE, the model's only
         * per-LINE stage. It sits inside the existing hpos==0 block,
         * after the CIA-B TOD tick and after the vpos==0 sub-block, so
         * a line that is also a frame boundary has done its CIA work
         * first. Sec 16.4 wants both halves of the ordering: the
         * placement is FREE, not merely chosen - this stage reads only
         * its own nine fields plus timing->standard, writes only its
         * own, takes no bus cycle, claims no slot and touches no
         * INTREQ bit, and no other engine reads or writes any of the
         * nine. It is the third engine to touch no interrupt input
         * (bpl_tick R0410 and spr_tick R0412 precede it) and the first
         * in the Paula phase, so ADR-0023 D3's "exactly two derivation
         * points" stays true unamended.
         */
        if ((chipset->potgo & 1u) != 0u) {
            /*
             * START, DEFERRED FROM THE WRITE. The write handler cannot
             * apply it: the window's length is profile-dependent and
             * am_chipset_custom_write has no timing. Here it does.
             *
             * THE WINDOW IS SOURCED AND PROFILE-KEYED, not a
             * convention - node010D: "For the first 7 (NTSC) or 8
             * (PAL) horizontal display lines, the analog input
             * capacitors are discharged and the positions counters
             * ... are held reset." The NTSC arithmetic meets
             * node0186's own guarantee exactly: 262 - 7 = 255, the
             * full 8-bit range, so the counter reaches full scale on
             * the frame's last boundary and no earlier.
             *
             * R0431 NARROWS THAT SENTENCE, which used to say the
             * identity is WHY the manual can promise the counter
             * "cannot overflow within the span of a single screen"
             * (ADR-0033 as amended by ADR-0040). The counter
             * free-runs: one increment per line boundary after the
             * discharge window, wrapping past 255 wherever the 256th
             * boundary lands - "Nothing in the system prevents the
             * counters from overflowing (wrapping past a count of
             * 255)" (node0186), which ADR-0033 ratified and this model
             * already does IN-SCREEN on PAL (312 - 8 = 304). The
             * 262 - 7 = 255 identity is a coincidence of the NTSC
             * SHORT field; in a 263-line interlaced field the 256th
             * boundary lands in-screen exactly as PAL's does. The
             * guarantee rests on node0188's charge envelope, and an
             * OPEN input is outside that envelope by construction -
             * which is what ADR-0033's own words already say for PAL.
             * No POT code changes here: the effect is downstream of
             * the clock.
             *
             * CONSUMING THE BIT is not tidiness: POTGOR reads START
             * as 0 (D4), so a START left standing in `potgo` would be
             * dead state that splits two behaviourally identical
             * machines under the determinism memcmp - the same
             * category pot_target's canonicalisation removes.
             */
            uint8_t i;

            for (i = 0u; i < 4u; i++) {
                chipset->pot_cnt[i] = 0u;   /* node0187, verbatim */
            }
            chipset->pot_running = 0x0Fu;
            for (i = 0u; i < 4u; i++) {
                if (((chipset->potgo >> (9u + 2u * i)) & 1u) != 0u) {
                    chipset->pot_running =
                        (uint8_t)(chipset->pot_running & ~(uint8_t)(1u << i));
                }
            }
            chipset->pot_resetline =
                (uint8_t)((timing->standard == AM_TIMING_STANDARD_NTSC) ? 7u : 8u);
            chipset->potgo = (uint16_t)(chipset->potgo & ~(uint16_t)1u);
        }

        /*
         * THE BOUNDARY THAT APPLIES START IS THE WINDOW'S FIRST LINE,
         * not a line before it - which is why this is a second `if`
         * and not an `else if`. node010D counts "the FIRST 7 (NTSC) or
         * 8 (PAL) horizontal display lines" from the start of the
         * conversion, so the line START takes effect on is discharge
         * line 1. Getting this wrong costs exactly one line, and the
         * cost is visible in the release's own closure: with the
         * window running lines 1..7 on NTSC, count 255 lands 262
         * boundaries after the write - one SHORT field (R0431's
         * qualification: an interlaced 263-line field has one boundary
         * more, and the paragraph above says what happens there),
         * which is when node0187 says the guest reads. Consuming a boundary for
         * START alone would put it at 263, one past the frame, and
         * the 262-7=255 identity would stop being true of the model.
         * (Caught by this release's own acceptance suite.)
         */
        if (chipset->pot_resetline > 0u) {
            chipset->pot_resetline--;
        } else {
            /*
             * node0186, verbatim: "If the charge is below the preset,
             * the POT counter is incremented. If the charge is above
             * the preset, the counter value will be held until the
             * next POTGO is issued."
             */
            uint8_t i;

            for (i = 0u; i < 4u; i++) {
                if ((chipset->pot_running & (uint8_t)(1u << i)) == 0u) {
                    continue;
                }
                if ((chipset->pot_open & (uint8_t)(1u << i)) != 0u) {
                    chipset->pot_cnt[i]++;  /* never crosses; wraps */
                } else if (chipset->pot_cnt[i] < chipset->pot_target[i]) {
                    chipset->pot_cnt[i]++;
                } else {
                    chipset->pot_running =
                        (uint8_t)(chipset->pot_running & ~(uint8_t)(1u << i));
                }
            }
        }
    }

    /*
     * R0413 (ADR-0029 Decisions 3 and 7) - THE FOUR AUDIO CHANNELS, and
     * this is the FIRST STAGE THAT DOES NOT GO LAST. Manifest Sec 16.4
     * asks for both halves of the ordering, and here they differ:
     *
     *   BEFORE THE DERIVE BLOCK IS A CONSTRAINT, and it is the whole of
     *   ADR-0029 D7. An AUDxIR raised at this colour clock must enter
     *   THIS colour clock's derived IPL, so the audio stage has to run
     *   while `changed` is still open - which is what keeps ADR-0023
     *   Decision 3's "exactly two derivation points" TRUE AND
     *   UNAMENDED: audio feeds the FIRST point rather than adding a
     *   third. The other direction of the same contract: AUDxIP is read
     *   LIVE at this point, so a Copper MOVE into INTREQ (which lands
     *   later in the colour clock, through the write path after
     *   cop_tick) or a CPU write is first seen by the machine at N+1 -
     *   the sprite and Copper register contracts' own shape, and it
     *   covers every audio register too.
     *
     *   RELATIVE TO THE CIA STREAMS AND THE VERTB LATCH ABOVE IT IS
     *   FREE: audio touches INTREQ bits 7-10 only, the CIA edges bits 3
     *   and 13, the frame wrap bit 5 - disjoint bits, disjoint state,
     *   and audio reads no CIA field. It is placed after them because
     *   that keeps the frame-wrap block whole, not because it must be.
     *
     *   BEFORE bpl_tick IT IS ALSO FREE, and for a structural reason
     *   (D6): the four audio slots are ODD and sit below any DDF
     *   program's first fetch cell ($13 < $18 - R0414's clamp
     *   invariant), so no bitplane claim can ever reach them and audio
     *   needs no `bpl_claimed`. It denies nobody and nobody denies it.
     */
    AM_ENGINE_PROF_BEGIN(CAL, 0u)
    AM_ENGINE_PROF_END(CAL)
    AM_ENGINE_PROF_BEGIN(AUD, am_ep_aud_class(chipset))
    aud_tick(chipset, timing, storage, &changed);
    AM_ENGINE_PROF_END(AUD)
    /*
     * R0416 (ADR-0031 Decisions 3, 4 and 7) - THE DISK CONTROLLER,
     * BESIDE the audio stage and BEFORE the derive block. Manifest
     * Sec 16.4 asks for both halves of the ordering, and here they
     * differ exactly as R0413's do:
     *
     *   BEFORE THE DERIVE BLOCK IS A CONSTRAINT, and it is the whole of
     *   ADR-0031 D7. A DSKBLK raised at this colour clock must enter
     *   THIS colour clock's derived IPL, so the disk stage has to run
     *   while `changed` is still open - which keeps ADR-0023 Decision
     *   3's "exactly two derivation points" TRUE AND UNAMENDED, because
     *   disk feeds the first point rather than adding a third. (The
     *   drive boundary's own DSKSYN is the other side of the same
     *   contract: it arrives from OUTSIDE the tick and re-derives
     *   itself, which is the second point reached by a new caller.)
     *   The reading direction of the same contract is the standing N+1
     *   shape: a Copper MOVE into DSKLEN or DSKPT lands later in the
     *   colour clock, through the write path after cop_tick, so the
     *   engine first sees it at N+1 - and that applies to every disk
     *   register.
     *
     *   RELATIVE TO aud_tick IT IS FREE, and free STRUCTURALLY rather
     *   than by inspection: the two engines share no state, no slot
     *   ($07-$0B against $0D-$13) and no INTREQ bit (1 and 12 against
     *   7-10). Neither can observe the other within a colour clock.
     *   Placed after it because that is where a newly added stage
     *   goes, not because it must be.
     *
     *   BEFORE bpl_tick IT IS ALSO FREE, for ADR-0029 D6's reason
     *   applied again: the three disk slots are ODD and sit below any
     *   DDF program's first fetch cell ($0B < $18 - R0414's clamp
     *   invariant), so no bitplane claim can ever reach them and the
     *   channel needs no `bpl_claimed`.
     */
    AM_ENGINE_PROF_BEGIN(DSK, 0u)
    dsk_tick(chipset, timing, storage, &changed);
    AM_ENGINE_PROF_END(DSK)
    /*
     * R0417 (ADR-0032 Decisions 6 and 7) - PAULA'S UART, BESIDE the
     * audio and disk stages and BEFORE the derive block. Manifest
     * Sec 16.4 asks for both halves of the ordering, and here they
     * differ exactly as R0413's and R0416's do:
     *
     *   BEFORE THE DERIVE BLOCK IS A CONSTRAINT, and it is the whole of
     *   ADR-0032 D6. A TBE or an RBF raised at this colour clock must
     *   enter THIS colour clock's derived IPL, so the UART has to run
     *   while `changed` is still open - which keeps ADR-0023 Decision
     *   3's "exactly two derivation points" TRUE AND UNAMENDED, because
     *   the UART feeds the first point rather than adding a third. The
     *   serial SEAM adds no point either, and that is D3's own choice:
     *   am_chipset_serial_rx sets a pin level and raises nothing, so
     *   unlike am_chipset_disk_input it never has to re-derive from
     *   outside the tick. The reading direction of the same contract is
     *   the standing N+1 shape: a CPU or Copper write to SERDAT or
     *   SERPER lands later in the colour clock, through the write path
     *   after cop_tick, so the engine first sees it at N+1.
     *
     *   RELATIVE TO aud_tick AND dsk_tick IT IS FREE, and free
     *   STRUCTURALLY rather than by inspection: the three engines share
     *   no state and no INTREQ bit - {0, 11} here against {7-10} for
     *   audio and {1, 12} for disk - so none of them can observe
     *   another within a colour clock. Placed after them because that
     *   is where a newly added stage goes, not because it must be.
     *
     *   BEFORE bpl_tick IT IS FREE VACUOUSLY, and that is stronger than
     *   the reason its two neighbours have (ADR-0032 D7): they need
     *   R0414's clamp invariant to show that no bitplane claim can
     *   reach their slots, while the UART HAS NO SLOT AT ALL. It is not
     *   a DMA channel - node01A0's UART is CPU-driven, there is no
     *   pointer register and no DMACON bit - so there is nothing for
     *   the fetch engine to contend with.
     */
    AM_ENGINE_PROF_BEGIN(SER, 0u)
    ser_tick(chipset, &changed);
    AM_ENGINE_PROF_END(SER)

    /*
     * R0407 (ADR-0023 Decision 5) as amended by R0530 (Amendment A1,
     * interpretation I-5) - THE PORTS/EXTER WIRING, sampled after the CIA
     * streams above because the streams are what can have changed a line
     * during this colour clock.
     *
     * I-5: the INTREQ bit FOLLOWS THE LEVEL of the CIA's /IRQ line. The
     * AHRM describes INT2* and INT6* as level-sensitive, wired-OR
     * interrupt inputs (nodes 029F, 02B1), and F-II4's "becomes a 1 WHEN
     * the system line ... BECOMES a logic 0" is what a latch following
     * the level does too. So: if the line is asserted and the bit is
     * clear, the bit is set. The board wiring is CIA-A -> INT2* -> bit 3
     * (PORTS, level 2) and CIA-B -> INT6* -> bit 13 (EXTER, level 6).
     *
     * WHAT THIS DELIBERATELY DOES NOT DO: a line RELEASING clears nothing
     * at all, because INTREQ is a latch (F-II1) whose only clears are a
     * program's INTREQ write and am_chipset_reset. And a clear written
     * while the line is still low does not stick: it is undone IN THE
     * SAME COLOUR CLOCK by the two statements at the tail of
     * am_chipset_custom_write (A1.D2, R-0023-TIMING) and, failing that,
     * at the next run of this block. That is what makes the system's own
     * clear after a server chain (RKM node030C) harmless: under the edge
     * rule I-4, Kickstart 1.3's Exec clearing PORTS after the chain
     * erased the only event there would ever be (R-WB1). The costs of the
     * rule (a handler that never reads the ICR is re-entered after every
     * return; clear-then-read costs one extra entry) are A1.D1's. I-5 is
     * an interpretation, reversible in one comparison: R-0023-I5.
     *
     * `changed` tracks the DERIVATION INPUTS only. Updating irq_prev_*
     * changes no input, so a colour clock in which nothing but the
     * memory moved re-derives nothing - which keeps the common case,
     * every quiet CCK, at two comparisons. irq_prev_* are still written
     * here, exactly as before, but NO DECISION reads them any more: they
     * are observed state for the determinism memcmp and the barrier hash
     * (A1.D4, R-0023-PREV).
     *
     * R0409: the flag is the FUNCTION's now, not this block's, so the
     * frame wrap's VERTB set and these two sets reach ONE derive_ipl
     * call between them - one derivation per colour clock, whichever
     * combination of the three fired.
     */
    {
        if (chipset->cia_a.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_PORTS) == 0u) {
            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_PORTS);
            changed = 1;
        }
        chipset->irq_prev_a = chipset->cia_a.irq_line;

        if (chipset->cia_b.irq_line != 0u && (chipset->intreq & AM_CHIPSET_INT_EXTER) == 0u) {
            chipset->intreq = (uint16_t)(chipset->intreq | AM_CHIPSET_INT_EXTER);
            changed = 1;
        }
        chipset->irq_prev_b = chipset->cia_b.irq_line;
    }

    /*
     * R0410 (ADR-0026 Decisions 2/3/4) - THE FETCH ENGINE, and the
     * placement is a decision rather than an accident.
     *
     * It sits LAST because it is INDEPENDENT of everything above it:
     * it reads bplcon0, the DDF/DIW registers, dmacon and the clock,
     * and writes only bitplane state - it touches no interrupt input,
     * so no derivation ordering can be disturbed by where it goes, and
     * ADR-0023 Decision 3's "exactly two derivation points" stays true
     * with nothing to check.
     *
     * The AHRM's historical priority order (F-6: fixed DMA channels,
     * then Copper, then blitter, then the 68000) is about who gets THE
     * BUS, and this codebase expresses it where it actually happens -
     * in `bpl_claimed` and the bus's own denial loop - not in the order
     * of two independent statements inside one function. Saying so here
     * is cheaper than leaving a reader to wonder (Manifest Sec 7.2).
     */
    AM_ENGINE_PROF_BEGIN(BPL, am_ep_bpl_class(chipset, timing))
    bpl_tick(chipset, timing, storage);
    AM_ENGINE_PROF_END(BPL)
    /*
     * R0411 (ADR-0027 Decisions 3/4/5) - THE COPPER, LAST, and the
     * order between these two lines is the release's one ordering
     * decision.
     *
     * It runs AFTER the fetch engine because display DMA outranks the
     * Copper (F-AG1) and the Copper's slot test READS `bpl_claimed`:
     * the engine has to have decided this colour clock before the
     * Copper can ask whether anything is left of it. Running them the
     * other way round would make the Copper consult last clock's
     * answer - a prediction, which is exactly what ADR-0026 Decision 3
     * built the single-spelling claim scalar to avoid.
     *
     * The observable consequence is contracted in cop_tick's own note:
     * a Copper MOVE to a fetch register at colour clock N is first seen
     * by the engine at N+1.
     */
    AM_ENGINE_PROF_BEGIN(COP, am_ep_cop_class(chipset, timing))
    cop_tick(chipset, timing, storage);
    AM_ENGINE_PROF_END(COP)
    /*
     * R0412 (ADR-0028 Decisions 2 and 4) - THE EIGHT SPRITE CHANNELS,
     * and Manifest Sec 16.4 asks for BOTH halves of the ordering to be
     * stated, because only one of them is a constraint:
     *
     *   AFTER bpl_tick IS A CONSTRAINT. Display DMA takes precedence
     *   over sprite DMA (F-BP12, node012B), and spr_tick's denial test
     *   READS the `bpl_claimed` the fetch engine records for THIS
     *   colour clock. Run before it, the channels would consult last
     *   clock's answer - a prediction, which is exactly what ADR-0026
     *   Decision 3's single-spelling claim scalar exists to prevent.
     *
     *   RELATIVE TO cop_tick IT IS FREE, and free for a structural
     *   reason rather than by inspection: the Copper acts only on EVEN
     *   colour clocks (F-CP11's shared class) and a sprite channel only
     *   on the sixteen ODD positions of $18-$37 (F-SP1), so within one
     *   colour clock at most one of the two can act at all. The one
     *   thing spr_tick does at an even hpos - CC-21's field restart at
     *   (vpos 1, hpos 0) - writes only `spr_state`, which no Copper
     *   MOVE can reach. Placed last because that is where a newly added
     *   engine goes, not because it has to be.
     *
     * The consequence worth contracting, the R0411 note's shape: a
     * Copper MOVE to a sprite pointer or control register at colour
     * clock N is seen by the channels at their next slot, which is the
     * same line if the MOVE landed before it and the next line if not.
     */
    AM_ENGINE_PROF_BEGIN(SPR, 0u)
    spr_tick(chipset, timing, storage);
    AM_ENGINE_PROF_END(SPR)
    /* R0518 (ADR-0066): Denise's slot is gone from the tick - her inputs were
     * recorded above (ENGINE phase) and she replays the line at its close. The
     * phase switch between spr_tick and blt_tick is the point check (1) pins
     * (the Blitter makes no register writes; the switch here is exact). */
    chipset->den_tick_phase = 0u;
    AM_ENGINE_PROF_BEGIN(BLT, 0u)
    blt_tick(chipset, timing, storage, &changed);
    AM_ENGINE_PROF_END(BLT)
    if (changed) {
        derive_ipl(chipset);
    }
    return AM_OK;
}
