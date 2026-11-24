#include "aminds/am_bus.h"
#include "aminds/am_present.h"   /* R0528 (ADR-0072): the presentation log */
#include "aminds/am_denise.h"
#include "aminds/am_paula.h"          /* R0519 (ADR-0067) - Paula's output process */
static void bus_den_close(am_bus_t *bus);
static int bus_rec_reset_at_last_clock(const struct am_den_record *rec);
static void bus_den_open(am_bus_t *bus, uint8_t first_hpos);
static void bus_pa_through(am_bus_t *bus, uint64_t last, int deliver);
#ifdef AM_CORES
/* R0541 (ADR-0080 D6, D8.4, D9): the spin primitive of the eight core-0 waits, and the drain built on it */
static am_status_t cores_spin(am_bus_t *bus, uint8_t name, uint64_t awaited);
static am_status_t cores_drain(am_bus_t *bus, uint8_t name, uint64_t through);
/* R0555 (ADR-0085 D4.6 (c)): 1 iff the drain behind Denise is active and a mark or a sample still waits (the sink changes' loop) */
static int bus_pres_held_work(const am_bus_t *bus);
#ifdef AM_CORES_CHECK
static unsigned bus_chk_rows_depth;   /* R0555 (ADR-0085 D11, T-PFULL): am_bus_deliver_rows in progress on a logged machine (test build) */
#endif
#endif
#include "aminds/am_timing.h"
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"   /* R0436 (ADR-0044) - the display hook */
#include "aminds/am_audio_sink.h"     /* R0438 (ADR-0046) - the audio hook   */
#include "aminds/am_drive.h"          /* R0462 (ADR-0061) - DF0, a per-CCK participant */
#include <stddef.h>
#include <string.h>
/* Research instrument, OFF by default: the AM_ENGINE_PROF_* pairs around
 * enter_one_cck's three call sites and, inside it, around am_timing_tick
 * and am_chipset_tick expand to nothing unless AM_ENGINE_PROFILE is
 * defined (the build-rpi4-pmu research build only), leaving this
 * translation unit byte-identical. See that header. */
#include "aminds/am_engine_profile.h"
#ifdef AM_EXT_DRIVES
static am_status_t bus_drv_recompute(am_bus_t *bus);   /* R0570 (ADR-0091 D4.7): the merged word's one recompute */
#ifdef AM_EXT_DRIVES_CHECK
#include <stdio.h>
#include <stdlib.h>
/*
 * R0570 (spec 6.3; test-only, as AM_CORES_CHECK): THE INVARIANT ASSERTED. At the entry of every colour clock the merged word equals the
 * minimum of the attached drives' next boundaries (with DF0 alone: DF0's own), unless that minimum is already below the clock - the
 * refusal's case, which the match then reports. A recompute dropped anywhere fails here at the next colour clock.
 */
static void bus_xd_check(const am_bus_t *bus)
{
    uint64_t earliest = UINT64_MAX;
    unsigned u;

    for (u = 0u; u < 4u; u++) {
        const am_drive_t *d = (u == 0u) ? bus->drive : bus->ext[u - 1u];

        if (d != NULL && am_drive_next_boundary_cck(d) < earliest) {
            earliest = am_drive_next_boundary_cck(d);
        }
    }
    if (earliest >= bus->timing->cck && bus->drv_next != earliest) {
        fprintf(stderr, "AM_EXT_DRIVES_CHECK FAILED: at cck %llu drv_next %llu, the attached drives' earliest boundary %llu\n",
                (unsigned long long)bus->timing->cck, (unsigned long long)bus->drv_next, (unsigned long long)earliest);
        fflush(stderr);
        abort();
    }
}
#endif
#endif

/*
 * One granted word bus cycle is four 68000 clock periods (research
 * finding F-9), and the 68000 clock is exactly 2 x CCK (ADR-0013
 * Decision 1), so a grant costs exactly two colour clocks. Named rather
 * than written as a literal 2, because the two 2s in this file mean
 * different things: this one is a bus-cycle duration, the other is the
 * clocks-per-CCK ratio already named by am_timing.h.
 */
#define AM_BUS_CYCLE_CCK 2u

/*
 * Enters one colour clock, in ADR-0015 Decision 4's order and no other:
 * since R0431 (ADR-0040 D3, which AMENDS that Decision) step (0) - the
 * publication of BPLCON0's LACE to the master clock - then Timing, then
 * every clocked participant in the AHRM's historical priority order. R0352 wrote "today that participant list is one no-op
 * hook"; it is called anyway, so that the order is structural code and
 * the Custom Chipset milestone fills a slot that already exists rather
 * than inventing one (Manifest Sec 7.2 - the order is not a comment).
 * That slot now holds the two 8520s, Paula's interrupt backbone, the
 * beam's VERTB latch, Agnus's bitplane fetch engine and - since R0411 -
 * the Copper, which is the first participant in it that runs a guest's
 * own program.
 *
 * `storage` is CARRIED THROUGH and consulted by nothing here (ADR-0026
 * Decision 4): the bus owns no memory, so it hands the view to the
 * participant that needs it and keeps nothing. NULL is the bench
 * posture and reaches the chipset as NULL, which fetches nothing.
 *
 * The arbiter test is deliberately NOT here: whether a pending access
 * may be granted at the CCK just entered is the caller's step (3), and
 * an idle elapse has nothing pending to test.
 *
 * STEP (0), R0431 (ADR-0040 D3) - THE MASTER CLOCK'S FIRST INPUT FROM A
 * PARTICIPANT, and the bus carries it because the bus is the one
 * component that already holds both pointers non-const for exactly this
 * purpose (ADR-0015 E3's wiring). One bit - BPLCON0's LACE - travels
 * chipset -> clock, and the clock consults it only at the field wrap
 * (convention C-IL1). The alternatives are on ADR-0040's record: a tick
 * parameter (fifteen call sites for a value that is 0 at fourteen of
 * them), a non-const timing pointer inside the chipset (ADR-0013
 * D3(d)'s boundary, for one bit), the machine layer (which does not
 * tick), and the clock reading the chipset (a dependency from the clock
 * to a participant - the wrong direction for the component everything
 * else is timed by).
 *
 * IT PUBLISHES ON A CHANGE, comparing against THE CLOCK'S OWN `lace`
 * and not against a shadow held here (ratification condition C-R2). The
 * property the "no invented latency" claim rests on is that the mirror
 * EQUALS its source at every colour clock, and the comparison is what
 * holds it: a shadow could disagree with the clock whenever the clock
 * is reset without it, and would then suppress the very publication
 * that restores agreement. So a BPLCON0 write landing on the last
 * colour clock of a field - by the CPU or by a Copper MOVE - is seen by
 * that field's wrap, because the next entry publishes first and its
 * tick IS the wrap. Reading bus->timing->lace directly is the shape
 * cpu_slot_is_eligible already established with bus->timing->hpos.
 *
 * THE STATUS IS PROPAGATED although the failure is structurally
 * unreachable - the setter fails only on a NULL or uninitialized clock,
 * both rejected at am_bus_init - because the very next line propagates
 * am_timing_tick's identical unreachable failure, and one function with
 * two treatments of the same unreachable failure is a reader's puzzle.
 */
