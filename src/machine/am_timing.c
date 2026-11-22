#include "aminds/am_timing.h"
#include <stddef.h>
#include <string.h>

/*
 * HYPOTHESIS H-1 - THE PHASE OF THE NTSC LINE ALTERNATION. This block
 * is where the convention is STATED, and since R0431 (ADR-0040 D1) it
 * is the only place that states it: the flop that carries it is
 * declared in am_timing.h, reset in am_timing_reset, toggled in
 * am_timing_tick and consulted in current_line_length below, and each
 * of those three other sites points HERE rather than re-arguing it.
 * (Until R0431 this function was the convention's single HOME as well
 * as its single statement, because the phase was computed from vpos
 * where it was used; the mechanism moved, the statement did not.)
 *
 * The Amiga Hardware Reference Manual states the NTSC alternation but
 * not its phase: "Every other line is a long line (228 color clocks,
 * 0-$E3), with the others being 227 color clocks long. In PAL, they are
 * all 227 long." Which of the two an NTSC field starts with is not
 * stated in the primary source. R0325 adopts, as a documented
 * convention rather than as a fact (Manifest Sec 6.4, No Fabricated
 * Knowledge), the phase "line 0 is short" - which R0431 carries over
 * unchanged as the LINE FLOP'S RESET VALUE (convention C-IL4).
 *
 * WHAT R0431 CHANGED IS THE CARRIER, NOT THE PHASE, and the reason is
 * finding F-IL3. R0325 expressed the phase as a test of vpos's parity;
 * node004D's four-field pattern - "short field ending on short line /
 * long field ending on long line / short field ending on long line /
 * long field ending on short line" - is reproducible only by a flop
 * that RUNS FREE ACROSS THE FIELD BOUNDARY, because a parity test makes
 * a 262-line field always end long and a 263-line field always end
 * short, so two of the four entries could never occur. Under LACE = 0
 * the two are INDISTINGUISHABLE (262 is even, so a flop toggled once
 * per line returns to its reset value at every field boundary), which
 * is exactly why the milestone's own beam-counter work cannot discharge
 * H-1's phase and the hypothesis stays open.
 *
 * Nothing display-visible depends on the phase: the same manual says
 * "The display sees all these lines as 227 1/2 color clocks long", and
 * the short field's total is independent of it because 262 is even. It
 * first becomes load-bearing for Copper WAIT positions on NTSC long
 * lines. VERIFICATION TRIGGER, narrowed at R0431: a primary-source
 * statement of the phase, or hardware evidence (hypothesis register -
 * CUSTOM_CHIPSET_MILESTONE_STATE.md and CORRECTNESS_CAMPAIGN_STATE.md).
 *
 * current_line_length is a plain, non-fallible internal function so
 * that am_timing_tick can use exactly the same rule as
 * am_timing_line_length - its public face, below - without an
 * unreachable error branch between them.
 */
static uint16_t current_line_length(const am_timing_t *timing)
{
    /* The flop, not vpos's parity - the H-1 block above is why. PAL
     * never consults it ("In PAL, they are all 227 long"), which is
     * where PAL's non-consumption lives: the flop itself toggles on
     * both standards, because it is the mechanism. */
    if (timing->standard == AM_TIMING_STANDARD_NTSC && timing->long_line != 0u) {
        return AM_TIMING_LINE_CCK_LONG;
    }
    return AM_TIMING_LINE_CCK_SHORT;
}

/*
 * Lines in the CURRENT FIELD: the standard's base (AHRM: "There are
 * actually 262 NTSC (312 PAL) possible vertical positions") plus the
 * field flop. Same shape and same reason as current_line_length above.
 *
 * R0431 (ADR-0040 D2): base + lof IS the long field - "In NTSC, the
 * fields are 262, then 263 lines and in PAL, 312, then 313 lines"
 * (node004D) - and there is deliberately no long-field constant to add
 * instead; am_timing.h's own block says why. `lof` is 0 or 1 and
 * nothing writes any other value, so the sum needs no clamp.
 */
