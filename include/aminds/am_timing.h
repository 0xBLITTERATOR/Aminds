/*
 * am_timing.h
 *
 * Timing subsystem boundary. R0002 - Machine Skeleton established this
 * as an architectural placeholder that owned no clock and defined no
 * historical behavior. R0325 - Machine Timing: The CCK Master Clock
 * opens the Machine Timing milestone (Roadmap Sec 9) and makes it real:
 * am_timing_t is now the master clock of the virtual Amiga.
 *
 * The unit of machine time is the colour clock (CCK), because that is
 * what the hardware itself counts. Amiga Hardware Reference Manual,
 * "Vertical Beam Position": "One horizontal count takes one cycle of
 * the system clock (processor is twice this)" - so the MC68000's own
 * clock is exactly 2 x CCK (AM_TIMING_CPU_CLOCKS_PER_CCK), an exact
 * integer ratio, and no frequency is ever used inside the machine
 * (Manifest Sec 17.2: the host processor clock does not define Amiga
 * time). The line and frame structure below is transcribed from the
 * same manual: "Every other line is a long line (228 color clocks,
 * 0-$E3), with the others being 227 color clocks long. In PAL, they are
 * all 227 long." and "There are actually 262 NTSC (312 PAL) possible
 * vertical positions."
 *
 * Per the Manifest's State Ownership Principle (Sec 15.6), am_timing_t
 * is the sole owner of machine time: the clock advances only through
 * am_timing_tick, one CCK per call. Other subsystems may initiate that
 * advance, but never own it (ADR-0013, Decision 3(d)).
 *
 * Full reasoning, and the meaning am_machine_step acquires from this
 * clock, are in docs/adr/0013-cck-master-clock-and-machine-step.md and
 * releases/R0325_Machine_Timing_Master_Clock/specs/master_clock_semantics.md.
 */
#ifndef AMINDS_AM_TIMING_H
#define AMINDS_AM_TIMING_H

#include <stdint.h>
#include "aminds/am_status.h"

/*
 * The two video standards the Amiga 500 shipped in. Which one a machine
 * uses is a machine-profile property (Manifest Sec 15.2), not a
 * compile-time property of the clock: both constant sets are
 * implemented and both are tested. See am_machine_profile_t in
 * am_machine.h, which carries the choice - R0394/ADR-0020 absorbed the
 * provisional AM_MACHINE_VIDEO_STANDARD macro this line used to name.
 */
typedef enum am_timing_standard {
    AM_TIMING_STANDARD_PAL  = 0,
    AM_TIMING_STANDARD_NTSC = 1
} am_timing_standard_t;

/*
 * Documentation constants. These exist so the frequencies the AHRM
 * quotes are recorded in the code that models them, and so a silent
 * edit is caught by a test (Manifest Sec 7.2). They are NEVER used in
 * machine arithmetic: real-time pacing against a host tick belongs to
 * the platform layer, not to src/machine/ (ADR-0013, Consequences).
 */
#define AM_TIMING_CCK_HZ_PAL             3546895u
#define AM_TIMING_CCK_HZ_NTSC            3579545u
#define AM_TIMING_CPU_CLOCKS_PER_CCK     2u

/*
 * THE E CLOCK'S PERIOD, IN COLOUR CLOCKS - and unlike the three
 * constants above this one IS used in machine arithmetic, which is why
 * it sits in its own block rather than under their "never used" note
 * (R0408, ADR-0024 Decision 6).
 *
 * E is the 6800-family peripheral clock the MC68000 generates for itself
 * and the A500 wires to both 8520s: "the E signal ... is one-tenth of
 * the clock frequency" (M68000 User's Manual Sec 3.7), and the 8520's
 * Phi-2 input IS that E (node014D). The 68000 clock is exactly 2 x CCK
 * (ADR-0013 Decision 1), so E = CPU/10 = CCK/5, an exact integer ratio
 * with no residue - finding F-CC1, which reproduces the AHRM's own
 * 709,379 Hz PAL figure exactly.
 *
 * ONE SPELLING, TWO CONSUMERS, and that is the whole point of naming it
 * here: am_chipset.c's tick derives the CIAs' E pulses from it, and
 * am_bus.c derives an ESYNC cycle's duration from it. The bus does not
 * learn the chipset's rule and the chipset does not learn the bus's;
 * both learn the CLOCK's, from its owner (Manifest Sec 15.6). A second
 * spelling of this number is precisely the defect am_bus.c's own
 * AM_BUS_CYCLE_CCK comment records having been bitten by once.
 */
#define AM_TIMING_E_PERIOD_CCK           5u

