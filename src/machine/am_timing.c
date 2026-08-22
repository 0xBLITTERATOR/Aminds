#include "aminds/am_timing.h"
#include <stddef.h>
#include <string.h>

/*
 * The length in CCK of the line the clock is currently on.
 *
 * This is the SINGLE home of hypothesis H-1 in the whole project. The
 * Amiga Hardware Reference Manual states the NTSC alternation but not
 * its phase: "Every other line is a long line (228 color clocks,
 * 0-$E3), with the others being 227 color clocks long. In PAL, they are
 * all 227 long." Which of the two an NTSC frame starts with is not
 * stated in the primary source. R0325 adopts, as a documented
 * convention rather than as a fact (Manifest Sec 6.4, No Fabricated
 * Knowledge), the phase "odd vpos is the long line" - so line 0 is
 * short.
 *
 * Nothing display-visible depends on it: the same manual says "The
 * display sees all these lines as 227 1/2 color clocks long", and the
 * per-frame total is independent of the phase because 262 is even. It
 * first becomes load-bearing for Copper WAIT positions on NTSC long
 * lines. VERIFICATION TRIGGER: the Custom Chipset milestone's
 * Agnus/beam-counter work, or any primary-source statement of the
 * phase, must confirm or correct this before anything depends on it
 * (hypothesis register, MACHINE_TIMING_MILESTONE_STATE.md).
 *
 * It is a plain, non-fallible internal function so that am_timing_tick
 * can use exactly the same rule as am_timing_line_length - its public
 * face, below - without an unreachable error branch between them.
 */
static uint16_t current_line_length(const am_timing_t *timing)
{
    if (timing->standard == AM_TIMING_STANDARD_NTSC && (timing->vpos & 1u) != 0u) {
        return AM_TIMING_LINE_CCK_LONG;
    }
    return AM_TIMING_LINE_CCK_SHORT;
}

/* Lines per non-interlaced frame, per video standard (AHRM: "There are
 * actually 262 NTSC (312 PAL) possible vertical positions"). Same
 * shape and same reason as current_line_length above. */
static uint16_t frame_line_count(const am_timing_t *timing)
{
    if (timing->standard == AM_TIMING_STANDARD_NTSC) {
        return AM_TIMING_LINES_PER_FRAME_NTSC;
    }
    return AM_TIMING_LINES_PER_FRAME_PAL;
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
     */
    timing->cck += 1u;

    timing->hpos = (uint16_t)(timing->hpos + 1u);
    if (timing->hpos == current_line_length(timing)) {
        timing->hpos = 0u;
        timing->vpos = (uint16_t)(timing->vpos + 1u);
    }

    if (timing->vpos == frame_line_count(timing)) {
        timing->vpos = 0u;
        timing->frame += 1u;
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