static uint16_t frame_line_count(const am_timing_t *timing)
{
    uint16_t base = (timing->standard == AM_TIMING_STANDARD_NTSC)
                        ? (uint16_t)AM_TIMING_LINES_PER_FRAME_NTSC
                        : (uint16_t)AM_TIMING_LINES_PER_FRAME_PAL;

    return (uint16_t)(base + timing->lof);
}

am_status_t am_timing_init(am_timing_t *timing, am_timing_standard_t standard)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    /*
     * The range check precedes the zeroing deliberately: a rejected
     * init must leave the caller's struct genuinely untouched, not
     * zeroed-then-rejected. No default and no clamping - an unknown
     * video standard is a caller error, not a machine configuration.
     */
    if (standard != AM_TIMING_STANDARD_PAL && standard != AM_TIMING_STANDARD_NTSC) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    memset(timing, 0, sizeof(*timing));
    timing->standard = standard;
    timing->initialized = 1;
    return AM_OK;
}

am_status_t am_timing_reset(am_timing_t *timing)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* The origin of machine time. `standard` is not reset: it is fixed
     * at init and survives every reset. */
    timing->cck = 0u;
    timing->hpos = 0u;
    timing->vpos = 0u;
    timing->frame = 0u;
    /*
     * R0431 (ADR-0040 D1) - the three flops, each with its own line
     * because this function may not memset (`initialized` and
     * `standard` have to survive a RESET instruction) and one omission
     * would be a non-deterministic machine. Zero is: SOURCED for `lace`
     * ("reset on power up", node0022); interpretation I-6's ratified
     * reading for `lof` (the normal frame is the short field); and
     * hypothesis H-1's inherited phase for `long_line` - see the block
     * at the top of this file, which STATES that convention for all
     * four of its sites.
     *
     * A chipset-only reset that clears BPLCON0 without resetting this
     * clock needs no special case here: the bus's step (0) compares the
     * two before the next tick and publishes the difference.
     */
    timing->lace = 0u;
    timing->lof = 0u;
    timing->long_line = 0u;
    return AM_OK;
}

am_status_t am_timing_tick(am_timing_t *timing)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /*
     * One colour clock. The carries are evaluated in this order - slot
     * into line, line into frame - so that the length consulted is the
     * length of the line being LEFT, and so that the invariants
     * hpos < current_line_length() and vpos < frame_line_count() hold
     * again by the time this function returns.
     *
     * R0431 (ADR-0040 D2) EXTENDS THAT ONE RULE TO BOTH FLOPS, and
     * getting it wrong in either place is the likeliest slip in this
     * function: each comparison is made BEFORE the flop it depends on
     * is changed, so the line wrap fires at the length of the line
     * being left and the field wrap at the count of the field being
     * left. The invariant vpos < frame_line_count() holds again on
     * return for a SEPARATE reason, stated rather than merged with the
     * first: at the wrap vpos is 0 and every field count is at least
     * 262, and away from the wrap `lof` never changes.
     *
     * [R0565 (ADR-0040 Amendment A1, RATIFIED 2026-11-22): that premise
     * is gone - VPOSW bit 15 writes `lof` at any colour clock (G1,
     * am_timing_set_field_long). So the field test is made AT THE LINE
     * WRAP, as `vpos >= frame_line_count()` (C-IL7): a LOF change during
     * a field decides that field's length, and a LOF clear during line
     * 312 lets the line complete and ends the field after it (313 lines).
     * Without a mid-field write the two spellings are identical: `vpos`
     * changes only at a line wrap and `lof` only at the field wrap. The
     * invariant vpos < frame_line_count() now holds on return at every
     * colour clock except during that one line.]
     */
    timing->cck += 1u;

    timing->hpos = (uint16_t)(timing->hpos + 1u);
    if (timing->hpos == current_line_length(timing)) {
        timing->hpos = 0u;
        /* The NTSC line flop, toggled at EVERY line wrap on both
         * standards - free-running across the field boundary, which is
         * what node004D's four-field pattern requires (F-IL3; the H-1
         * block at the top of this file states the convention). */
        timing->long_line = (uint8_t)(timing->long_line ^ 1u);
        timing->vpos = (uint16_t)(timing->vpos + 1u);
        if (timing->vpos >= frame_line_count(timing)) {   /* C-IL7 (R0565, ADR-0040 A1): at the line wrap, >= */
            timing->vpos = 0u;
            timing->frame += 1u;
            /*
             * THE FIELD FLOP, and this one line carries three conventions.
             * C-IL1: `lace` is consulted HERE and nowhere else, so a
             * BPLCON0 write mid-field cannot move a boundary the Copper and
             * the sprites are already committed to. C-IL2: while LACE
             * stands the flop TOGGLES, so the first field after the wrap
             * that finds it set is the LONG one (node004D's own "312, then
             * 313" order, anchored to the wrap by convention). C-IL3: a
             * wrap that finds LACE clear FORCES the flop to 0 - the short
             * field - rather than leaving it wherever it was, which is what
             * makes a long field in progress complete and every field after
             * it short.
             *
             * [R0565 (ADR-0040 Amendment A1, RATIFIED 2026-11-22, his Q3 a):
             * C-IL3 IS RE-DECIDED - a wrap that finds LACE clear KEEPS the
             * flop. "Auto toggle" belongs to LACE (node0045); nothing states
             * that a non-interlaced wrap forces it, and VPOSW bit 15 writes it
             * (G1): after Kickstart 1.3's write at field 105 every
             * non-interlaced field is long, 313 lines. C-IL2's phase now
             * follows the written flop: with LOF = 1 the first interlaced field
             * is SHORT. Power-on and am_timing_reset still give 0 (G3).]
             */
            if (timing->lace) {
                timing->lof = (uint8_t)(timing->lof ^ 1u);   /* C-IL2; C-IL3 re-decided: kept */
            }
        }
    }

    return AM_OK;
}