/*
 * Historical line/frame structure - THE SHORT FIELD's, and R0431
 * (ADR-0040 D2) is what makes that qualification necessary. Both halves
 * of the sentence this block used to carry went false at once:
 * interlaced long fields are NOT chipset state (they are this clock's
 * own, carried by the field flop `lof` below) and they are NOT out of
 * scope (the Custom Chipset milestone arrived). A long field is the
 * standard's base + 1 - "In NTSC, the fields are 262, then 263 lines
 * and in PAL, 312, then 313 lines" (node004D) - and no long-field
 * constant is defined here on purpose: nothing in the machine consumes
 * one, and a second spelling of "base + 1" is the defect the E-period
 * comment above records having been bitten by.
 *
 * THE PER-FRAME TOTALS ARE THE SHORT FIELD's TOO, and they are exact
 * arithmetic on the two line lengths: PAL 312 x 227; NTSC 131 x 227 +
 * 131 x 228, because a 262-line field is an EVEN number of lines, so
 * exactly 131 lines of each length occur in it whichever length it
 * starts with. That arithmetic does NOT extend to a long field: a
 * 263-line NTSC field holds 132 lines of one length and 131 of the
 * other, so it is 59,832 or 59,833 CCK depending on the line flop's
 * phase at its first line, and only the FOUR-FIELD total is invariant
 * (2 x 525 x 227 1/2 = 238,875 - node004D's "standard NTSC 4 field
 * repeating pattern"). No constant is offered for either, for the same
 * no-consumer reason.
 */
#define AM_TIMING_LINE_CCK_SHORT         227u
#define AM_TIMING_LINE_CCK_LONG          228u
#define AM_TIMING_LINES_PER_FRAME_PAL    312u
#define AM_TIMING_LINES_PER_FRAME_NTSC   262u
#define AM_TIMING_CCK_PER_FRAME_PAL      70824u
#define AM_TIMING_CCK_PER_FRAME_NTSC     59605u

typedef struct am_timing {
    int initialized;

    /* Fixed at init; survives reset. Machine time has no meaning
     * without it, so it is not a per-reset choice. */
    am_timing_standard_t standard;

    /*
     * The master clock: colour clocks elapsed since reset. 64 bits
     * because a 32-bit counter would wrap after roughly 20 minutes of
     * machine time at 3.55 MHz, which would make "time since reset" a
     * number the caller could not trust. No wrap behavior is specified
     * and none is tested: at one CCK per tick, 64 bits does not wrap in
     * any run this project will ever perform.
     */
    uint64_t cck;

    /*
     * Derived beam counters: the slot index within the current line and
     * the line index within the current frame. These are slot/line
     * indices, not the hardware's VHPOSR register encoding (which is
     * Agnus state - Custom Chipset milestone). Invariants after every
     * tick: hpos < am_timing_line_length(), vpos < am_timing_lines_per_frame().
     */
    uint16_t hpos;
    uint16_t vpos;

    /*
     * Frames completed since reset - FIELDS, since R0431: one increment
     * per wrap of either length (convention C-IL5, disclosed here
     * because the name does not say it). Under LACE = 0 a field IS a
     * frame and nothing changes; under LACE = 1 two consecutive
     * increments are one interlaced frame. uint32_t, and - exactly like
     * cck - no wrap behavior is specified and none is tested; unlike
     * cck the width is not chosen to make wrapping unreachable, so a
     * Release that ever needs a frame count across an unbounded run
     * must widen it deliberately rather than rely on this one.
     */
    uint32_t frame;

    /*
     * R0431 (ADR-0040 D1) - THE THREE FLOPS, and the first of them is
     * the master clock's FIRST INPUT FROM A PARTICIPANT. All three are
     * zeroed by am_timing_init and by am_timing_reset, and all three
     * are one byte because each is one bit of hardware.
     *
     * lace      - THE INTERLACE REQUEST: BPLCON0 bit 2 as last
     *             published to the clock by the bus's step (0)
     *             (ADR-0015 Decision 4 as amended - see am_bus.h). Not
     *             a decision of the clock's own, and it has no public
     *             reader: it is stored so that the field wrap can
     *             consult it without the clock reaching into the
     *             chipset. That an Agnus-side copy of a Denise-side bit
     *             exists is the HARDWARE's own structure - node0022's
     *             register summary writes BPLCON0 to both chips - and
     *             not a modelling duplication. Reset 0 is SOURCED:
     *             "LACE = Interlace enable (reset on power up)"
     *             (node0022).
     * lof       - THE FIELD FLOP: 1 while the current field is the LONG
     *             one (313 PAL / 263 NTSC lines), 0 while it is the
     *             short one. "Frame flop" is the register summary's own
     *             word for it (node0045), and it is the bit VPOSR
     *             reports - "Bit 15 Long frame/short frame. 0=short
     *             frame" (node018A). It toggles at the field wrap while
     *             `lace` stands and is FORCED to 0 at a wrap that finds
     *             `lace` clear (conventions C-IL2/C-IL3). Reset 0 is
     *             R0409's interpretation I-6, discharged at R0431: the
     *             normal frame IS the short field (node0085's Table
     *             3-13 corroborates node004D).
     * long_line - THE NTSC LINE FLOP: 1 while the current line is the
     *             228-CCK one. It toggles at EVERY line wrap on BOTH
     *             standards - the flop is the mechanism; PAL's
     *             non-consumption lives in the line-length function,
     *             because "In PAL, they are all 227 long". It replaces
     *             the vpos-parity test R0325 used, because node004D's
     *             four-field pattern is reproducible only by a flop
     *             that runs FREE across the field boundary (finding
     *             F-IL3). Reset 0 is hypothesis H-1's inherited phase -
     *             line 0 is short - which R0431 does not re-decide:
     *             only its carrier changed (C-IL4). It has no query of
     *             its own because am_timing_line_length already answers
     *             the question it carries.
     */
    uint8_t lace;
    uint8_t lof;
    uint8_t long_line;
} am_timing_t;

