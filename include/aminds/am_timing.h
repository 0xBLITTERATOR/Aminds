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
 * Historical line/frame structure, non-interlaced. Interlaced long
 * fields (313 / 263 lines, the Agnus LOF bit) are chipset state and are
 * out of scope until the Custom Chipset milestone.
 *
 * The per-frame totals are exact arithmetic on the two figures above
 * them: PAL 312 x 227; NTSC 131 x 227 + 131 x 228 (262 lines is an even
 * number, so exactly 131 lines of each length occur per frame whichever
 * line the alternation starts on - see the hypothesis H-1 note on
 * am_timing.c's line-length function).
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
     * Frames completed since reset. uint32_t, and - exactly like cck -
     * no wrap behavior is specified and none is tested; unlike cck the
     * width is not chosen to make wrapping unreachable, so a Release
     * that ever needs a frame count across an unbounded run must widen
     * it deliberately rather than rely on this one.
     */
    uint32_t frame;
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
 * vpos and vpos into frame at the historical line and frame lengths.
 * This is the only way machine time ever advances (ADR-0013, Decision 1).
 */
am_status_t am_timing_tick(am_timing_t *timing);

/*
 * Observability queries (Manifest Sec 15.7), so that future
 * participants - Copper, display, DMA - never re-derive the line
 * structure for themselves. Both leave *out unmodified on error.
 */
am_status_t am_timing_line_length(const am_timing_t *timing, uint16_t *out_cck);
am_status_t am_timing_lines_per_frame(const am_timing_t *timing, uint16_t *out_lines);

#endif /* AMINDS_AM_TIMING_H */