am_status_t am_timing_line_length(const am_timing_t *timing, uint16_t *out_cck)
{
    if (timing == NULL || out_cck == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    *out_cck = current_line_length(timing);
    return AM_OK;
}

am_status_t am_timing_lines_per_frame(const am_timing_t *timing, uint16_t *out_lines)
{
    if (timing == NULL || out_lines == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    *out_lines = frame_line_count(timing);
    return AM_OK;
}

am_status_t am_timing_set_interlace(am_timing_t *timing, int enabled)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    /* Any non-zero request is the request (the C convention), so the
     * stored bit is never anything but 0 or 1 - which is what lets
     * frame_line_count add it to the base without a clamp. Nothing else
     * happens here: the value is consulted at the next field wrap
     * (C-IL1) and this function advances no clock. */
    timing->lace = (uint8_t)((enabled != 0) ? 1u : 0u);
    return AM_OK;
}

/*
 * R0565 (ADR-0040 Amendment A1 G1, RATIFIED 2026-11-22) - THE FRAME FLOP WRITTEN. VPOSW bit 15 (node0045: "VPOSW 02A W A
 * Write vertical most significant bit (and frame flop)"; node015F: "Bit 15 LOF (Long-frame bit). Used to initialize
 * interlaced displays.") reaches here through am_bus_field_flop_write. It stores `is_long != 0` and advances nothing: the
 * current field's length follows it at the next line wrap (C-IL7), and VPOSR bit 15 reads it at once (ADR-0040 D4's
 * composition). `frame_line_count`'s "nothing writes any other value" stays true: the stored value is 0 or 1. The shape of
 * am_timing_set_interlace above.
 */
am_status_t am_timing_set_field_long(am_timing_t *timing, int is_long)
{
    if (timing == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }
    timing->lof = (uint8_t)((is_long != 0) ? 1u : 0u);
    return AM_OK;
}

am_status_t am_timing_field_is_long(const am_timing_t *timing, int *out_long)
{
    if (timing == NULL || out_long == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }
    if (!timing->initialized) {
        return AM_ERROR_NOT_INITIALIZED;
    }

    *out_long = (timing->lof != 0u) ? 1 : 0;
    return AM_OK;
}