static am_status_t enter_one_cck(am_bus_t *bus, struct am_memory *storage)
{
    am_status_t status;

#ifdef AM_EXT_DRIVES
#ifdef AM_EXT_DRIVES_CHECK
    bus_xd_check(bus);   /* R0570 (spec 6.3): test-only */
#endif
#endif
    if (am_chipset_interlace_enabled(bus->chipset) != bus->timing->lace) {
        status = am_timing_set_interlace(bus->timing,
                                         am_chipset_interlace_enabled(bus->chipset));
        if (status != AM_OK) {
            return status;
        }
    }

    AM_ENGINE_PROF_BEGIN(TIM, 0u)
    status = am_timing_tick(bus->timing);
    AM_ENGINE_PROF_END(TIM)
    if (status != AM_OK) {
        return status;
    }
    if (bus->timing->hpos == 0u && bus->denise != NULL) {
        /* R0518 (ADR-0066 D1-D2): the line closes at its last clock; the
         * record is complete, Denise replays it (the host's schedule), and the
         * next record opens before this clock's tick can append to it.
         * R0521 (ADR-0069 D6): at the field wrap (the beam at (0,0)), the
         * field is counted - unless the closing record holds a RESET_INSTR
         * stamped at the line's last clock, ADR-0066 D3's predicate - before
         * the record is handed over; on every schedule, attached or not. */
        if (bus->timing->vpos == 0u
                && !bus_rec_reset_at_last_clock(&bus->den_recs[bus->den_open])) {
            bus->fields_closed++;
        }
        bus_den_close(bus);
        bus_den_open(bus, 0u);
    }
    AM_ENGINE_PROF_BEGIN(CHIP, 0u)
    status = am_chipset_tick(bus->chipset, bus->timing, storage);
    AM_ENGINE_PROF_END(CHIP)
    if (bus->chipset->den_record_overflow) {
        return AM_ERROR_CAPACITY;    /* R-DN1: never a dropped entry */
    }
    if (status != AM_OK) {
        /*
         * R0436 (ADR-0044 Gate 3 note 1): the display hook fires ONLY on
         * a successful tick. A faulting cycle has no valid published line,
         * so we return its status without touching the sink.
         */
        return status;
    }

    /*
     * R0462 (ADR-0061 D4.1) - THE DRIVE, immediately after the chipset
     * and only on a successful tick, which is why it sits inside the
     * CHIP bucket's shadow rather than before the return above: a
     * faulting chipset has no boundary state worth sampling, and the
     * drive would then read pins from a chip that just failed.
     *
     * R0467 (ADR-0061 Amendment A1) - IT IS A SCHEDULED PARTICIPANT, and
     * this is the line the whole release exists for. The drive used to be
     * TICKED here on every colour clock: five pin bits sampled about 3.5
     * million times a second, roughly 165 executed instructions under
     * LTO, EVEN WITH THE MOTOR OFF. That cost was ADR-0061 D4.6's, gated
     * on RTF-3 >= 1.15x - and when the criterion was finally read it
     * FAILED at 104, with the bare machine down from 138/137/133 to 110
     * at identical guest workload. The fallback D4.6 pre-declared is now
     * engaged: the drive names the colour clock at which it next wants to
     * be entered, and the always-paid cost here is ONE LOAD AND ONE
     * COMPARE.
     *
     * THE COMPARE IS AN EQUALITY, AND A `>=` IS FORBIDDEN (I-4). Equality
     * is safe only because enter_one_cck is entered exactly once for
     * every colour clock, from its three call sites; a `>=` would HIDE a
     * missed clock instead of failing on it.
     *
     * am_drive_next_boundary_cck is `static inline` and answers
     * UINT64_MAX for a NULL drive, so the bench posture - a bus composed
     * without a machine - can never match a real colour clock and needs
     * no separate NULL test. The status is NOT discarded: a drive that
     * refuses (a never-initialized one, or one armed with its motor off)
     * must keep propagating out of enter_one_cck exactly as it did when
     * the per-CCK tick refused.
     */
#ifdef AM_EXT_DRIVES
    /*
     * R0570 (ADR-0091 D4.7, D5, D4.6; RATIFIED by Francesco 2026-11-24, "a: sì,
     * ratifico (Recommended)"; spec 6.1, 7, 5.5b.2) - FOUR DRIVES, ONE MERGED
     * WORD. The always-paid cost is still ONE LOAD AND ONE COMPARE (ADR-0061
     * A1): drv_next is the minimum of the attached drives' next boundaries,
     * the equality of I-4 unchanged. At a match, in unit order, every drive
     * whose boundary is now is entered, with the bus's two decisions:
     *   deliver - no attached lower-numbered drive is SERVING (selected,
     *       spinning, loaded): the lowest-numbered serving drive alone
     *       delivers its word and its index (M4 a's convention [CONV]); a
     *       serving drive called with deliver 0 counts in twosel;
     *   live_sel - for DF3, SEL3* read LIVE here, once per DF3 boundary (timer
     *       A can move PB6 with no event: D-PBON (b)); -1 for DF0-DF2, whose
     *       selects prev_pins holds exactly (CONV-DT1 as amended, PB0-PB5).
     * A drive whose boundary is BELOW now is a stale merged word: refused, as
     * the drive's own refusal (I-1) propagates; every status propagates.
     * Then the recompute.
     */
    if (bus->timing->cck == bus->drv_next) {
        uint64_t now = bus->timing->cck;
        int lower_serving = 0;
        unsigned u;

        for (u = 0u; u < 4u; u++) {
            am_drive_t *d = (u == 0u) ? bus->drive : bus->ext[u - 1u];
            int live = -1;

            if (d == NULL) {
                continue;
            }
            if (am_drive_next_boundary_cck(d) < now) {
                return AM_ERROR_NOT_INITIALIZED;
            }
            if (am_drive_next_boundary_cck(d) == now) {
                int deliver = !lower_serving;

                if (u == 3u) {
                    live = ((am_chipset_disk_drive_pins(bus->chipset) & am_drive_select_bit(d)) == 0u) ? 1 : 0;
                }
                if (!deliver && am_drive_serving(d, live) && bus->twosel < UINT32_MAX) {
                    bus->twosel++;
                }
                status = am_drive_word_boundary_ex(d, bus->chipset, now, deliver, live);
                if (status != AM_OK) {
                    return status;
                }
            }
            if (am_drive_serving(d, live)) {
                lower_serving = 1;
            }
        }
        status = bus_drv_recompute(bus);
        if (status != AM_OK) {
            return status;
        }
    }
#else
    if (bus->timing->cck == am_drive_next_boundary_cck(bus->drive)) {
        status = am_drive_word_boundary(bus->drive, bus->chipset,
                                        bus->timing->cck);
        if (status != AM_OK) {
            return status;
        }
    }
#endif

    /*
     * R0436 (ADR-0044 D2) - THE DISPLAY SINK HOOK, the R0396 trace hook's
     * shape one layer in (per colour clock, not per bus cycle, because
     * line completion is a per-CCK event - review O2). When a line just
     * completed (post-tick hpos == 0, the line wrap - am_chipset.c's own
     * "Post-tick hpos 0 IS the line wrap") and a sink is attached, hand
     * it am_chipset_display_line's result: the just-completed buffer,
     * borrowed under C-DN8 and stable until the next line boundary.
     *
     * am_chipset_display_line is called from EXACTLY HERE in all of
     * src/machine (tests/check_bus_discipline.sh check (5) enforces it):
     * the sink is the accessor's one licensed src/ caller, so a
     * participant TU reaching the Display Representation to forward it
     * outward - the §14.3 inversion D2 rejects - fails that check loudly.
     *
     * GATE 3 NOTE 3 (startup guard): guard on the accessor's OWN validity
     * (units > 0), not on hpos == 0 alone. Before the first real line has
     * been fetched the accessor honestly returns units == 0; a zero-units
     * line must not be delivered as a spurious empty line.
     *
     * GATE 3 NOTE 2 (ordering): on_line BEFORE on_frame at the field wrap.
     * When this tick both completes a line (hpos == 0) and wraps the
     * field (post-tick vpos == 0), the just-completed line is the field's
     * last; it reaches the sink first, then on_frame marks the boundary,
     * so a single-buffered implementation draws the final line before it
     * presents.
     */
    if (bus->timing->hpos == 0u) {
        /* R0519 (ADR-0067 D3): the closed record's samples first - Paula
         * processed it at the close above - so a record's samples reach the
         * sink before its row, as the Reference's taps preceded its line. */
        am_bus_deliver_samples(bus);
        /* R0518 (ADR-0066 D3): the bus delivers Denise's rows - here, at the
         * Reference's own point - and on_frame at the beam's wrap. */
        am_bus_deliver_rows(bus);
    }

    /*
     * [R0519: this block and the next describe the Reference's tap and are
     * kept for the record. The accessor, the mix and the filter moved to
     * am_paula.c (ADR-0067 D1); what remains here is the R0519 block below.]
     *
     * R0438 (ADR-0046 D2) - THE AUDIO SINK TAP, the display hook's shape
     * for a mixed stereo sample. It is guarded by the same successful-tick
     * gate above (a faulting cycle already returned, C5) and fires when a
     * sink is attached and the STATELESS predicate timing->cck % 64 == 0
     * holds (C2 - a property of the master clock the bus already carries,
     * NOT a tap-counter field, so an unattached run gains no state and is
     * byte-identical). K = 64 CCK is the time-domain oversampling of D2/C4.
     *
     * THE MIX IS BY THE ACCESSOR'S OWN PUBLISHED SIDE MAP (C3, §16.3 No
     * Hidden Coupling): left = Sum sample[x] where side[x] == LEFT, right =
     * Sum where side[x] == RIGHT. The SRC-4 channel->side assignment
     * ADR-0045 D4 owns is read from out.side[x], never re-encoded as a
     * hardcoded ch0+ch3 / ch1+ch2 list here. Each channel's sample is
     * -8192..+8128 (R0437 D2), so a two-channel side sum is -16384..+16256
     * (C1) - inside int16, no saturation, so the accumulation is a plain
     * int32 sum cast down with nothing to clamp.
     *
     * am_chipset_audio_output is called from EXACTLY HERE in all of
     * src/machine (tests/check_bus_discipline.sh check (6) enforces it):
     * the sink is the accessor's one licensed src/ caller, mirroring the
     * display sink's check (5). The tap READS the representation and
     * mutates no model state; a quiescent channel's accessor result is its
     * held sample times the live volume (R0432's aud_quiet gate is
     * untouched - the tap only reads).
     *
     * IT GATES ON THE ACCESSOR'S AM_OK (C5), like the display hook: a
     * failed read (structurally unreachable here - the chipset is
     * initialized) publishes no sample.
     */
    /*
     * R0498 (ADR-0045 Amendment A1, RATIFIED 2026-09-24) SPLITS THIS IN
     * TWO, and the split is the amendment's D1: the MACHINE's output
     * stage - the mix and the low-pass filter node00ED and node00EE
     * describe - runs on this cadence WHETHER OR NOT A SINK IS ATTACHED,
     * because an A500 carries that network whatever it is plugged into
     * and the machine's own state may not depend on who is listening;
     * the SINK CALL stays exactly where D2 put it, behind the NULL
     * guard. D2's substance is untouched and a note records it there:
     * the bus still gains no state (the predicate is still
     * `cck % 64 == 0`), the mix is still by the accessor's published
     * side map, and an attached run and an unattached run are still
     * bit-identical in machine state - which is now true of MORE of the
     * machine than before, not less.
     */
    /*
     * R0519 (ADR-0067 D2 (a), amending ADR-0046 D2) - THE TAP IS NOW AN
     * APPEND. At the Reference's own point - after a successful chipset tick,
     * the drive and the hpos-0 delivery - and under the same stateless
     * predicate, the bus records the eight raw values the output stage reads
     * (aud_outsample[x], aud_vol[x] unclamped) as a TAP entry of the open
     * line record. Paula's output computes the sample from it with the
     * Reference's arithmetic, moved (am_paula.c): the clamp, the side map,
     * the mix and ADR-0045 A1's filter, which still runs whether or not a
     * sink is attached. The bus delivers the sample from Paula's ring by the
     * end of the step that executed this clock (ADR-0067 D3).
     *
     * am_chipset_audio_inputs is the bus's only read of audio state and is
     * called from EXACTLY HERE (tests/check_bus_discipline.sh check (6)); as
     * the Reference's tap did on a failed accessor, no TAP is appended if it
     * fails (structurally unreachable on a composed machine). A full list
     * raises the record-overflow flag and the clock fails - never a dropped
     * entry (ADR-0066 R-DN1's rule, ADR-0067 D2).
     */
    if ((bus->timing->cck % (uint64_t)AM_CHIPSET_AUD_OUTPUT_CADENCE_CCK) == 0u
            && bus->paula != NULL) {
        int8_t outsample[4];
        uint16_t vol[4];

        if (am_chipset_audio_inputs(bus->chipset, outsample, vol) == AM_OK) {
            if (am_pa_record_append(&bus->den_recs[bus->den_open], (uint8_t)AM_PA_KIND_TAP,
                                    (uint8_t)bus->timing->hpos, outsample, vol) != AM_OK) {
                bus->chipset->den_record_overflow = 1u;
            }
            if (bus->chipset->den_record_overflow) {
                return AM_ERROR_CAPACITY;
            }
        }
    }
    /* R0519 (ADR-0067 D3): Paula's sticky ring-overflow flag, raised only by
     * a close's processing, fails the clock of that close - after its TAP, so
     * no entry is lost to the return. */
    if (bus->timing->hpos == 0u && bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;
}

/*
 * Pays the outstanding cycle debt one colour clock at a time,
 * decrementing only after a clock has actually been consumed - so a
 * participant that fails mid-settle leaves the REMAINING debt
 * outstanding rather than silently forgiving it.
 */
static am_status_t settle_debt(am_bus_t *bus, struct am_memory *storage)
{
    am_status_t status;

    while (bus->cycle_cck_debt > 0u) {
        AM_ENGINE_PROF_BEGIN(CCK, 2u)     /* class 2: settle_debt, the boundary catch-up */
        status = enter_one_cck(bus, storage);
        AM_ENGINE_PROF_END(CCK)
        if (status != AM_OK) {
            return status;
        }
        bus->cycle_cck_debt--;
    }
    return AM_OK;
}

/*
 * The eligibility rule, in one place: a slot is CPU-eligible if and
 * only if hpos is EVEN (H-3, read from Figure 6-9's structure - see
 * am_bus.h) OR the blitter released this colour clock (R0496, ADR-0036
 * A2 / C-BL22 - the block below). A plain, non-fallible internal function, in the same shape
 * and for the same reason as am_timing.c's own line-length helper.
 */
static int cpu_slot_is_eligible(const am_bus_t *bus)
{
    /*
     * R0396: the parity rule has ONE spelling now. R0395 added
     * am_chipset_slot_is_cpu_eligible so the chipset and the bus would
     * agree on one definition, and left this local copy behind - which
     * made that claim false. AM_SLOT_CPU_ELIGIBLE is the shared
     * definition; it is a macro rather than a cross-module call because
     * this predicate sits inside the denial loop, the hottest path in
     * the machine, and a call per iteration is a real cost on the
     * bare-metal target.
     */
    /*
     * R0496 (ADR-0036 A2, D7-A2.3): an ODD slot is the 68000's in ONE
     * case - the blitter released it this colour clock (node012B: "the
     * blitter will release the bus for one cycle", a cycle FOR the
     * 68000, at whatever parity the count reached 3 on). Every other
     * odd slot stays the grid's: F-6 and H-3 are untouched for the
     * uncontended machine.
     */
    /*
     * R0506 (ratified by Francesco 2026-09-30, in the release document):
     * THE 68000 IS GRANTED THE FIRST OPEN SLOT AT OR AFTER ITS REQUEST,
     * WHATEVER ITS PARITY. F-6's "even-numbered cycles" and H-3's one-CCK
     * mis-phase wait describe the allocation of the uncontended machine
     * (node012B, Figure 6-10), not a lock: when the even slot is taken and
     * the odd one is open, Agnus grants the odd one (WinUAE 975a167c
     * custom.cpp:16079 dma_cycle; vAmiga 7ae95310 Agnus.cpp:489). The
     * released-cycle rule of ADR-0036 A2 (C-BL22) is now a special case
     * of this one. What still denies the 68000 is the slot's OWNER: a
     * REFRESH slot, a fixed channel's transfer (dma_slot_taken), a
     * bitplane cell, the Copper, the blitter - the priority order below,
     * unchanged. State of the Art's Copper MOVE runs took every even slot
     * of a line and, under the old reading, the 68000 with them.
     */
    {
        am_slot_class_t cls = AM_SLOT_CLASS_FREE;

        if (am_chipset_slot_class(bus->timing->hpos, &cls) != AM_OK
                || cls == AM_SLOT_CLASS_REFRESH) {
            return 0;
        }
        if (am_chipset_fixed_slot_taken(bus->chipset)) {
            return 0;
        }
    }
    /*
     * R0410 (ADR-0026 Decision 3) - THE ARBITER'S FIRST REAL COMPETITOR.
     *
     * Parity says the slot is the 68000's. Agnus may still have taken
     * it: with more than four lores planes, or three or more hires
     * planes, the fetch pattern's EVEN cells carry a plane, and "if
     * there are more than four bitplanes, bitplane DMA will begin to
     * steal cycles from the 68000" (F-BP3).
     *
     * ONE SCALAR READ, and the reason it is only that is the whole of
     * ADR-0026 D3: the tick for this colour clock has ALREADY decided
     * and recorded the answer, so this consults a fact and never
     * recomputes a window. The mask test lives in the tick, where it
     * always was. An ODD slot reaches here in ONE case only - the
     * blitter released it (R0496, ADR-0036 A2) - and a released slot
     * passed D6's open test in the tick, so the three claimant tests
     * below hold trivially for it; they run anyway, because they ARE
     * the priority order, stated once.
     */
    if (am_chipset_bitplane_claims(bus->chipset)) {
        return 0;
    }
    /*
     * R0411 (ADR-0027 Decision 3) - THE ARBITER'S SECOND REAL
     * COMPETITOR, and it amends R0356's eligibility clause exactly as
     * R0410 amended it: one more recorded fact, read and not recomputed.
     *
     * The Copper shares the 68000's own even slot class - Figure 6-9's
     * open boxes are labelled "Slots available for Blitter, Copper and
     * 68000" (am_chipset.h transcribes it) - and it OUTRANKS the 68000
     * there: "the Copper steals memory cycles from either the blitter
     * or the 680x0" (F-CP8). Priority order is therefore expressed by
     * the order of these two tests plus the tick's own: display DMA,
     * then the Copper, then the 68000.
     */
    if (am_chipset_copper_claims(bus->chipset)) {
        return 0;
    }
    /*
     * R0426 (ADR-0036 Decision 6) - THE ARBITER'S THIRD REAL COMPETITOR,
     * and it amends the clause exactly as R0410 and R0411 amended it:
     * one more recorded fact, read and not recomputed.
     *
     * It comes LAST of the three because that IS the priority order.
     * node012B: "The lowest priorities are assigned to the blitter and
     * the 68000, in that order" - so display DMA, then the Copper, then
     * the blitter, then the 68000, expressed by the order of these three
     * tests plus the tick's own engine order and nowhere else.
     *
     * ONE INLINE SCALAR READ ON THE HOTTEST PATH IN THE MACHINE, and it
     * is evaluated only when the two tests above have already passed
     * (Manifest Sec 7.3-5). The blitter's own slot rule reads five other
     * engines' state; recomputing any of it here would be the R0396
     * two-spelling defect a third time, and a worse one, because the
     * copy could not be written without duplicating those five engines
     * too.
     *
     * A CPU DENIED BY THE BLITTER COUNTS IN `steal_wait` LIKE ANY OTHER
     * AGNUS DENIAL: ADR-0027 widened the field's DEFINITION to "any
     * Agnus DMA claimant", which was written for this. The record stays
     * 24 bytes and per-thief attribution stays deferred (ADR-0036 D9).
     */
    return !am_chipset_blitter_claims(bus->chipset);
}

/*
 * R0396 - the trace hook. Called ONLY behind `bus->trace != NULL`, so
 * a machine with tracing off never reaches it and never pays for it.
 */
static void trace_record(am_bus_t *bus, uint8_t kind, uint32_t address,
                         uint16_t waits, uint16_t published_n,
                         uint8_t is_write, uint8_t width, uint8_t cls,
                         uint16_t e_wait, uint16_t steal_wait)
{
    am_bus_trace_t *tr = bus->trace;
    am_bus_trace_record_t *rec;

    if (tr->count >= tr->capacity) {
        tr->dropped++;   /* counted, never silent - R0387 S-5 */
        return;
    }
    rec = &tr->records[tr->count];
    rec->cck = bus->timing->cck;
    rec->address = address;
    rec->waits = waits;
    rec->published_n = published_n;
    rec->kind = kind;
    rec->is_write = is_write;
    rec->width = width;
    rec->cls = cls;
    rec->e_wait = e_wait; /* R0408: an ESYNC cycle's full duration; 0 otherwise */
    /* R0410: the denials AGNUS caused, kept apart from `waits` so H-3's
     * observable survives the arrival of a second cause of waiting. */
    rec->steal_wait = steal_wait;
    tr->count++;
}

am_status_t am_bus_init(am_bus_t *bus, struct am_timing *timing,
                        struct am_chipset *chipset)
{
    if (bus == NULL || timing == NULL || chipset == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * The precondition check precedes the zeroing deliberately, exactly
     * as am_timing_init's own range check does: a rejected init must
     * leave the caller's struct genuinely untouched, not
     * zeroed-then-rejected.
     */
    if (!timing->initialized || !chipset->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    memset(bus, 0, sizeof(*bus));
    bus->timing = timing;
    bus->chipset = chipset;
#ifdef AM_EXT_DRIVES
    bus->drv_next = UINT64_MAX;   /* R0570 (ADR-0091 D4.7): no drive attached, nothing scheduled - zero is a real colour clock */
#endif
    bus->initialized = 1;
    return AM_OK;
}

am_status_t am_bus_reset(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * Bookkeeping only. `timing` and `chipset` are deliberately NOT
     * cleared: wiring is identity, not state (ADR-0015 Decision 8), and
     * a machine that lost its wiring on reset would have to be re-wired
     * by someone - which would put a second wiring site into the
     * codebase and break Decision 1's structural rule.
     */
    bus->cpu_word_cycles = 0u;
    bus->cycle_cck_debt = 0u;
    /*
     * R0353: the sample history goes with the bookkeeping. After a
     * reset no level has been presented yet, so the first level the
     * poll sees is always a genuine edge - which is the behaviour a
     * machine coming out of reset must have.
     */
    bus->prev_ipl = 0u;
    /*
     * R0407 (ADR-0023 Decision 4, re-attempt condition 9): and so does
     * the connector's own drive. am_machine_reset returns the model to
     * POWER-ON POSTURE, and a held external interrupt is not modelled
     * state that survives it - a test that wants a held line after a
     * reset drives the field again, deliberately. Note the asymmetry
     * with am_chipset_reset, which does NOT touch this field: the
     * chipset has no claim to the connector, and the RESET instruction
     * therefore leaves it alone while a machine reset clears it. Two
     * questions, two answers, both decided rather than inherited.
     *
     * am_bus_init needs no line of its own: it memsets the whole struct,
     * exactly as it does for prev_ipl.
     */
    bus->external_ipl = 0u;
    /* R0563 (ADR-0023 Amendment A2, D-A2.7): no request and no step-end stamp survive a machine reset, so the
     * first poll after it samples at its own CCK. */
    bus->cpu_req_cck = 0u;
    bus->cpu_req_end = 0u;
#ifdef AM_EXT_DRIVES
    bus->twosel = 0u;   /* R0570 (spec 7.2): reset by am_bus_reset. drv_next is recomputed by the units' reset; pbon_sel3 is kept */
#endif
    return AM_OK;
}

am_status_t am_bus_cpu_cycle(am_bus_t *bus, uint32_t address,
                             int is_write, am_bus_width_t width,
                             am_bus_access_class_t cls,
                             struct am_memory *storage)
{
    am_status_t status;
    uint16_t waits = 0u;
    uint16_t e_wait = 0u;
    uint16_t steal_wait = 0u;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (width != AM_BUS_WIDTH_BYTE && width != AM_BUS_WIDTH_WORD) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (cls != AM_BUS_ACCESS_ARBITRATED && cls != AM_BUS_ACCESS_UNCONDITIONED
            && cls != AM_BUS_ACCESS_ESYNC) {
        return AM_ERROR_INVALID_ARGUMENT; /* validated as width is - never
                                           * defaulted or clamped (ADR-0016 D3/C7).
                                           * R0408 taught it a THIRD value, not a
                                           * fall-through: the guard still rejects
                                           * everything outside the enumeration. */
    }
    /* R0396: that day arrived. `address` and `is_write` are consulted
     * by the trace hook below, exactly as this comment anticipated -
     * and no signature had to change to get them. */

    /* ALL validation is complete: from here on machine time may move,
     * and every path below either grants or reports a real failure. */

    /* (2) of the deferred-elapse model: the previous grant's own two
     * CCK are consumed before this access is tested against a slot. */
    status = settle_debt(bus, storage);
    if (status != AM_OK) {
        return status;
    }
    /*
     * R0563 (ADR-0023 Amendment A2, D-A2.2; ADR-0015 D10 amended in place): THE REQUEST CCK of this bus cycle -
     * the CCK at which it first asks for the bus, BEFORE any slot wait and for every access class. The poll
     * samples here for the last bus cycle of a step (Figure 5-11: IPL sampled in the last bus cycle), CC-41;
     * the wait states are ignored by decision (R-IPL-REQPOINT).
     */
    bus->cpu_req_cck = bus->timing->cck;

    /*
     * (3): the pending access is tested first against the CCK the
     * machine is ALREADY at - its start CCK, whose participants' state
     * is current by construction. Each denial costs exactly one CCK,
     * entered through the same (1)-(2) order.
     *
     * R0356 (ADR-0016 Decision 3): the eligibility test is what the
     * access class selects, and it is ALL it selects. An UNCONDITIONED
     * cycle - ROM, placeholder devices, unmapped space - never
     * contended for the chip bus on real hardware, so it proceeds
     * straight to its grant; the grant itself (the debt, the transfer
     * point, the cpu_word_cycles accounting) is identical for the two
     * ORIGINAL classes, per U5's double-charge argument in am_bus.h.
     * R0408 (ADR-0024, Sec 24.2 redefinition): ESYNC also skips the
     * eligibility loop but derives its own duration and settles it in
     * full before the transfer - the branch below.
     */
    if (cls == AM_BUS_ACCESS_ARBITRATED) {
        while (!cpu_slot_is_eligible(bus)) {
            /*
             * R0410 (ADR-0026 Decision 3) - WHY THIS COLOUR CLOCK WAS
             * DENIED, decided BEFORE it is consumed, so the reason
             * describes the clock actually refused.
             *
             * The two counters are disjoint by construction and mean
             * two different things: `waits` is a MIS-PHASE, which is
             * what hypothesis H-3 is a hypothesis about, and it has
             * been the only cause of waiting since R0352. `steal_wait`
             * is a slot parity said was the CPU's and Agnus took -
             * theft, which did not exist before this release. Merging
             * them would have destroyed the instrument R0396 built to
             * settle H-3, which is the same argument R0408 made when it
             * gave the E wait a sibling field rather than an overload.
             *
             * R0411 (ADR-0027 Consequences) WIDENS `steal_wait` BY
             * DEFINITION, not by format: it counts a CPU-eligible slot
             * taken by ANY Agnus DMA claimant - a bitplane cell or the
             * Copper. H-3's load-bearing discrimination survives whole
             * (theft versus mis-phase); per-thief attribution is
             * deferred and named in the ADR, and the record stays 24
             * bytes.
             *
             * R0410'S BOUNDED-DENIAL GUARANTEE IS RETIRED HERE, and the
             * comment that claimed it is replaced rather than kept
             * beside its correction, because AS A STATEMENT ABOUT THIS
             * LOOP it is simply false now. It read: the clamp puts the
             * fetch window's end at $DF (lores) or $DB (hires) at the
             * latest, so hpos
             * $00-$17's twelve even slots are CPU-eligible on every
             * line whatever a program writes into DDFSTRT/DDFSTOP -
             * therefore no register value can starve the 68000 for a
             * whole line. That is STILL TRUE OF THE BITPLANE ENGINE and
             * FALSE OF THE MACHINE: a back-to-back Copper MOVE run
             * claims every even slot with no gap at all (H, H+2, the
             * next FETCH1 at H+4), so no register value bounds this
             * loop any more.
             *
             * IT IS HISTORICALLY FAITHFUL, which is why it is adopted
             * rather than guarded against: F-CP8's "steals memory
             * cycles from ... the 680x0" is exactly this, and the
             * hardware hangs the same way. The Copper releases the bus
             * at a WAIT (F-CP3), which is what real lists do and what
             * test_copper.c's group 9 asserts as an exact count - total
             * starvation for a MOVE run's duration, progress the moment
             * the list waits. R0458 (ADR-0027 A1, CC-18'): this holds of
             * LEGAL MOVE runs only - a MOVE to a protected register now
             * halts the Copper off the bus, so a run through non-list
             * memory (Kickstart 1.3's copinit + $A0) stops at its first
             * such pair instead of starving the CPU.
             * The Sec 24.3 row records the residual and names a
             * diagnostic step budget as the option if debugging ever
             * needs one; a step budget would be a debug aid, never
             * semantics.
             */
            if (1) {            /* R0506: every denial is a slot another owner holds - `waits` (H-3's mis-phase) no longer occurs */
                steal_wait++;   /* the slot was the CPU's; Agnus took it -
                                 * a bitplane cell, the Copper (R0411) or
                                 * the blitter (R0426) */
                /*
                 * R0426 (ADR-0036 Decision 7) - THE BLS* MONITOR'S ONE
                 * INPUT, and the release's ONE ARROW that runs BUS ->
                 * CHIPSET outside am_chipset_tick.
                 *
                 * node012B's nasty-off rule watches "the 68000 ...
                 * unsatisfied for three consecutive memory cycles", and
                 * THIS BRANCH IS THE ONLY PLACE IN THE MODEL WHERE THAT
                 * FACT EXISTS: a pending ARBITRATED access, at a
                 * CPU-eligible slot, refused by a claimant. The chipset
                 * cannot reconstruct it from anything it records
                 * (Manifest Sec 14.2 - only the arbiter sees the
                 * refusal), which is why the pull model is inverted here
                 * and why ADR-0036 D7 argues the inversion rather than
                 * assuming it. It is bounded to ONE BIT, ONE SCALAR the
                 * chipset alone consumes and clears - and, since R0496,
                 * TWO call sites in this one loop; the bus reaches no
                 * blitter internals.
                 *
                 * R0426 left the `waits++` branch below untouched ("an
                 * odd-slot wait is the GRID, not a refusal"); R0496
                 * (ADR-0036 A2) reports it too, because node012B counts
                 * memory cycles - colour clocks - the 68000 spends
                 * unsatisfied, whatever kept it waiting. The monitor
                 * only ever acts while a blit runs, so an uncontended
                 * line's odd clocks still look like nothing at all.
                 */
                am_chipset_note_cpu_denied(bus->chipset);
            } else {
                waits++;        /* what H-3 is a hypothesis ABOUT */
                /*
                 * R0496 (ADR-0036 A2, D7-A2.1): the odd-slot wait is
                 * still the GRID for the instrument - `waits` keeps its
                 * meaning - but it is a memory cycle the 68000 spent
                 * unsatisfied, and node012B counts those. Same setter,
                 * same one bit, a second caller in the same loop.
                 */
                am_chipset_note_cpu_denied(bus->chipset);
            }
            AM_ENGINE_PROF_BEGIN(CCK, 1u) /* class 1: the grant loop inside an instruction */
            status = enter_one_cck(bus, storage);
            AM_ENGINE_PROF_END(CCK)
            if (status != AM_OK) {
                return status;
            }
        }
    }

    /*
     * Granted - and the count happens HERE, before any wait, for every
     * class. ADR-0015 Decision 6's posture is that a grant that
     * happened cannot be uncharged, so if a participant fails while the
     * E wait below is being paid, the cycle still counts against the
     * instruction's boundary charge. It is the only order that leaves
     * the failure path defined rather than accidental.
     */
    bus->cpu_word_cycles++;

    if (cls == AM_BUS_ACCESS_ESYNC) {
        /*
         * R0408 (ADR-0024 Decisions 2 and 4) - THE E-SYNCHRONIZED
         * CYCLE. The peripheral cycle completes at the next E-period
         * anchor, so its duration is one whole period plus whatever is
         * left of the period this cycle started inside.
         *
         * THE SPELLING IS LOAD-BEARING and is the ADR's own (Decision
         * 2 carries it exclusively). The apparently equivalent modular
         * form `(0 - phase) % 5` is WRONG under C's unsigned semantics
         * at FOUR of the five phases, and at any width this code could
         * use: 2^32 and 2^64 are both congruent to 1 (mod 5), so the
         * wrapped subtraction computes `(1 - phase) mod 5` - an
         * off-by-one in PHASE rather than one bad value at the extreme.
         * Written as below, the subtraction's operands are 5 and 0..4
         * so it never wraps at all: the inner result is 1..5, the outer
         * remainder 0..4, and the duration 5..9. `bus->timing->cck`
         * here is the CYCLE'S START CCK - the previous grant's debt is
         * already settled above, and an ESYNC cycle runs no eligibility
         * loop.
         */
        uint64_t duration = (uint64_t)AM_TIMING_E_PERIOD_CCK
            + ((AM_TIMING_E_PERIOD_CCK
                - (bus->timing->cck % AM_TIMING_E_PERIOD_CCK))
               % AM_TIMING_E_PERIOD_CCK);

        e_wait = (uint16_t)duration;
        /*
         * THE WHOLE DURATION IS ELAPSED BEFORE THIS RETURNS - not the
         * duration less a nominal cycle, and no 2-CCK residue is left
         * as debt. That is what puts the caller's transfer AT THE
         * ANCHOR, which is where the hardware's is: "the data is
         * latched as E goes low internally" (F-ES2), and Sec 10.11's
         * Note 2 puts E's fall on the same S6 edge Sec 4.1.1 puts the
         * latch on. It is the one thing revision 1 of ADR-0024 got
         * wrong, and the reason revision 1 failed its Gate.
         *
         * Reusing cycle_cck_debt + settle_debt rather than a private
         * loop is deliberate: a participant that fails mid-wait then
         * leaves the REMAINING wait outstanding instead of silently
         * forgiving it, exactly as it does for a nominal cycle's two
         * CCK. uint8_t is wide enough - the duration is 5..9.
         */
        bus->cycle_cck_debt = (uint8_t)duration;
        status = settle_debt(bus, storage);
        if (status != AM_OK) {
            return status;
        }
    } else {
        /*
         * The two original classes, unchanged: the caller performs its
         * own transfer immediately, at this CCK, and the cycle's two
         * colour clocks become debt, paid before anything can observe
         * the machine again.
         */
        bus->cycle_cck_debt = (uint8_t)AM_BUS_CYCLE_CCK;
    }
    /*
     * R0396, as R0408 leaves it: recorded at the instant the CALLER'S
     * TRANSFER HAPPENS, so `cck` keeps its documented meaning for all
     * three classes. For a nominal cycle that is the grant, before the
     * two CCK become debt; for an ESYNC cycle it is the anchor, after
     * the whole wait - which is why this sits below the branch rather
     * than above it. `cck - e_wait` recovers the cycle's start. One
     * predictable branch when tracing is off.
     */
    if (bus->trace != NULL) {
        trace_record(bus, (uint8_t)AM_BUS_TRACE_CYCLE, address, waits, 0u,
                     (uint8_t)(is_write ? 1 : 0), (uint8_t)width, (uint8_t)cls,
                     e_wait, steal_wait);
    }
    return AM_OK;
}

am_status_t am_bus_settle(am_bus_t *bus, struct am_memory *storage)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return settle_debt(bus, storage);
}

am_status_t am_bus_elapse(am_bus_t *bus, uint32_t cck,
                          struct am_memory *storage)
{
    am_status_t status;
    uint32_t i;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    for (i = 0u; i < cck; i++) {
        AM_ENGINE_PROF_BEGIN(CCK, 0u)     /* class 0: am_bus_elapse (stopped CPU, explicit elapse) */
        status = enter_one_cck(bus, storage);
        AM_ENGINE_PROF_END(CCK)
        if (status != AM_OK) {
            return status;
        }
    }
    return AM_OK;
}

am_status_t am_bus_trace_attach(am_bus_t *bus, am_bus_trace_t *trace,
                                am_bus_trace_record_t *storage,
                                uint32_t capacity)
{
    if (bus == NULL || trace == NULL || storage == NULL || capacity == 0u) {
        /* A trace with nowhere to write is refused, not accepted and
         * then silently dropping everything. */
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    trace->records = storage;
    trace->capacity = capacity;
    trace->count = 0u;
    trace->dropped = 0u;   /* an attach always starts a FRESH trace */
    bus->trace = trace;
    return AM_OK;
}

am_status_t am_bus_trace_detach(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    bus->trace = NULL;   /* the trace keeps whatever it recorded */
    return AM_OK;
}

/*
 * R0436 (ADR-0044 D2) - attach/detach the HAL display sink. The exact
 * shape of am_bus_trace_attach/detach above: the field is bus-private, so
 * the platform reaches it through these, not by assigning bus->display.
 * `sink` is borrowed - nothing is copied - and NULL is accepted, making
 * am_bus_display_attach(bus, NULL) identical to am_bus_display_detach.
 */
am_status_t am_bus_display_attach(am_bus_t *bus,
                                  const struct am_display_sink *sink)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    /* R0528 (ADR-0072 D4): never from inside a sink callback of a logged machine; the rows waiting in the
     * log belong to the CURRENT sink and are delivered to it before the sink changes (D3 (c)) */
    if (bus->pres != NULL && bus->pres->draining) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
#ifdef AM_CORES
    if (bus->den_cores) {   /* R0541 (ADR-0080 D8.4 site 5, F-C): every closed record replayed and its row in the log BEFORE the drain */
        am_status_t st = cores_drain(bus, AM_CORES_W_DRAIN_SINK, bus->den_serial - 1u);
        if (st != AM_OK) {
            return st;
        }
    }
    /* R0555 (ADR-0085 D4.6 (c)): every group, ignoring the hold, to the outgoing sink - each call releases the hold first */
    do { am_bus_pres_entry(bus); am_bus_present(bus); } while (bus_pres_held_work(bus));
#else
    am_bus_present(bus);
#endif
    bus->display = sink;
    return AM_OK;
}

am_status_t am_bus_display_detach(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    if (bus->pres != NULL && bus->pres->draining) {   /* R0528 (ADR-0072 D4), as the attach above */
        return AM_ERROR_INVALID_ARGUMENT;
    }
#ifdef AM_CORES
    if (bus->den_cores) {   /* R0541 (ADR-0080 D8.4 site 5), as the attach above */
        am_status_t st = cores_drain(bus, AM_CORES_W_DRAIN_SINK, bus->den_serial - 1u);
        if (st != AM_OK) {
            return st;
        }
    }
    do { am_bus_pres_entry(bus); am_bus_present(bus); } while (bus_pres_held_work(bus));   /* R0555 (ADR-0085 D4.6 (c)), as the attach above */
#else
    am_bus_present(bus);
#endif
    bus->display = NULL;
    return AM_OK;
}

/*
 * R0438 (ADR-0046 D2) - attach/detach the HAL audio sink. The exact shape
 * of am_bus_display_attach/detach above: the field is bus-private, so the
 * platform reaches it through these, not by assigning bus->audio. `sink`
 * is borrowed - nothing is copied - and NULL is accepted, making
 * am_bus_audio_attach(bus, NULL) identical to am_bus_audio_detach.
 */
/*
 * R0519 (ADR-0067 D3 (iii)): before the sink changes, Paula processes every
 * pending record and the open prefix and the bus delivers them to the
 * CURRENT sink - so the sink attached at a tap's clock is the one that
 * receives it, as in the Reference. Refused from inside on_sample (no sample
 * delivered twice or skipped); refused with the ring-overflow flag set.
 */
static am_status_t bus_audio_change(am_bus_t *bus, const struct am_audio_sink *sink)
{
    if (bus->paula_delivering || (bus->pres != NULL && bus->pres->draining)) {   /* R0528 (ADR-0072 D4): a logged machine's callbacks too */
        return AM_ERROR_INVALID_ARGUMENT;
    }
    am_bus_paula_sync(bus);
#ifdef AM_CORES
    if (bus->den_cores) {   /* R0555 (ADR-0085 D4.6 (c), D9.1): drain-sink on the audio sink's change too - every closed record replayed first */
        am_status_t st = cores_drain(bus, AM_CORES_W_DRAIN_SINK, bus->den_serial - 1u);
        if (st != AM_OK) {
            return st;
        }
    }
    /* R0528 (ADR-0072 D3 (c)): what waits in the log goes to the CURRENT sink first - before the flag test, which returns without changing
     * the sink. R0555 (ADR-0085 D4.6 (c)): every group, ignoring the hold, so ADR-0067 D3 (iii)'s "the current sink first" holds on cores */
    do { am_bus_pres_entry(bus); am_bus_present(bus); } while (bus_pres_held_work(bus));
#else
    am_bus_present(bus);   /* R0528 (ADR-0072 D3 (c)): what waits in the log goes to the CURRENT sink first - before the flag test, which returns without changing the sink */
#endif
    if (bus->paula != NULL && bus->paula->ring_overflow) {
        return AM_ERROR_CAPACITY;
    }
    bus->audio = sink;
    return AM_OK;
}

am_status_t am_bus_audio_attach(am_bus_t *bus,
                                const struct am_audio_sink *sink)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return bus_audio_change(bus, sink);
}

am_status_t am_bus_audio_detach(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return bus_audio_change(bus, NULL);
}

/*
 * R0462 (ADR-0061 D3.1) - wire the internal drive. am_bus.h states the
 * contract; two things about the mechanism are worth stating here.
 *
 * NULL IS REFUSED, unlike the two sinks above: a sink is a platform
 * option and NULL means "off", while a drive is WIRING (ADR-0015 D8) and
 * a machine does not lose its drive at runtime.
 *
 * THE TRACK LENGTH TRAVELS HERE, through the drive's own entry rather
 * than by assigning its field: the bus is wired to the clock, the drive
 * is ticked with the chipset - which carries no video standard - and
 * this is the one site that sees both. The two figures live in
 * am_drive.c and nowhere else, which is why a STANDARD crosses and not a
 * word count.
 */
am_status_t am_bus_drive_attach(am_bus_t *bus, struct am_drive *drive)
{
    am_status_t status;

    if (bus == NULL || drive == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    status = am_drive_set_video_standard(drive, bus->timing->standard);
    if (status != AM_OK) {
        return status;   /* the wire is NOT made: a drive with the wrong
                          * track length would drop a word per revolution */
    }
    bus->drive = drive;
#ifdef AM_EXT_DRIVES
    return bus_drv_recompute(bus);   /* R0570 (ADR-0091 D4.7): after an attach */
#else
    return AM_OK;
#endif
}

/*
 * R0462 (ADR-0061 D3.6) - the sense lines as a value.
 *
 * WITH NO DRIVE IT IS ADR-0055 D2's ratified $38 (PA5..PA2 = 1110), the
 * constant am_chipset_disk_sense composed itself until this release. That
 * is what makes every bench bus - and every one of the eighteen suites
 * that compose a chipset without a machine - behave exactly as before.
 */
#ifdef AM_EXT_DRIVES
/* R0570 (ADR-0091 D4.4; ADR-0055 Amendment A2; spec 5.2): the selects applied here, the AND of the selected attached drives */
uint8_t am_bus_drive_sense_bits(const am_bus_t *bus)
{
    uint8_t pins;
    uint8_t value = 0x3Cu;
    int attached = 0;
    unsigned u;

    if (bus == NULL || !bus->initialized) {
        return 0x38u;
    }
    pins = am_chipset_disk_drive_pins(bus->chipset);
    for (u = 0u; u < 4u; u++) {
        const am_drive_t *d = (u == 0u) ? bus->drive : bus->ext[u - 1u];

        if (d == NULL) {
            continue;
        }
        attached = 1;
        if ((pins & am_drive_select_bit(d)) == 0u) {
            value = (uint8_t)(value & am_drive_sense_bits(d));
        }
    }
    if (!attached) {
        return ((pins & 0x08u) == 0u) ? (uint8_t)0x38u : (uint8_t)0x3Cu;   /* the bench bus: ADR-0055 D2's two rows */
    }
    return value;
}
#else
uint8_t am_bus_drive_sense_bits(const am_bus_t *bus)
{
    if (bus == NULL || !bus->initialized || bus->drive == NULL) {
        return 0x38u;
    }
    return am_drive_sense_bits(bus->drive);
}
#endif

/*
 * R0467 (ADR-0061 Amendment A1) - RAISE THE DRIVE'S PIN EVENT.
 *
 * Its two callers are the two hook sites: am_memory.c's timed_byte_write
 * after a successful CIA-B PRB or DDRB write, and am_machine.c's RESET
 * clause after am_drive_dresb. The drive is reached THROUGH THE
 * COMPONENT THAT OWNS THE WIRE, exactly as am_bus_drive_sense_bits does
 * above: a direct am_memory.c -> am_drive.c call would put a device
 * dereference inside the memory unit and break D3.6's one-way arrow.
 *
 * AM_OK FOR A BUS WITH NO DRIVE, deliberately, in the sense-bits idiom:
 * a bus composed without a machine has no drive, and every suite that
 * predates R0462 writes CIA-B PRB through such a bus. An error there
 * would change behaviour in eighteen suites that have nothing to do with
 * this release. A drive that is present but refuses still propagates.
 */
#ifdef AM_EXT_DRIVES
/* R0570 (ADR-0091 D4.5, D4.7; spec 5.4, 6.2): every attached drive told, the first refusal returned, then the recompute;
 * a refusing recompute arms the next colour clock, so the match-time check refuses within one clock even from site A */
am_status_t am_bus_drive_pins_event(am_bus_t *bus)
{
    am_status_t first = AM_OK;
    am_status_t status;
    unsigned u;

    if (bus == NULL || !bus->initialized) {
        return AM_OK;               /* the bench posture, not an error */
    }
    for (u = 0u; u < 4u; u++) {
        am_drive_t *d = (u == 0u) ? bus->drive : bus->ext[u - 1u];

        if (d == NULL) {
            continue;
        }
        status = am_drive_pins_event(d, bus->chipset, bus->timing->cck);
        if (status != AM_OK && first == AM_OK) {
            first = status;
        }
    }
    status = bus_drv_recompute(bus);
    if (status != AM_OK) {
        bus->drv_next = bus->timing->cck + 1u;   /* site A's loud path (ADR-0091 D4.7, review B2-1) */
        if (first == AM_OK) {
            first = status;
        }
    }
    return first;
}

/* R0570 (ADR-0091 D4.7; spec 6.2): THE ONE RECOMPUTE of the merged word, and its refusal */
static am_status_t bus_drv_recompute(am_bus_t *bus)
{
    uint64_t now = bus->timing->cck;
    uint64_t earliest = UINT64_MAX;
    am_status_t status = AM_OK;
    unsigned u;

    for (u = 0u; u < 4u; u++) {
        const am_drive_t *d = (u == 0u) ? bus->drive : bus->ext[u - 1u];
        uint64_t next;

        if (d == NULL) {
            continue;
        }
        next = am_drive_next_boundary_cck(d);
        if (next < now) {
            status = AM_ERROR_NOT_INITIALIZED;   /* a boundary that can never be served again */
        }
        if (next < earliest) {
            earliest = next;
        }
    }
    bus->drv_next = earliest;
    return status;
}

am_status_t am_bus_drive_recompute(am_bus_t *bus)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return bus_drv_recompute(bus);
}

am_status_t am_bus_drive_attach_unit(am_bus_t *bus, unsigned unit, struct am_drive *drive)
{
    am_status_t status;

    if (bus == NULL || drive == NULL || unit < 1u || unit > 3u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    status = am_drive_set_video_standard(drive, bus->timing->standard);
    if (status != AM_OK) {
        return status;   /* the wire is NOT made, as am_bus_drive_attach */
    }
    bus->ext[unit - 1u] = drive;
    return bus_drv_recompute(bus);
}

/* R0570 (ADR-0091 D4.8): every attached drive takes the reset DF0 takes, DF0 first; then the recompute */
am_status_t am_bus_drive_units_reset(am_bus_t *bus)
{
    am_status_t status;
    unsigned u;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    for (u = 0u; u < 4u; u++) {
        am_drive_t *d = (u == 0u) ? bus->drive : bus->ext[u - 1u];

        if (d == NULL) {
            continue;
        }
        status = am_drive_reset(d);
        if (status != AM_OK) {
            return status;
        }
    }
    return bus_drv_recompute(bus);
}

am_status_t am_bus_drive_units_dresb(am_bus_t *bus, uint64_t now)
{
    am_status_t status;
    unsigned u;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    for (u = 0u; u < 4u; u++) {
        am_drive_t *d = (u == 0u) ? bus->drive : bus->ext[u - 1u];

        if (d == NULL) {
            continue;
        }
        status = am_drive_dresb(d, now);
        if (status != AM_OK) {
            return status;
        }
    }
    return bus_drv_recompute(bus);
}

/* R0570 (ADR-0091 D4.6, his D-PBON (b); spec 5.5b.3): R-XD-PBON's alarm, one test per CIA-B CRA write with PBON set */
void am_bus_drive_cra_pbon(am_bus_t *bus)
{
    if (bus == NULL || !bus->initialized || bus->ext[2] == NULL) {
        return;
    }
    if (bus->pbon_sel3 < UINT32_MAX) {
        bus->pbon_sel3++;
    }
}
#else
am_status_t am_bus_drive_pins_event(am_bus_t *bus)
{
    if (bus == NULL || !bus->initialized || bus->drive == NULL) {
        return AM_OK;               /* the bench posture, not an error */
    }
    return am_drive_pins_event(bus->drive, bus->chipset, bus->timing->cck);
}
#endif

/* R0565 (ADR-0040 Amendment A1 G1): the frame flop's write, memory -> bus -> clock. The contract is at the declaration. */
am_status_t am_bus_field_flop_write(am_bus_t *bus, int is_long)
{
    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    return am_timing_set_field_long(bus->timing, is_long);
}

am_status_t am_bus_trace_compare(const am_bus_trace_t *a,
                                 const am_bus_trace_t *b,
                                 am_bus_trace_divergence_t *out)
{
    uint32_t i;
    uint32_t shorter;

    if (a == NULL || b == NULL || out == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    out->diverged = 0;
    out->index = 0u;
    out->field = NULL;

    /*
     * A trace that DROPPED records is not compared as if it were
     * complete. Reporting "identical up to record N" about a trace that
     * silently stopped recording at N would be the exact failure R0387
     * found in the vector runner, and it is refused here by design.
     */
    if (a->dropped != 0u || b->dropped != 0u) {
        out->diverged = 1;
        out->index = (a->dropped != 0u) ? a->count : b->count;
        out->field = "trace incomplete: records were dropped";
        return AM_OK;
    }

    shorter = (a->count < b->count) ? a->count : b->count;
    for (i = 0u; i < shorter; i++) {
        const am_bus_trace_record_t *ra = &a->records[i];
        const am_bus_trace_record_t *rb = &b->records[i];
        const char *field = NULL;

        /* Named fields, in the order a reader would want them: what
         * kind of event, then where, then when, then how long it
         * waited. "Record 4013 differs" is not actionable; this is. */
        if (ra->kind != rb->kind)                     { field = "kind"; }
        else if (ra->address != rb->address)          { field = "address"; }
        else if (ra->is_write != rb->is_write)        { field = "direction"; }
        else if (ra->width != rb->width)              { field = "width"; }
        else if (ra->cls != rb->cls)                  { field = "access class"; }
        else if (ra->cck != rb->cck)                  { field = "cck"; }
        else if (ra->waits != rb->waits)              { field = "waits"; }
        else if (ra->e_wait != rb->e_wait)            { field = "E wait"; }
        else if (ra->steal_wait != rb->steal_wait)    { field = "steal wait"; }
        else if (ra->published_n != rb->published_n)  { field = "published n"; }

        if (field != NULL) {
            out->diverged = 1;
            out->index = i;
            out->field = field;
            return AM_OK;
        }
    }
    if (a->count != b->count) {
        out->diverged = 1;
        out->index = shorter;
        out->field = "length: one trace ran out while the other continued";
    }
    return AM_OK;
}

am_status_t am_bus_instruction_boundary(am_bus_t *bus, uint16_t published_n,
                                        struct am_memory *storage)
{
    am_status_t status;
    uint32_t documented_cck;
    uint32_t granted_cck;

    if (bus == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!bus->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* The last granted cycle finishes before the remainder is measured
     * against it. */
    status = am_bus_settle(bus, storage);
    if (status != AM_OK) {
        return status;
    }

    /*
     * ADR-0015 Decision 5(ii). The refusal is the whole point: n/2 on
     * an odd n would silently discard half a colour clock, and half a
     * colour clock of drift per instruction is exactly the kind of
     * invisible error this project exists to not have.
     */
    if ((published_n & 1u) != 0u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    documented_cck = (uint32_t)published_n / 2u;
    /*
     * THE NOMINAL GRANTED TIME - two CCK per granted word cycle - and
     * NOT the machine time those cycles actually consumed. Under R0356
     * the two coincided, so the distinction did not have to be drawn;
     * R0408 (ADR-0024 D4) makes an ESYNC cycle cost 5..9 CCK while this
     * quantity still counts it as 2, and that is deliberate rather than
     * an oversight. It is what keeps an instruction's DOCUMENTED total
     * charged in full with the E wait composing ON TOP of it, never
     * inside it - the same rule R0353's suites already assert for
     * arbitration denials, which this line has never counted either.
     */
    granted_cck = (uint32_t)bus->cpu_word_cycles * AM_BUS_CYCLE_CCK;

    if (documented_cck > granted_cck) {
        status = am_bus_elapse(bus, documented_cck - granted_cck, storage);
        if (status != AM_OK) {
            return status;
        }
    }
    /*
     * else: convention X-C6. The NOMINAL granted time already meets or
     * exceeds the published cost, so nothing further is charged and the
     * total stands at the time actually granted. Reachable only for a
     * Group-0-consumed execution with a deep effective address, whose
     * pre-fault cycles the sources do not document (hypothesis H-8);
     * the invariant 4*(r+w) <= n over every published cell is what
     * makes that the only reachable case.
     *
     * R0408 does NOT widen this branch, and the reason is the same
     * distinction the comment above draws: X-C6 tests the nominal
     * quantity, so an ESYNC cycle's extra 3..7 CCK cannot push an
     * instruction into it. Real time exceeding the documented total is
     * the ordinary case for a CIA access, not the X-C6 case - the wait
     * composes on top and the remainder is computed as if it had not
     * happened.
     */

    /*
     * R0396 - the boundary marker, recorded AFTER the remainder is
     * charged so its cck is the instruction's true end. Without these a
     * divergence report could say "the 4013th cycle differs" but not
     * which instruction contained it, and locating a divergence is the
     * entire point of a comparison mode.
     */
    if (bus->trace != NULL) {
        trace_record(bus, (uint8_t)AM_BUS_TRACE_BOUNDARY, 0u, 0u, published_n,
                     0u, 0u, 0u, 0u, 0u);
    }

    bus->cpu_word_cycles = 0u;
    return AM_OK;
}


/* ------------------------------------------------------------------------
 * R0518 (ADR-0066): the bus's duties towards Denise's process.
 * ------------------------------------------------------------------------ */

static void bus_den_closed_push(am_bus_t *bus, const am_den_record_t *rec)
{
    unsigned next = (bus->den_closed_tail + 1u) % bus->den_closed_cap;
    am_den_closed_t *c;
    if (next == bus->den_closed_head) {
        /* R0520 (ADR-0068 D1): a refused push fails the step at this clock
         * (the R-DN1 pattern) - the record's barrier would be lost; Denise
         * and Paula still process it (bus_den_hand_over) */
        bus->den_closed_overflow = 1u;
        bus->chipset->den_record_overflow = 1u;
        return;
    }
    c = &bus->den_closed[bus->den_closed_tail];
    c->serial = rec->serial; c->digest = rec->digest; c->reset_only = rec->reset_only;
    c->paula_digest = rec->pa_digest;   /* R0519 (ADR-0067 D4): finalised at the close */
    c->frame = rec->frame; c->vpos = rec->vpos;
    c->reset_at_226 = 0u;   /* R0521 (ADR-0069 D6): no longer computed here (am_bus.h) */
    bus->den_closed_tail = next;
}

/*
 * R0521 (ADR-0069 D6; ADR-0066 D3's predicate): does the record hold a
 * RESET_INSTR entry stamped at the line's last colour clock? Entries are in
 * append order, so the ones stamped at that clock are the last ones: the scan
 * goes back over them only. AM_BUS_LINE_LAST_HPOS is 226 because a PAL line is
 * 227 colour clocks, hpos 0..226 (ADR-0040: long and short frames differ in
 * line count, never in line length; the new machine refuses NTSC, ADR-0066
 * D1). Called for the record closed at the field wrap only.
 */
#define AM_BUS_LINE_LAST_HPOS 226u
static int bus_rec_reset_at_last_clock(const am_den_record_t *rec)
{
    unsigned i = rec->n;
    while (i > 0u && rec->e[i - 1u].hpos == AM_BUS_LINE_LAST_HPOS) {
        if (rec->e[i - 1u].kind == AM_DEN_KIND_RESET_INSTR) return 1;
        i--;
    }
    return 0;
}

static void bus_den_process(am_bus_t *bus, const am_den_record_t *rec)
{
    if (rec->reset_only) am_denise_process_reset_only(bus->denise, rec);
    else (void)am_denise_replay(bus->denise, rec);
    /* ADR-0066 A1.D4 (3): the one read of Denise's latched flag, at the hand-off; a full ring at the
     * replay is raised through the existing capacity channel (the R-DN1 pattern) */
#ifdef AM_CORES
    if (atomic_load_explicit(&bus->denise->ring_overflow, memory_order_acquire)) bus->chipset->den_record_overflow = 1u;   /* R0541: cell D */
#else
    if (bus->denise->ring_overflow) bus->chipset->den_record_overflow = 1u;
#endif
}

static void bus_den_open(am_bus_t *bus, uint8_t first_hpos)
{
    am_den_record_t *rec;
    unsigned next = (bus->den_open + 1u) % bus->den_n;
#ifdef AM_CORES
    /* R0541 (ADR-0080 D6.1-D6.3): THE FULL-QUEUE WAIT, FIRST - in the clock in which line N closed, after bus_den_close published record
     * N, before den_open advances, before this clock's am_chipset_tick and its hpos-0 delivery. The slot about to be reused holds serial
     * den_serial + 1 - N: wait until the worker has replayed it (it runs only when that does not already hold). On expiry the existing
     * capacity channel fails the clock (R-DN1) and the stall record names the wait; the tick that follows reads only the published
     * record's immutable `closed` flag (both appends refuse a closed record, N10) - deliberately not a second path. */
    if (bus->den_cores && bus->den_serial + 1u > (uint64_t)bus->den_n) {
        if (cores_spin(bus, AM_CORES_W_FQ, bus->den_serial + 1u - (uint64_t)bus->den_n) != AM_OK) {
            bus->chipset->den_record_overflow = 1u;
            bus->den_closed_overflow = 1u;
            return;
        }
    }
#endif
    if (bus->den_n_pending != 0u && next == bus->den_pending) {
        /* the deferred schedule's pool is full: never overwrite a record
         * Denise has not processed (ADR-0066 R-DN1) - the step fails */
        bus->chipset->den_record_overflow = 1u;
        bus->den_closed_overflow = 1u;
        return;
    }
    if (bus->paula != NULL && bus->paula->cursor.serial + bus->den_n <= bus->den_serial + 1u) {
        /* R0519 (ADR-0067 D3): the slot about to be reused holds serial
         * den_serial + 1 - den_n, which Paula has not finished (her cursor is
         * at or before it, after a ring overflow): never overwrite her
         * unprocessed entries - the step fails */
        bus->chipset->den_record_overflow = 1u;
        bus->den_closed_overflow = 1u;
        return;
    }
    bus->den_open = next;
    rec = &bus->den_recs[bus->den_open];
    bus->den_serial++;
    am_den_record_open(rec, bus->den_serial, bus->timing->frame, bus->timing->vpos, first_hpos);
    bus->chipset->den_rec = rec;
}

/* a closed record goes to Denise: at once on the host, queued when deferred.
 * R0519 (ADR-0067 D3 (i)): on the host Paula also processes it at once - every
 * entry not yet processed - and the bus delivers its samples at the next
 * delivery point (the hpos-0 hook; the end of am_machine_reset). */
static void bus_den_hand_over(am_bus_t *bus, am_den_record_t *rec)
{
    /* R0520 (ADR-0068 D1): the step's close counters, for the merge at the
     * step's end; the record is retained for the barriers only while a line
     * is attached (with no line, nothing is hashed) */
    if (!rec->reset_only) {
        if (bus->step_close_k == 0u) bus->step_close_first = rec->serial;
        bus->step_close_k++;
    }
    bus->step_close_any = 1u;
    if (bus->den_retain) bus_den_closed_push(bus, rec);
#ifdef AM_CORES
    if (bus->den_cores) {
        /* R0541 (ADR-0080 D8.2 gate 1, D4.3): Paula through on core 0 (the serial schedule's point, D8.1), THEN the release store of
         * pub - the record, closed (bus_rec_close ran: the digests exist only while a line is attached - R0562, ADR-0066 A2 - and `closed` carries the order), is the worker's to replay. No inline replay. */
        bus_pa_through(bus, rec->serial, 0);
#ifdef AM_CORES_CHECK
        /* R0541 (ADR-0080 D4.3, D13 mutant 14; the check build's shape refined at Gate 3): the record is published here, once, after its
         * close - pub has not reached it yet. The worker's own assert (am_cores.c, the slot holds that closed record) sees an early store
         * only when it wins the race against the close; this one sees it on every record (Gate 3: mutant 14 survived one run of 2) */
        if (!rec->closed || atomic_load_explicit(&bus->cores->P.pub, memory_order_acquire) >= rec->serial) {
            am_cores_check_fail("D4.3: a record published before its hand-over (pub already reached it, or it is not closed)");
        }
#endif
        atomic_store_explicit(&bus->cores->P.pub, rec->serial, memory_order_release);
        return;
    }
#endif
    if (!bus->den_defer) { bus_den_process(bus, rec); bus_pa_through(bus, rec->serial, 0); return; }
    if (bus->den_n_pending == 0u) bus->den_pending = bus->den_open;
    bus->den_n_pending++;
}

/* the record's close: Denise's digest and Paula's (ADR-0066 D6, ADR-0067 D4) - computed only while a line is attached.
 * R0562 (ADR-0066 Amendment A2, proposal A, RATIFIED by Francesco 2026-11-15, "R0562 A: ratifico"): the two digests are read in three places only (bus_den_closed_push, reached from
 * bus_den_hand_over only if bus->den_retain; line_barrier and the reset-digest drain, both from the popped copy), and den_retain is 1 only while a line is attached; with no line nothing reads
 * them, so the record is SEALED instead (am_den_record_seal: closed = 1, the digests left absent at 0). Nothing the machine computes changes. A record open at an attach closes with
 * den_retain = 1 and is digested; one closed before it is never pushed. */
static void bus_rec_close(am_bus_t *bus, am_den_record_t *rec)
{
    if (bus->den_retain) {
        am_den_record_close(rec);
        am_pa_record_close(rec);
    } else {
        am_den_record_seal(rec);
    }
}

static void bus_den_close(am_bus_t *bus)
{
    am_den_record_t *rec = &bus->den_recs[bus->den_open];
    bus_rec_close(bus, rec);
#ifdef AM_CORES
    /* R0541 (ADR-0080 D7.1): the end-of-field mark is the record's, stored at the line's close after the digests and before the hand-over,
     * on every schedule - bit 0 the expression the log evaluated at the append (the beam at (0,0)), bits 1-2 the new field's flops as
     * they stand after the wrap tick. Output, not state: outside the digest. R0555 (ADR-0085 D3): no wrap wait follows - the field end
     * reaches the sinks with its step-group (D4); wrap_pending and wrap_serial stay as members, unused (D2.9). */
    rec->eof = (bus->timing->vpos == 0u && bus->timing->hpos == 0u)
             ? (uint8_t)(1u | (bus->timing->lace ? 2u : 0u) | (bus->timing->lof ? 4u : 0u)) : 0u;
    if (rec->eof & 1u) {
        bus->step_wrapped = 1u;
    }
#endif
    bus_den_hand_over(bus, rec);   /* the host's schedule: replayed at the line's close */
}

am_status_t am_bus_den_start(am_bus_t *bus, struct am_denise *denise, struct am_den_record *recs, unsigned n_recs,
                             am_den_closed_t *closed, unsigned closed_cap)
{
    if (bus == NULL || denise == NULL || recs == NULL || n_recs < 2u || closed == NULL || closed_cap < 2u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    bus->denise = denise; bus->den_recs = recs; bus->den_n = n_recs;
    bus->den_pending = 0u; bus->den_n_pending = 0u; bus->den_defer = 0u;
    bus->den_closed = closed; bus->den_closed_cap = closed_cap; bus->den_closed_head = 0u; bus->den_closed_tail = 0u; bus->den_closed_overflow = 0u;
    bus->den_serial = 0u; bus->den_last_reset_key = 0u; bus->den_open = n_recs - 1u; bus->den_rows_delivered = 0u;
    bus_den_open(bus, 1u);    /* serial 1, at the timing's origin: its first executed clock is 1 */
    return AM_OK;
}

am_status_t am_bus_den_defer(am_bus_t *bus, struct am_den_record *pool, unsigned n_recs)
{
    am_den_record_t open_copy;
    if (bus != NULL && bus->pres != NULL) return AM_ERROR_INVALID_ARGUMENT;   /* R0528 (ADR-0072 D3, R-PRES-DEFER): a logged machine runs the host schedule only */
#ifdef AM_CORES
    if (bus != NULL && bus->cores != NULL) return AM_ERROR_INVALID_ARGUMENT;  /* R0541 (ADR-0080 D3.4): the two schedules are exclusive */
#endif
    if (bus == NULL || bus->denise == NULL || pool == NULL || n_recs < 2u) return AM_ERROR_INVALID_ARGUMENT;
    if (bus->den_n_pending != 0u) return AM_ERROR_INVALID_ARGUMENT;
    /* R0519 (ADR-0067 D3): Paula must have finished every closed record - only
     * the open one moves, with her entries in it */
    if (bus->paula != NULL && bus->paula->cursor.serial < bus->den_serial) return AM_ERROR_INVALID_ARGUMENT;
    open_copy = bus->den_recs[bus->den_open];      /* the open record moves into the pool, unchanged */
    bus->den_recs = pool; bus->den_n = n_recs; bus->den_open = 0u;
    pool[0] = open_copy;
    bus->chipset->den_rec = &pool[0];
    bus->den_defer = 1u;
    return AM_OK;
}

void am_bus_den_wait(am_bus_t *bus, uint64_t upto)
{
    if (bus == NULL || bus->denise == NULL) return;
#ifdef AM_CORES
    if (bus->den_cores) {   /* R0541 (ADR-0080 D8.3): the merge's wait for replayed_serial >= upto, no processing; a stall is in the record */
        (void)cores_spin(bus, AM_CORES_W_MERGE, upto);
        return;
    }
#endif
    while (bus->den_n_pending != 0u) {
        am_den_record_t *rec = &bus->den_recs[bus->den_pending];
        if (rec->serial > upto) break;
        /* R0519 (ADR-0067 D3, the deferred schedule): Paula processes, and the
         * bus delivers, this record's samples before Denise's row; with the
         * ring-overflow flag set no slot is freed (the next step or
         * am_machine_line returns the flag) */
        bus_pa_through(bus, rec->serial, 1);
        if (bus->paula != NULL && bus->paula->ring_overflow) break;
        bus_den_process(bus, rec);
        bus->den_pending = (bus->den_pending + 1u) % bus->den_n;
        bus->den_n_pending--;
        am_bus_deliver_rows(bus);
    }
}

static void bus_den_append_reset(am_bus_t *bus, uint8_t kind)
{
    am_den_record_t *rec = &bus->den_recs[bus->den_open];
    if (am_den_record_append(rec, (uint8_t)bus->timing->hpos, AM_DEN_PHASE_CPU, kind, 0u, 0u, NULL) != AM_OK) {
        bus->chipset->den_record_overflow = 1u;   /* never a dropped reset (R-DN1) */
    }
    bus->den_last_reset_key = AM_DEN_KEY(rec->serial, bus->timing->hpos, AM_DEN_PHASE_CPU);
}

/* R0519 (ADR-0067 D2 (b)): Paula's RESET entry, at the machine's two calls of
 * am_chipset_reset; a full list raises the overflow flag (never a drop) */
static void bus_pa_append_reset(am_bus_t *bus)
{
    if (bus->paula == NULL) return;
    if (am_pa_record_append(&bus->den_recs[bus->den_open], (uint8_t)AM_PA_KIND_RESET,
                            (uint8_t)bus->timing->hpos, NULL, NULL) != AM_OK) {
        bus->chipset->den_record_overflow = 1u;
    }
}

void am_bus_den_reset_instr(am_bus_t *bus)
{
    if (bus == NULL || bus->denise == NULL) return;
    bus_den_append_reset(bus, AM_DEN_KIND_RESET_INSTR);
    bus_pa_append_reset(bus);
}

void am_bus_den_machine_reset_begin(am_bus_t *bus)
{
    am_den_record_t *rec;
    if (bus == NULL || bus->denise == NULL) return;
    rec = &bus->den_recs[bus->den_open];
    /* stamped BEFORE the timing rewinds (ADR-0066 D1 (c)) */
    bus_den_append_reset(bus, AM_DEN_KIND_RESET_MACHINE);
    bus_pa_append_reset(bus);
    rec->reset_only = 1u;
    bus_rec_close(bus, rec);       /* Paula's digest too: the reset-closed close (ADR-0067 D4) */
    bus_den_hand_over(bus, rec);   /* Denise finishes what precedes it, then the reset alone;
                                    * Paula processes its TAPs, then the RESET */
#ifdef AM_CORES
    if (bus->den_cores) {   /* R0541 (ADR-0080 D8.4 site 3): wait for the reset-only record (its clear is the worker's, in order), deliver -
                             * Denise and her accumulators are cleared before the rest of machine_reset, as on the serial schedule;
                             * a stall is in the record (machine_reset returns it) */
        (void)cores_drain(bus, AM_CORES_W_DRAIN_RESET, rec->serial);
    }
#endif
}

void am_bus_den_machine_reset_end(am_bus_t *bus)
{
    if (bus == NULL || bus->denise == NULL) return;
#if defined(AM_CORES) && defined(AM_CORES_CHECK)
    /* R0541 (ADR-0080 D6.4): after the reset's drain the pool holds no unreplayed record, so this open cannot refuse (its full-queue
     * wait's target, den_serial + 1 - N, is below den_serial <= replayed_serial); the test build asserts the drain's postcondition */
    if (bus->den_cores && atomic_load_explicit(&bus->denise->replayed_serial, memory_order_acquire) < bus->den_serial) {
        am_cores_check_fail("D6.4: the reset's open with a closed record unreplayed (the reset's drain did not run)");
    }
#endif
    bus_den_open(bus, 1u);   /* (frame, vpos) after am_timing_reset; first executed clock 1 */
}

/* R0528 (ADR-0072 D5): the producer's room check, the ONE call of a sink inside enter_one_cck's reach
 * (E-PRES-FULL, named and expiring at Components on Cores). The ring being appended to (rows or samples) is full:
 * the consumer runs now - output-identical, a pure function of the ordered stream (X9) - and the drain is counted.
 * Returns 1 when there is room. Still full after the drain is unreachable through the machine API (D4 refuses a
 * callback's step, reset, attach and detach); it is reachable only from a callback that calls a bus function
 * directly (am_bus_paula_sync): then the machine's capacity flag is raised, the caller appends nothing, and
 * nothing is dropped silently. */
static int bus_pres_make_room(am_bus_t *bus, int rows)
{
    am_present_log_t *log = bus->pres;
    uint32_t used = rows ? log->row_w - log->row_r : log->smp_w - log->smp_r;
    uint32_t cap = rows ? AM_PRES_ROWS : AM_PRES_SAMPLES;
    if (used < cap) return 1;
    log->inline_drains++;
#ifdef AM_CORES
    log->inline_req = 1u;   /* R0555 (ADR-0085 D4.7): the drain's cores branch runs the inline drain - no wait, no deliver_rows */
    am_bus_present(bus);
    log->inline_req = 0u;
#else
    am_bus_present(bus);
#endif
    used = rows ? log->row_w - log->row_r : log->smp_w - log->smp_r;
    if (used < cap) return 1;
    bus->chipset->den_record_overflow = 1u;   /* the R-DN1 pattern: never a dropped entry */
    return 0;
}

/* R0528 (ADR-0072 D2): the row, copied into the log's next slot. `colour` is copied (the ring slot is Denise's again
 * at once); `code` and `sprites` are not carried (no sink reads them). The marker flag is HEAD's on_frame guard
 * evaluated here, at the append (am_bus.c's in-clock branch evaluates the same words at the call); only the marker
 * reads the timing's field flops - after the wrap tick, i.e. the NEW field's (D6). */
static void bus_pres_push_row(am_bus_t *bus, const am_display_line_t *line)
{
    am_present_log_t *log = bus->pres;
    am_pres_row_t *slot;
    uint32_t used;
    unsigned n;
    if (!bus_pres_make_room(bus, 1)) return;
    slot = &log->rows[log->row_w & (AM_PRES_ROWS - 1u)];
    n = line->units > 912u ? 912u : line->units;
    slot->serial = line->serial; slot->frame = line->frame; slot->vpos = line->vpos; slot->units = (uint16_t)n;
    slot->flags = 0u;
    slot->lace = 0u; slot->lof = 0u;
#ifdef AM_CORES
    {   /* R0541 (ADR-0080 D7.3): the log's marker is the ROW's mark, on every schedule under AM_CORES (the serial one included): the row
         * being appended is the ring's oldest undelivered (am_bus_deliver_rows peeked it), so am_denise_ring_mark reads its mark */
        int mk = am_denise_ring_mark(bus->denise);
        if ((mk & 1) && bus->display->on_frame != NULL) {
            slot->flags = (uint8_t)(slot->flags | AM_PRES_F_END_OF_FIELD);
            slot->lace = (uint8_t)((mk >> 1) & 1); slot->lof = (uint8_t)((mk >> 2) & 1);
        }
    }
#else
    if (bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL) {
        slot->flags = (uint8_t)(slot->flags | AM_PRES_F_END_OF_FIELD);
        slot->lace = bus->timing->lace; slot->lof = bus->timing->lof;
    }
#endif
    if (line->flags & 1u) slot->flags = (uint8_t)(slot->flags | AM_PRES_F_RESET_LINE);
    {   /* R0532 (ADR-0072 A1.D2): the periods to copy are [first, end); the row is appended in every case */
        unsigned first = 0u, end = n;
        if (log->win_pers != 0u) {                        /* a range is declared (A1.D1) */
            if (line->vpos < log->win_line0 ||
                (uint32_t)line->vpos >= (uint32_t)log->win_line0 + log->win_lines) {
                end = 0u;                                 /* outside the declared lines: header-only, no colour */
            } else {
                first = log->win_per0;
                if (end > first + log->win_pers) end = first + log->win_pers;
                if (first > end) first = end;             /* a short row: nothing to copy */
            }
        }
        memcpy(slot->colour + first, line->colour + first, (size_t)(end - first) * sizeof(uint16_t));
    }
    log->row_w++;
    used = log->row_w - log->row_r;
    if (used > log->row_peak) log->row_peak = used;
}

static void bus_pres_push_sample(am_bus_t *bus, int16_t left, int16_t right)
{
    am_present_log_t *log = bus->pres;
    uint32_t used;
    if (!bus_pres_make_room(bus, 0)) return;
    log->smp[log->smp_w & (AM_PRES_SAMPLES - 1u)].left = left;
    log->smp[log->smp_w & (AM_PRES_SAMPLES - 1u)].right = right;
    log->smp_w++;
    used = log->smp_w - log->smp_r;
    if (used > log->smp_peak) log->smp_peak = used;
}

/* ADR-0066 D3 and Amendment A1.D2 (c): peek, on_line, release, on_frame. The ring slot is LENT to
 * the sink for the duration of on_line and no longer, then released (ring_r moves) BEFORE on_frame,
 * the one sink callback ratified to reset the machine (ADR-0067 D3 (iv)): a nested reset finds the
 * ring exactly as the old pop left it at that point - the row consumed, the next not yet.
 * R0528 (ADR-0072 D2): with a presentation log attached the row is APPENDED to the log instead (bus_pres_push_row) and the slot is
 * released at once; on_line and on_frame are then called by the drain (am_bus_present) in the same order. The in-clock text below is
 * unchanged, and is the whole of a machine without a log. */
void am_bus_deliver_rows(am_bus_t *bus)
{
    am_display_line_t line;
    if (bus == NULL || bus->denise == NULL) return;
#ifdef AM_CORES
    /* R0555 (ADR-0085 D4.4 (i') as amended by A1.2): replayed_serial, acquired BEFORE the first peek - Denise makes a row visible before
     * she stores it (ADR-0080 mutant 13's order) - and stored into pulled AFTER the last row, when the call returns: pulled is always the
     * last COMPLETED pull's, every row of a serial <= pulled is in the log or delivered, also for an inline drain run inside this call */
    uint64_t pulling = atomic_load_explicit(&bus->denise->replayed_serial, memory_order_acquire);
#ifdef AM_CORES_CHECK
    if (bus->pres != NULL) {   /* R0555 (ADR-0085 D11, T-PFULL; mutant M12): a logged machine's delivery is never re-entered */
        if (bus_chk_rows_depth != 0u) am_cores_check_fail("D4.7: am_bus_deliver_rows re-entered (the inline drain may not pull)");
        bus_chk_rows_depth = 1u;
    }
#endif
#endif
    while (am_denise_ring_peek(bus->denise, &line)) {
        int deliver = (line.units != 0u && bus->display != NULL);   /* the Reference hook's guard: no row, no on_frame */
        bus->den_rows_delivered++;
        /* R0528 (ADR-0072 D2): a logged machine appends; the sinks run in the drain. The block is on one line, deliberately: the
         * in-clock release below is the first line of its form, the one R0526's mutants J31-J33 edit. */
        if (bus->pres != NULL) { if (deliver) bus_pres_push_row(bus, &line); am_denise_ring_release(bus->denise); continue; }
        if (deliver && bus->display->on_line != NULL) bus->display->on_line(bus->display->ctx, &line);
        am_denise_ring_release(bus->denise);   /* the slot is the sink's for the call only; released before on_frame */
        if (deliver && bus->timing->vpos == 0u && bus->timing->hpos == 0u && bus->display->on_frame != NULL) {
            bus->display->on_frame(bus->display->ctx);
        }
    }
#ifdef AM_CORES
    if (bus->pres != NULL) bus->pres->pulled = pulling;   /* ADR-0085 A1.2: the completed pull */
#ifdef AM_CORES_CHECK
    if (bus->pres != NULL) bus_chk_rows_depth = 0u;
#endif
#endif
}

/* R0528 (ADR-0072 D1): attach a caller-owned log. The synchronisation first - the one an audio-sink attach runs
 * (bus_audio_change) - so that nothing Paula produced earlier is delivered after the start; it runs with no log, so it
 * delivers in the clock. */
am_status_t am_bus_present_start(am_bus_t *bus, struct am_present_log *log)
{
    if (bus == NULL || log == NULL || !bus->initialized || bus->pres != NULL || bus->den_defer) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    am_bus_paula_sync(bus);
    memset(log, 0, sizeof *log);
    bus->pres = log;
    return AM_OK;
}

/* R0532 (ADR-0072 A1.D1): the driver-declared copy range; the only writer of the log's win_* words. */
am_status_t am_bus_present_window(am_bus_t *bus, unsigned first_line, unsigned lines,
                                  unsigned first_period, unsigned periods)
{
    am_present_log_t *log;
    if (bus == NULL || !bus->initialized || bus->pres == NULL) return AM_ERROR_INVALID_ARGUMENT;
    log = bus->pres;
#ifdef AM_CORES
    /* R0541 (ADR-0080 D8.4 site 8, C-B): refused once cores are attached (kept after the stop) - rows of the old window may sit in the
     * ring or in unreplayed records; no wait, no drain, no new caller of am_bus_present */
    if (log->draining || log->row_w != log->row_r || bus->cores != NULL) return AM_ERROR_INVALID_ARGUMENT;
#else
    if (log->draining || log->row_w != log->row_r) return AM_ERROR_INVALID_ARGUMENT;
#endif
    if (lines == 0u || periods == 0u || (uint64_t)first_line + lines > 65535u ||
        (uint64_t)first_period + periods > 912u) return AM_ERROR_INVALID_ARGUMENT;
    log->win_line0 = (uint16_t)first_line; log->win_lines = (uint16_t)lines;
    log->win_per0 = (uint16_t)first_period; log->win_pers = (uint16_t)periods;
    return AM_OK;
}

/* R0528 (ADR-0072 D3): THE DRAIN. All samples, then all rows, in log order; the read index moves AFTER the
 * callback returns, so inside a callback it names the item being delivered; a row's on_frame follows its on_line
 * when the row is the marker, with the marker's parity published in the log first. The slot is the log's, borrowed
 * for the call only (D4). A drain called while one runs returns at once. */
void am_bus_present(am_bus_t *bus)
{
    am_present_log_t *log;
    if (bus == NULL) return;
    log = bus->pres;
    if (log == NULL || log->draining) return;
#ifdef AM_CORES
    if (bus->cores != NULL && bus->cores->started) {
        /*
         * R0555 (ADR-0085 D4.2-D4.7, RATIFIED by Francesco 2026-11-09): THE DRAIN BEHIND DENISE, on a started cores machine in P and S
         * fields alike. A step-group (the push of am_bus_present_mark) is delivered once Denise has replayed its close: its samples up to
         * its mark, then its log rows of serial <= close, each on_frame right after its on_line - so each sink receives the serial
         * schedule's stream in its order, later. Step-end, reset and sink-change drains (D4.4): (i) held -> return; (i') one pull before
         * `draining`; (ii) the groups whose close <= bound, and after a group that delivered a field end the hold, one such group a driver
         * read (D4.5); (iii) no mark pending -> every remaining sample, no row. The inline drain (inline_req, D4.7): no hold, no pull - the
         * groups whose close <= bound, then the oldest remaining group's samples (smp_w for the unmarked current step) and every log row
         * (the prefix property: every log row belongs to that group). Every sample comparison is wrap-safe (D4.4).
         */
        uint64_t bound;
        int inl = log->inline_req;
        if (!inl) {
            if (log->hold_at == log->entry_epoch) return;                          /* (i) */
            am_bus_deliver_rows(bus);                                              /* (i') */
        }
        bound = log->pulled;
        if (log->row_w != log->row_r) {
            uint64_t s = log->rows[(log->row_w - 1u) & (AM_PRES_ROWS - 1u)].serial;
            if (s > bound) bound = s;
        }
        log->draining = 1u;
        for (;;) {
            uint32_t smp_to; uint64_t row_to; int grp = 0, eof = 0;
            if (log->mk_r != log->mk_w) {
                const am_pres_mark_t *mk = &log->marks[log->mk_r & (AM_PRES_MARKS - 1u)];
                smp_to = mk->smp;
                if (mk->close <= bound) { grp = 1; row_to = mk->close; }            /* (ii): a group with every row in the log */
                else if (inl) row_to = UINT64_MAX;                                 /* D4.7: the oldest remaining group, then every log row */
                else break;                                                        /* (ii): stop */
            } else {
                smp_to = log->smp_w;                                               /* (iii); D4.7: the unmarked current step */
                row_to = inl ? UINT64_MAX : 0u;                                    /* (iii): no row */
            }
            while ((int32_t)(smp_to - log->smp_r) > 0) {
                const am_pres_sample_t *s = &log->smp[log->smp_r & (AM_PRES_SAMPLES - 1u)];
                if (bus->audio != NULL && bus->audio->on_sample != NULL) bus->audio->on_sample(bus->audio->ctx, s->left, s->right);
                log->smp_r++;
            }
            while (log->row_r != log->row_w && log->rows[log->row_r & (AM_PRES_ROWS - 1u)].serial <= row_to) {
                const am_pres_row_t *slot = &log->rows[log->row_r & (AM_PRES_ROWS - 1u)];
                am_display_line_t line;
                line.colour = slot->colour; line.code = NULL; line.sprites = NULL;
                line.units = slot->units; line.vpos = slot->vpos; line.frame = slot->frame; line.serial = slot->serial;
                line.flags = (uint8_t)((slot->flags >> 1) & 1u);
                if (bus->display != NULL && bus->display->on_line != NULL) bus->display->on_line(bus->display->ctx, &line);
                if ((slot->flags & AM_PRES_F_END_OF_FIELD) != 0u && bus->display != NULL && bus->display->on_frame != NULL) {
                    log->field_lace = slot->lace; log->field_lof = slot->lof;
                    bus->display->on_frame(bus->display->ctx);
                    eof = 1;
                }
                log->row_r++;
            }
            if (!grp) break;
            log->mk_r++;
            if (eof && !inl) { log->hold_at = log->entry_epoch; break; }           /* D4.5: one field-end group a driver read */
        }
        log->draining = 0u;
        return;
    }
#endif
    log->draining = 1u;
    while (log->smp_r != log->smp_w) {
        const am_pres_sample_t *s = &log->smp[log->smp_r & (AM_PRES_SAMPLES - 1u)];
        if (bus->audio != NULL && bus->audio->on_sample != NULL) bus->audio->on_sample(bus->audio->ctx, s->left, s->right);
        log->smp_r++;
    }
    while (log->row_r != log->row_w) {
        const am_pres_row_t *slot = &log->rows[log->row_r & (AM_PRES_ROWS - 1u)];
        am_display_line_t line;
        line.colour = slot->colour; line.code = NULL; line.sprites = NULL;
        line.units = slot->units; line.vpos = slot->vpos; line.frame = slot->frame; line.serial = slot->serial;
        line.flags = (uint8_t)((slot->flags >> 1) & 1u);
        if (bus->display != NULL && bus->display->on_line != NULL) bus->display->on_line(bus->display->ctx, &line);
        if ((slot->flags & AM_PRES_F_END_OF_FIELD) != 0u && bus->display != NULL && bus->display->on_frame != NULL) {
            log->field_lace = slot->lace; log->field_lof = slot->lof;
            bus->display->on_frame(bus->display->ctx);
        }
        log->row_r++;
    }
    log->draining = 0u;
}

#ifdef AM_CORES
/* R0555 (ADR-0085 D4.8): the mark ring holds every pending mark on the acceptance set */
_Static_assert(AM_PRES_MARKS >= 4u * AM_DEN_POOL + 7u, "ADR-0085 D4.8: AM_PRES_MARKS must be at least 4 P + 7 = 1,031");

/* R0555 (ADR-0085 D4.3): THE PUSH, the producer's - the step's last close (den_serial - 1) and the samples logged so far. Nothing when no
 * mark waits and no line closed since the last mark (the drain's (iii) delivers those samples); a samples-only group extends the
 * samples-only mark before it (coalescing); a full ring raises the capacity flag and appends nothing. It never calls the drain. */
void am_bus_present_mark(am_bus_t *bus)
{
    am_present_log_t *log;
    uint64_t close;
    if (bus == NULL || bus->pres == NULL || bus->cores == NULL || !bus->cores->started) return;
    log = bus->pres;
    close = bus->den_serial - 1u;
    if (log->mk_r == log->mk_w && close == log->mk_last) return;                      /* D4.4 (iii) delivers them */
    if (log->mk_r != log->mk_w && close == log->mk_last && log->mk_so) {
        log->marks[(log->mk_w - 1u) & (AM_PRES_MARKS - 1u)].smp = log->smp_w;          /* coalesced */
        return;
    }
    if (log->mk_w - log->mk_r >= AM_PRES_MARKS) {
        bus->chipset->den_record_overflow = 1u;                                         /* the R-DN1 pattern: never a dropped mark */
        return;
    }
    log->marks[log->mk_w & (AM_PRES_MARKS - 1u)].close = close;
    log->marks[log->mk_w & (AM_PRES_MARKS - 1u)].smp = log->smp_w;
    log->marks[log->mk_w & (AM_PRES_MARKS - 1u)].pad = 0u;
    log->mk_so = (uint8_t)(close == log->mk_last);
    log->mk_last = close;
    log->mk_w++;
}

/* R0555 (ADR-0085 D4.5): entry_epoch's one writer - a driver read has begun; the hold (hold_at == entry_epoch) is released */
void am_bus_pres_entry(am_bus_t *bus)
{
    if (bus != NULL && bus->pres != NULL) bus->pres->entry_epoch++;
}

static int bus_pres_held_work(const am_bus_t *bus)
{
    const am_present_log_t *log = bus->pres;
    if (log == NULL || bus->cores == NULL || !bus->cores->started) return 0;
    return log->mk_r != log->mk_w || log->smp_r != log->smp_w;
}
#endif

/* R0555 (ADR-0085 D2.2-D2.6, RATIFIED by Francesco 2026-11-09; his "(b)"): COLLISION BITS ENTER CLXDAT AT THE READ - the merge's one call
 * site, the body of R0520's machine_merge moved into the bus with the bound computed here. bound = den_serial - 2: at the read the last
 * published record is den_serial - 1, so Denise has replayed bound or bound + 1, and the take (`due` always, `last` only if its serial
 * <= bound) returns the same set on every schedule (ADR-0066 D4's argument, D2.3). On cores the wait is `merge` (P1: bound < pub) and the
 * take is under core 0's lock (P2: no wait inside the section); on the deferred schedule am_bus_den_wait replays up to bound (its delivery
 * runs inside the read, D2.8); on the serial schedule Denise is at den_serial - 1 already. A stall raises den_record_overflow and merges
 * nothing; the step returns AM_ERROR_WORKER_STALLED before the capacity status (D2.6). */
void am_bus_clx_read_sync(am_bus_t *bus)
{
    am_den_key_t keys[16];
    unsigned b;
    uint64_t bound;
    uint16_t pre, mask = 0u;

    if (bus == NULL || bus->denise == NULL || bus->chipset == NULL || bus->den_serial < 3u) return;   /* no line <= 0 exists */
    bound = bus->den_serial - 2u;
    am_bus_den_wait(bus, bound);
#ifdef AM_CORES
    if (bus->den_cores) {
        if (bus->stall.name != 0u || am_bus_cores_lock0(bus) != AM_OK) {
            bus->chipset->den_record_overflow = 1u;
            return;
        }
        pre = am_denise_take_merge_locked(bus->denise, bound, keys);
        am_lock_drop(&bus->denise->lock);
    } else {
        pre = am_denise_take_merge(bus->denise, bound, keys);
    }
#else
    pre = am_denise_take_merge(bus->denise, bound, keys);
#endif
    for (b = 0u; b < 16u; b++) {
        if ((pre & (1u << b)) && keys[b] > bus->den_last_reset_key) mask = (uint16_t)(mask | (1u << b));
    }
    bus->chipset->clxdat = (uint16_t)(bus->chipset->clxdat | mask);
    bus->chipset->clx_merged = (uint16_t)(bus->chipset->clx_merged | mask);
}

int am_bus_den_closed_pop(am_bus_t *bus, am_den_closed_t *out)
{
    if (bus == NULL || out == NULL || bus->den_closed_head == bus->den_closed_tail) return 0;
    *out = bus->den_closed[bus->den_closed_head];
    bus->den_closed_head = (bus->den_closed_head + 1u) % bus->den_closed_cap;
    return 1;
}

unsigned am_bus_den_closed_count(const am_bus_t *bus)
{
    if (bus == NULL) return 0u;
    return (bus->den_closed_tail + bus->den_closed_cap - bus->den_closed_head) % bus->den_closed_cap;
}


#ifdef AM_CORES
/* ------------------------------------------------------------------------
 * R0541 (ADR-0080, RATIFIED by Francesco 2026-10-11, "A-Q2: (a); A-Q1: sì a tutti i gruppi."): the cores schedule's core-0 side.
 * ------------------------------------------------------------------------ */

#ifdef AM_CORES_CHECK
/* D9: P1 (awaited <= pub; the lock wait has no target) and P2 (this thread holds no lock inside a wait), at each entry and poll */
static void cores_check(const am_bus_t *bus, uint8_t name, uint64_t awaited)
{
    if (name != AM_CORES_W_LOCK && awaited > atomic_load_explicit(&bus->cores->P.pub, memory_order_relaxed)) {
        am_cores_check_fail("P1: a core-0 wait awaits a serial that is not published");
    }
    if (am_cores_chk_locked != 0u) {
        am_cores_check_fail("P2: a core-0 wait while this thread holds the collision lock");
    }
}
#endif

/* D10.4: the stall record, filled by core 0 when a wait's deadline expires */
static void cores_stall(am_bus_t *bus, uint8_t name, uint64_t awaited, uint64_t elapsed)
{
    am_cores_stall_t *s = &bus->stall;
    uint32_t lw = atomic_load_explicit(&bus->denise->lock, memory_order_relaxed);
    s->name = name; s->awaited = awaited;
    s->replayed = atomic_load_explicit(&bus->denise->replayed_serial, memory_order_acquire);
    s->pub = atomic_load_explicit(&bus->cores->P.pub, memory_order_relaxed);
    s->bus_serial = bus->den_serial;
    s->paula_serial = bus->paula != NULL ? bus->paula->cursor.serial : 0u;
    s->pending = (uint32_t)(s->pub > s->replayed ? s->pub - s->replayed : 0u);
    s->elapsed = elapsed; s->lock = lw; s->holder = lw;
}

/* D6.1, D9, D10.1-D10.2: THE SPIN PRIMITIVE of every core-0 wait on the worker - a spin on an acquire load (never WFE on core 0,
 * D12.2), the clock hook read at entry (when it has to wait) and every 64 spins, and a PER-PROGRESS deadline: it expires only after
 * delta (lock: delta_lock) ticks with no change of replayed_serial (lock: of the lock word or replayed_serial), never per step
 * (mutant 8). The lock wait (name lock) spins on core 0's try-acquire of the collision lock instead. Callers: exactly the eight waits
 * of D9 (tests/check_cores_structure.sh CS6); none is reachable from enter_one_cck but the full-queue wait. */
static am_status_t cores_spin(am_bus_t *bus, uint8_t name, uint64_t awaited)
{
    const am_cores_clock_t *k = &bus->cores->clock;
    struct am_denise *den = bus->denise;
    uint64_t r, cur, last, t0 = 0u, tl = 0u, spins = 0u, t;
    uint32_t seen = 0u;
    int lockw = (name == AM_CORES_W_LOCK);

    bus->wait_n[name]++;
    if (name == AM_CORES_W_WRAP) bus->ww++;
#ifdef AM_CORES_CHECK
    cores_check(bus, name, awaited);
    am_cores_chk_waits++;
#endif
    r = atomic_load_explicit(&den->replayed_serial, memory_order_acquire);
    if (lockw ? am_lock_try(&den->lock, 1u, &seen) : r >= awaited) {
#ifdef AM_CORES_CHECK
        am_cores_chk_waits--;
#endif
        return AM_OK;
    }
    bus->wait_spun[name]++;
    bus->wait_active = name;
    if (name == AM_CORES_W_FQ) bus->fqw++; else if (name == AM_CORES_W_MERGE) bus->mw++;
    if (k->now != NULL) t0 = tl = k->now(k->ctx);
    last = lockw ? (((uint64_t)seen << 56) ^ r) : r;
    for (;;) {
        r = atomic_load_explicit(&den->replayed_serial, memory_order_acquire);
        if (lockw) {
            if (am_lock_try(&den->lock, 1u, &seen)) break;
            cur = ((uint64_t)seen << 56) ^ r;
        } else {
            if (r >= awaited) break;
            cur = r;
        }
        if ((++spins & 63u) == 0u) {
#ifdef AM_CORES_CHECK
            if (!lockw) cores_check(bus, name, awaited);
#endif
            if (k->now != NULL) {
                uint64_t d = lockw ? k->delta_lock : k->delta;
                t = k->now(k->ctx);
                if (cur != last) { last = cur; tl = t; }
                else if (d != 0u && t - tl >= d) {
                    cores_stall(bus, name, awaited, t - t0);
                    bus->spins += spins; bus->wait_active = 0u;
#ifdef AM_CORES_CHECK
                    am_cores_chk_waits--;
#endif
                    return AM_ERROR_WORKER_STALLED;
                }
            }
        }
    }
    bus->wait_active = 0u;   /* the wait is over: the closing read of the hook below is accounting, not a poll */
    t = k->now != NULL ? k->now(k->ctx) - t0 : 0u;
    if (name == AM_CORES_W_FQ) bus->fqw_t += t; else if (name == AM_CORES_W_MERGE) bus->mw_t += t; else if (name == AM_CORES_W_WRAP) bus->ww_t += t;
    if (t > bus->wait_max) bus->wait_max = t;
    bus->spins += spins;
#ifdef AM_CORES_CHECK
    am_cores_chk_waits--;
#endif
    return AM_OK;
}

/* D8.4: a drain - every closed record through `through` replayed, then its rows delivered to the log */
static am_status_t cores_drain(am_bus_t *bus, uint8_t name, uint64_t through)
{
    am_status_t st = cores_spin(bus, name, through);
    if (st == AM_OK) am_bus_deliver_rows(bus);
    return st;
}

am_status_t am_bus_cores_start(am_bus_t *bus, struct am_cores *cores, const am_cores_clock_t *clock)
{
    uint64_t rs;
    if (bus == NULL || cores == NULL || !bus->initialized || bus->denise == NULL || bus->den_n != AM_DEN_DEPTH || bus->pres == NULL ||
        bus->den_defer || bus->cores != NULL || bus->den_cores || bus->den_n_pending != 0u) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    rs = atomic_load_explicit(&bus->denise->replayed_serial, memory_order_relaxed);
    if (rs + 1u != bus->den_serial) return AM_ERROR_INVALID_ARGUMENT;   /* every closed record replayed (the serial schedule's invariant) */
    if (bus->pres->row_r != bus->pres->row_w) return AM_ERROR_INVALID_ARGUMENT;   /* R0555 (ADR-0085 D4.2, Amends row 24): no mark covers rows left in the log */
    cores->den = bus->denise; cores->pool = bus->den_recs; cores->pool_n = bus->den_n;
    if (clock != NULL) cores->clock = *clock; else memset(&cores->clock, 0, sizeof cores->clock);
    memset(&bus->stall, 0, sizeof bus->stall);
    bus->wrap_pending = 0u; bus->wrap_serial = 0u; bus->step_wrapped = 0u;
    bus->fqw = 0u; bus->ww = 0u; bus->mw = 0u; bus->fqw_t = 0u; bus->ww_t = 0u; bus->mw_t = 0u; bus->spins = 0u; bus->wait_max = 0u;
    memset(bus->wait_n, 0, sizeof bus->wait_n); memset(bus->wait_spun, 0, sizeof bus->wait_spun); bus->wait_active = 0u;
    cores->started = 1u;
    bus->cores = cores;
    bus->den_cores = 1u;
    atomic_store_explicit(&cores->P.pub, rs, memory_order_release);   /* publishes den, pool, pool_n with it (D4.2) */
    return AM_OK;
}

am_status_t am_bus_cores_lock0(am_bus_t *bus)
{
    return cores_spin(bus, AM_CORES_W_LOCK, 0u);
}

am_status_t am_bus_cores_step_end(am_bus_t *bus)
{
    if (bus->stall.name != 0u) return AM_ERROR_WORKER_STALLED;
    /* R0555 (ADR-0085 D3.1, amending ADR-0080 D7.4): no wait at a wrap - the field end reaches the sinks with its step-group, once
     * Denise has replayed it (D4); ww and wws read 0 by construction (D3.3) */
    /* D4.7: Denise's latch, read once a step after the waits (acquire); a set latch fails the step through the capacity channel */
    if (atomic_load_explicit(&bus->denise->ring_overflow, memory_order_acquire)) {
        bus->chipset->den_record_overflow = 1u;
        return AM_ERROR_CAPACITY;
    }
    return AM_OK;
}

am_status_t am_bus_cores_quiesce(am_bus_t *bus)
{
    return cores_spin(bus, AM_CORES_W_QUIESCE, atomic_load_explicit(&bus->cores->P.pub, memory_order_relaxed));
}

#ifdef AM_CORES_SWITCH
am_status_t am_bus_cores_drain_switch(am_bus_t *bus)
{
    return cores_drain(bus, AM_CORES_W_DRAIN_SWITCH, bus->den_serial - 1u);
}
#endif
#endif /* AM_CORES */

/* ------------------------------------------------------------------------
 * R0519 (ADR-0067): the bus's duties towards Paula's output process.
 * ------------------------------------------------------------------------ */

am_status_t am_bus_paula_start(am_bus_t *bus, struct am_paula *paula)
{
    if (bus == NULL || paula == NULL || bus->denise == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;   /* Paula's entries ride in Denise's records */
    }
    if (!paula->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    bus->paula = paula;
    bus->paula_ring_r = 0u;
    bus->paula_delivering = 0u;
    return AM_OK;
}

/* the record of a serial, if still resident in the pool (the slot guard in
 * bus_den_open keeps every record Paula has not finished resident) */
static am_den_record_t *bus_rec_of_serial(am_bus_t *bus, uint64_t serial)
{
    uint64_t back;
    am_den_record_t *rec;

    if (serial > bus->den_serial) return NULL;
    back = bus->den_serial - serial;
    if (back >= (uint64_t)bus->den_n) return NULL;
    rec = &bus->den_recs[(bus->den_open + bus->den_n - (unsigned)back) % bus->den_n];
    return rec->serial == serial ? rec : NULL;
}

/*
 * Paula processes from her cursor through record `last`: closed records whole,
 * the open record's entries so far. With `deliver`, the bus delivers each
 * record's samples before Paula processes the next (ADR-0067 D3's
 * alternation, which bounds the ring's fill at one record's four TAPs);
 * without it (a close), delivery waits for the next delivery point.
 */
static void bus_pa_through(am_bus_t *bus, uint64_t last, int deliver)
{
    am_paula_t *p = bus->paula;

    if (p == NULL || bus->denise == NULL) return;
    while (p->cursor.serial <= last) {
        uint64_t s = p->cursor.serial;
        am_den_record_t *rec = bus_rec_of_serial(bus, s);
        am_status_t st;

        if (rec == NULL) {
            /* structurally unreachable (bus_den_open's guard): a record Paula
             * has not finished is gone - fail the next clock, never silently */
            bus->chipset->den_record_overflow = 1u;
            return;
        }
        st = am_paula_process(p, rec, rec->pa_n, am_paula_ring_free(p, bus->paula_ring_r));
        if (deliver) am_bus_deliver_samples(bus);
        if (st != AM_OK || p->cursor.serial == s) return;   /* the ring is full, or the open prefix is done */
    }
}

void am_bus_paula_sync(am_bus_t *bus)
{
    if (bus == NULL || bus->paula == NULL || bus->denise == NULL) return;
    bus_pa_through(bus, bus->den_serial, 1);
    am_bus_deliver_samples(bus);   /* anything a close produced and no delivery point took yet */
}

void am_bus_deliver_samples(am_bus_t *bus)
{
    am_pa_sample_t s;
    uint8_t was;

    if (bus == NULL || bus->paula == NULL) return;
    was = bus->paula_delivering;
    bus->paula_delivering = 1u;
    while (am_paula_sample_at(bus->paula, bus->paula_ring_r, &s)) {
        bus->paula_ring_r++;        /* taken before the call: no sample twice, whatever on_sample does */
        if (bus->audio != NULL && bus->audio->on_sample != NULL) {
            if (bus->pres != NULL) bus_pres_push_sample(bus, s.left, s.right);   /* R0528 (ADR-0072 D2): the drain calls the sink */
            else bus->audio->on_sample(bus->audio->ctx, s.left, s.right);
        }
    }
    bus->paula_delivering = was;
}