/*
 * Initializes the clock for one video standard and places it at the
 * origin of machine time. `standard` must be one of the two
 * enumerators: an out-of-range value is rejected, never defaulted or
 * clamped, and leaves the struct untouched.
 */
am_status_t am_timing_init(am_timing_t *timing, am_timing_standard_t standard);

/*
 * Returns the clock to the origin of machine time: CCK 0 is the first
 * colour clock of line 0 of frame 0. The video standard is preserved.
 * Idempotent. No relationship between this origin and the real
 * hardware's own power-on beam phase is claimed - none is documented.
 */
am_status_t am_timing_reset(am_timing_t *timing);

/*
 * Advances the machine by exactly one colour clock, carrying hpos into
 * vpos and vpos into frame at the historical line and frame lengths -
 * which since R0431 are the two FLOPS' (the line's from `long_line`,
 * the field's from `lof`), both consulted for the line or field being
 * LEFT and updated only after that comparison. This is the only way
 * machine time ever advances (ADR-0013, Decision 1).
 */
am_status_t am_timing_tick(am_timing_t *timing);

/* R0565 (ADR-0040 Amendment A1 G1): writes the frame flop (VPOSW bit 15) - stores is_long != 0, advances nothing; the
 * current field's length follows it (C-IL7). Rejects NULL (AM_ERROR_INVALID_ARGUMENT) and an uninitialized clock
 * (AM_ERROR_NOT_INITIALIZED). Its one caller is am_bus_field_flop_write, the bus owning the clock's only non-const pointer. */
am_status_t am_timing_set_field_long(am_timing_t *timing, int is_long);

/*
 * R0431 (ADR-0040 D3) - THE LACE INPUT, and the only way it ever enters
 * this clock. Stores BPLCON0 bit 2 as the interlace request; any
 * non-zero `enabled` is the request. It rejects NULL and an
 * uninitialized clock like every other entry point here, and it
 * ADVANCES NOTHING: the value is consulted at the next field wrap and
 * nowhere else (convention C-IL1), so a call mid-field cannot move a
 * field boundary the Copper and the sprites are already committed to.
 *
 * WHO CALLS IT: am_bus.c's enter_one_cck, at step (0), and nothing
 * else. The bus is the one component that holds both the clock and the
 * chipset non-const, for exactly this purpose (ADR-0015 E3's wiring),
 * and it publishes ON A CHANGE - it compares BPLCON0's bit with this
 * clock's own `lace` before every tick (ratification condition C-R2),
 * so the mirror equals its source at every colour clock and no latency
 * is invented.
 */
am_status_t am_timing_set_interlace(am_timing_t *timing, int enabled);

/*
 * Observability queries (Manifest Sec 15.7), so that future
 * participants - Copper, display, DMA - never re-derive the line
 * structure for themselves. All three leave *out unmodified on error.
 *
 * am_timing_lines_per_frame reports THE CURRENT FIELD's line count,
 * which since R0431 is the standard's base plus the field flop; it was
 * "this standard's" and the two were the same number until interlace
 * existed. am_timing_field_is_long says which field that count belongs
 * to (1 = long), so a caller asks instead of inferring - it is the
 * reader that keeps `lof` from being a hidden flag (ADR-0013's own
 * pre-commitment: "an explicit line-count interface on am_timing_t,
 * never a hidden flag"), and the chipset's VPOSR composition uses it
 * rather than the struct field.
 */
am_status_t am_timing_line_length(const am_timing_t *timing, uint16_t *out_cck);
am_status_t am_timing_lines_per_frame(const am_timing_t *timing, uint16_t *out_lines);
am_status_t am_timing_field_is_long(const am_timing_t *timing, int *out_long);

#endif /* AMINDS_AM_TIMING_H */
