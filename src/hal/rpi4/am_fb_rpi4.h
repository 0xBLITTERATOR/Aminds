/*
 * am_fb_rpi4.h - R0436 (ADR-0044 D3/D5): the Raspberry Pi 4 VideoCore
 * mailbox framebuffer, the Physical Display end of the §21.3 pipeline.
 *
 * This is the platform's implementation of the HAL display sink
 * (am_display_sink_t): it allocates a linear framebuffer through the
 * BCM2711 VideoCore mailbox property interface (channel 8) and its
 * on_line callback draws each completed Display-Representation line into
 * it, single-buffered and free-running (ADR-0044 D3 - no governor, tear
 * on scan-out; the pacing release decides double-buffering).
 *
 * Per ADR-0008 this is a CONCRETE Pi 4 driver, confined to src/hal/rpi4/
 * and never included from src/machine/. The board-agnostic boundary is
 * am_display_sink.h; this file is one board behind it.
 *
 * BRING-UP VERIFY (ADR-0044 D4, §34.5 - Francesco's alone): the exact
 * mailbox tag sequence, the returned base/pitch/geometry, the cache and
 * bus-address coherency, and whether the firmware yields a linear
 * framebuffer at the requested depth are confirmed ON THE BOARD. The
 * datasheet and the firmware property-interface documentation are the
 * authority; the host mock (tests/machine/test_display_sink.c) proves
 * the model side with no hardware. Nothing here has been run on silicon.
 */
#ifndef AMINDS_HAL_RPI4_AM_FB_RPI4_H
#define AMINDS_HAL_RPI4_AM_FB_RPI4_H

#include <stdint.h>
#include "aminds/am_chipset.h"
#include "aminds/am_display_sink.h"
#include "aminds/am_timing.h"   /* R0579 (ADR-0058 A5): AM_TIMING_LINE_CCK_SHORT, the PAL line's 227 clocks (node004C's "In PAL, they are all 227 long") */
#ifdef AM_CORES_FLIP
#include "smp_flip_cells.h"   /* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"): core 0's protocol state (fc0_t) and the cells */
#endif

/*
 * The framebuffer geometry requested from the firmware.
 *
 * R0461 (ADR-0058 D1/D3, RATIFIED 2026-09-12) REPLACED THE WHOLE LINE
 * AND FIELD with the standard PAL display WINDOW, doubled vertically with
 * LACE clear and woven under LACE (R0488, ADR-0058 A2): 640 x 512 - the STANDARD window; since R0550 the request is the wider rectangle below (the standard window remains the fallback's; R0579, ADR-0058 A5: the request is the WIDE rectangle, 784 x 512, and A3's 672 is the first fall-back). Until R0461 the request was 912 x 313 - every
 * period Denise can emit and every line of the field, border and blank
 * included - because ADR-0044 D5 mapped units to columns directly. That
 * presented what the chip GENERATES; a PAL set presents what the window
 * OPENS, and ADR-0058 D1 chose the window.
 *
 * The numbers are NOT spelled here. They are machine semantics, authored
 * once on the model side and consumed here
 * (AM_CHIPSET_PAL_STD_WINDOW_*, ADR-0058 D6.8). Horizontal is 1:1 - one
 * period, one column, nothing resampled. Vertical is x2 with LACE clear
 * - each window line drawn to two rows - which is what makes a lores
 * pixel square (two columns by two rows), the aspect Commodore published
 * for PAL lores, and is the only integer choice that neither invents nor
 * discards a pixel (ADR-0058 D2/D3); under LACE (R0488, ADR-0058 A2.D1)
 * each field's line is drawn to ONE row, 2*(vpos-44) + parity, so the
 * 512 rows hold a 512-line interlaced picture at x1 and a lores pixel is
 * two columns by one row - the picture's own aspect, the pixel's shape
 * changed.
 *
 * The firmware MAY return different geometry; the draw path clamps to
 * whatever am_fb_rpi4_init records, which is the VERIFY item (D4).
 *
 * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico;
 * Q-1 (b) alleggerisci; Q-2 compila (Recommended)"), the prose above re-derived
 * for the vertical: the shipped image's FIRST request is the TALL frame, 784 x
 * 572, lines 29..312 (node0085's first unblanked line to node004D's last line
 * of the 313-line field) at the same x2 with LACE clear - row 2*(vpos-29), and
 * 2*(vpos-29) + parity woven - with the standard window's 256 lines centred in
 * it (rows 30..541) and two black lines (rows 568..571) that no sink writes.
 * The 512 rows and "vpos-44" above are now the ladder's fall-back frame, chosen
 * when the tall grant is refused, short of buffers or shorter than 572
 * (am_fb_rpi4_init, from the GRANTED height). The block below (TALL_*) holds
 * the numbers; first_line / lines / tall are the helpers every sink reads.
 *
 * R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"):
 * THE PRESENTED RECTANGLE IS WIDER THAN THE STANDARD WINDOW, HORIZONTALLY.
 * It is the standard window plus eight low resolution pixels each side,
 * periods 242..913 and lines 44..299, 672 x 512. SOURCE (AHRM node006F,
 * "Defining the Size of the Display Window", read in place): "A starting
 * position of ($81,$2C) centers a normal size display, leaving a border of
 * eight low resolution pixels around the display window." A lores pixel is
 * two periods (am_chipset.h), so the border is 16 periods a side. DECIDED,
 * NOT SOURCED (A3.3, Manifest 7.2): that this strip is what the PAL A500's
 * face showed is Francesco's decision (R0550 Q0 (a)); no admitted source
 * measures a tube (residual R-PA-TUBE). The machine publishes periods
 * 0..907 only, so the last six columns of the rectangle have no data and
 * are black by C-PC1 (ratification D1 (a)) [R0579, ADR-0058 A5.D3: no
 * longer - those six columns are the NEXT row's periods 0..5, the MID
 * rung's tail; C-PA1 is replaced]. Vertically nothing changes
 * (Q2 (a)). The model's AM_CHIPSET_PAL_STD_WINDOW_* stay the model's
 * sourced standard window; the rectangle is the platform's, authored here
 * once (A3.D2, A3.D10), and every consumer reads it through the helpers
 * below.
 */
/*
 * R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; his D1' "a: zona del manuale, centrata (Recommended)";
 * specs/visible_area.txt revision 4, VA-1.1, VA-1.2): THE PRESENTED RECTANGLE IS THE AHRM'S UNBLANKED BAND, CENTRED ON THE STANDARD WINDOW (W-a).
 * SOURCE (AHRM node004C, "Horizontal Beam Position", read in place, in its own frame): "Horizontal blanking falls in the range of $0F to $35. The
 * standard screen (320 pixels wide) has an unused horizontal portion of $04 to $47 (during which only the background color is displayed)." and "In PAL,
 * they are all 227 long." The standard screen's first position is $48 (the first outside "$04 to $47"); the first unblanked colour clock is $36; the
 * first blanked clock after the counter's wrap is 227 + $0F. Taken as DIFFERENCES from the standard screen's first pixel (period 258 of the model's
 * row; a colour clock is four periods), the band is periods 186 .. 937: it begins 18 clocks before the standard window and ends 30 periods into the
 * NEXT row. The machine publishes periods 0..907 of a PAL row (4 x 227), so a presented row is: periods first..907 of its own row (the HEAD), periods
 * 0..tail-1 of the NEXT row (the TAIL, written once, by that row), and, at or past period 938, columns no sink writes (the PAD: black from the boot
 * clear, the manual's blanking). DECIDED (his D1' a): the width, centred on the standard window: 784 columns, periods 186..969, the last 32 black.
 * The MID rung is A3's rectangle (node006F: "leaving a border of eight low resolution pixels around the display window"), the ladder's first
 * fall-back; the STD rung is the model's standard window. Precision: one colour clock (the 227 / 227.5 reading of node004C moves 938 to 940).
 *
 * R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the previous rectangle, kept as the
 * MID rung below (A3's AM_FB_RPI4_PRES_BORDER_LORES is retired by A5: it named a symmetric border; the WIDE rectangle's numbers are the band's).
 */
#define AM_FB_RPI4_HB_SCREEN_CCK      0x48u   /* AHRM node004C: "The standard screen (320 pixels wide) has an unused horizontal portion of $04 to $47": its first position */
#define AM_FB_RPI4_HB_END_CCK         0x36u   /* AHRM node004C: "Horizontal blanking falls in the range of $0F to $35": the first unblanked clock */
#define AM_FB_RPI4_HB_START_CCK       0x0Fu   /* AHRM node004C: "... $0F to $35": the first blanked clock, after the wrap ("In PAL, they are all 227 long") */
#define AM_FB_RPI4_LINE_PERIODS       (4u * AM_TIMING_LINE_CCK_SHORT)   /* the periods a PAL line publishes: four a colour clock, 227 clocks */
#define AM_FB_RPI4_BLANK_END_PERIOD   (AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - 4u * (AM_FB_RPI4_HB_SCREEN_CCK - AM_FB_RPI4_HB_END_CCK))
#define AM_FB_RPI4_BLANK_START_PERIOD (AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD + 4u * (AM_TIMING_LINE_CCK_SHORT + AM_FB_RPI4_HB_START_CCK - AM_FB_RPI4_HB_SCREEN_CCK))
/* THE D1' ROW (his decision, W-a; a change is a revision of A5): the band's left edge, centred on the standard window */
#define AM_FB_RPI4_PRES_FIRST_PERIOD  AM_FB_RPI4_BLANK_END_PERIOD
#define AM_FB_RPI4_PRES_PERIODS       (2u * (AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD + AM_CHIPSET_PAL_STD_WINDOW_PERIODS / 2u - AM_FB_RPI4_PRES_FIRST_PERIOD))
#define AM_FB_RPI4_PRES_MARGIN_PERIODS (AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - AM_FB_RPI4_PRES_FIRST_PERIOD)   /* the LEFT margin */
/* THE MID RUNG: A3's rectangle (AHRM node006F: "A starting position of ($81,$2C) centers a normal size display, leaving a border of eight low
 * resolution pixels around the display window"; a lores pixel is two periods) */
#define AM_FB_RPI4_MID_BORDER_LORES   8u
#define AM_FB_RPI4_MID_MARGIN_PERIODS (AM_FB_RPI4_MID_BORDER_LORES * 2u)
#define AM_FB_RPI4_MID_FIRST_PERIOD   (AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - AM_FB_RPI4_MID_MARGIN_PERIODS)
#define AM_FB_RPI4_MID_PERIODS        (AM_CHIPSET_PAL_STD_WINDOW_PERIODS + 2u * AM_FB_RPI4_MID_MARGIN_PERIODS)
#define AM_FB_RPI4_REQ_WIDTH      AM_FB_RPI4_PRES_PERIODS             /* the WIDE request (rung 2) */
#define AM_FB_RPI4_REQ_WIDTH_MID  AM_FB_RPI4_MID_PERIODS              /* the first fall-back (rung 1), today's rectangle */
#define AM_FB_RPI4_REQ_WIDTH_STD  AM_CHIPSET_PAL_STD_WINDOW_PERIODS   /* the standard window (rung 0) */
#define AM_FB_RPI4_REQ_HEIGHT  (AM_CHIPSET_PAL_STD_WINDOW_LINES * 2u)   /* the standard height: every 512 rung and ADR-0084's 1,024-row re-request keep it (R0581, FH-1.1) */
#define AM_FB_RPI4_REQ_DEPTH   32u    /* XRGB8888 - the likely bring-up depth */
/*
 * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; his 0 a "a: 284, tutto
 * quello che manda (Recommended)" and 1 a "a: centrate, come in larghezza (Recommended)"; specs/full_height.txt revision 3, FH-1.1, FH-1.2): THE TALL FRAME,
 * the lines the machine sends, 29..312, centred in 572 rows.
 * SOURCES (AHRM, read in place, in the model's frame): node0085, "Maximum Display Window Size": "No data can be displayed in the vertical blanking area";
 * PAL "Vertical Blank Stop $1D (29)": the first line after vertical blanking. node004D: "in PAL, 312, then 313 lines": the model's LONG field has 313
 * lines (vpos 0..312), and since R0565 (ADR-0040 A1; am_timing.c:203-210) every non-interlaced field after Kickstart 1.3's VPOSW write (field 105) is long
 * (before it, from power-on, the field is short: vpos 0..311), so the last line a field sends is 312. The tall frame presents lines
 * 29..312 (284) at two rows a line (LACE clear) or one (woven), and two black lines (four rows, the lines 313 and 314 a field does not have) below, so that
 * the standard window (lines 44..299) is centred: rows 30..541 of 572, 30 rows above and 30 below (his 1 a). The model's AM_CHIPSET_PAL_STD_WINDOW_* are
 * not touched ("the model authors it and the HAL consumes it").
 */
#define AM_FB_RPI4_VB_STOP_LINE       0x1Du   /* AHRM node0085: "Vertical Blank Stop $1D (29)": the first line after vertical blanking */
#define AM_FB_RPI4_FIELD_LINES_LONG   (AM_TIMING_LINES_PER_FRAME_PAL + 1u)   /* AHRM node004D "312, then 313": the model's long field; every non-interlaced field after Kickstart's VPOSW write since R0565 (am_timing.c:203-210) */
#define AM_FB_RPI4_TALL_FIRST_LINE    AM_FB_RPI4_VB_STOP_LINE
#define AM_FB_RPI4_TALL_LINES         (AM_FB_RPI4_FIELD_LINES_LONG - AM_FB_RPI4_TALL_FIRST_LINE)
#define AM_FB_RPI4_TALL_HEIGHT        (2u * (AM_CHIPSET_PAL_STD_WINDOW_LINES + 2u * (AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE - AM_FB_RPI4_TALL_FIRST_LINE)))   /* the standard window centred (his 1 a) */
#define AM_FB_RPI4_TALL_BLACK_LINES   (AM_FB_RPI4_TALL_HEIGHT / 2u - AM_FB_RPI4_TALL_LINES)   /* his "2 righe nere" */
/* R0581 (FH-1.2): the derived asserts (a wrong constant does not build) and the pins, as "R0581-PIN" _Static_asserts (the one form
 * tests/check_display_window_spelling.sh exempts from its literal ban, as R0579's "R0579-PIN"). */
_Static_assert(AM_FB_RPI4_TALL_FIRST_LINE == 29u && AM_FB_RPI4_TALL_LINES == 284u && AM_FB_RPI4_TALL_HEIGHT == 572u && AM_FB_RPI4_TALL_BLACK_LINES == 2u,
               "R0581-PIN: node0085's line 29, node004D's 313-line field, his 0 a (284 lines) and 1 a (572 rows, two black lines)");
_Static_assert(AM_FB_RPI4_TALL_FIRST_LINE + AM_FB_RPI4_TALL_LINES == AM_FB_RPI4_FIELD_LINES_LONG, "R0581 A6: the tall frame's last line is the field's last");
_Static_assert(AM_FB_RPI4_TALL_FIRST_LINE <= AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE
               && AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE + AM_CHIPSET_PAL_STD_WINDOW_LINES <= AM_FB_RPI4_TALL_FIRST_LINE + AM_FB_RPI4_TALL_LINES,
               "R0581 A6: the standard window lies inside the tall lines");
_Static_assert(2u * (AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE - AM_FB_RPI4_TALL_FIRST_LINE)
               == 2u * (AM_FB_RPI4_TALL_FIRST_LINE + AM_FB_RPI4_TALL_LINES + AM_FB_RPI4_TALL_BLACK_LINES - AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE - AM_CHIPSET_PAL_STD_WINDOW_LINES),
               "R0581 A6: the standard window is centred in the tall frame (as many rows above as below)");
_Static_assert(AM_FB_RPI4_TALL_HEIGHT >= 2u * AM_FB_RPI4_TALL_LINES, "R0581 A6: the tall frame holds every presented line (asserted before the black lines' subtraction)");
_Static_assert((AM_FB_RPI4_TALL_HEIGHT * AM_FB_RPI4_PRES_PERIODS * 4u) % 64u == 0u, "R0581 A6: a tall buffer is a whole number of cache lines");
_Static_assert(AM_FB_RPI4_TALL_HEIGHT > AM_FB_RPI4_REQ_HEIGHT, "R0581 A6: the tall frame is taller than the standard one");
/* R0579 (ADR-0058 A5; spec VA-1.2): the derived asserts - a wrong constant does not build. The pins are LITERALS BY DESIGN (the source's arithmetic and
 * his numbers); each is a _Static_assert whose message begins "R0579-PIN", the one form tests/check_display_window_spelling.sh exempts from its literal ban. */
_Static_assert(AM_FB_RPI4_BLANK_END_PERIOD == 186u && AM_FB_RPI4_BLANK_START_PERIOD == 938u, "R0579-PIN: node004C's band relative to the picture, periods 186..937");
_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD == 186u && AM_FB_RPI4_PRES_PERIODS == 784u, "R0579-PIN: his D1' a, W-a: periods 186..969, 784 columns");
_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS / 2u == 578u, "R0579-PIN: the WIDE rectangle's centre is the standard window's, period 578");
_Static_assert(AM_FB_RPI4_BLANK_START_PERIOD > AM_FB_RPI4_LINE_PERIODS, "R0579 A5: the manual's picture line continues past the counter's wrap");
_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD >= AM_FB_RPI4_BLANK_END_PERIOD, "R0579 A5: nothing left of the band is presented");
_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD + AM_FB_RPI4_PRES_PERIODS / 2u == AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD + AM_CHIPSET_PAL_STD_WINDOW_PERIODS / 2u,
               "R0579 A5: the WIDE rectangle is centred on the standard window");
_Static_assert(AM_FB_RPI4_MID_FIRST_PERIOD + AM_FB_RPI4_MID_PERIODS / 2u == AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD + AM_CHIPSET_PAL_STD_WINDOW_PERIODS / 2u,
               "R0579 A5: the MID rectangle is centred on the standard window");
_Static_assert((AM_FB_RPI4_PRES_PERIODS * 4u * AM_FB_RPI4_REQ_HEIGHT) % 64u == 0u, "R0579 A5: a WIDE buffer is a whole number of cache lines");
_Static_assert(AM_FB_RPI4_PRES_MARGIN_PERIODS > AM_FB_RPI4_MID_MARGIN_PERIODS && AM_FB_RPI4_MID_MARGIN_PERIODS > 0u, "R0579 A5: the rungs are ordered");
_Static_assert(AM_FB_RPI4_PRES_FIRST_PERIOD < AM_FB_RPI4_LINE_PERIODS && AM_FB_RPI4_MID_FIRST_PERIOD + AM_FB_RPI4_MID_PERIODS <= AM_FB_RPI4_BLANK_START_PERIOD,
               "R0579 A5: the WIDE rectangle starts inside the line; the MID rectangle ends inside the band (no pad on MID)");
#ifdef AM_CORES_FLIP
/* R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D4.1, D3.8; SPEC 3.4): the flip-core images request 6 x 512 = 3,072
 * virtual rows (six buffers, AM_FB_RPI4_FC_NREQ); the flip core runs with N = min(N_max, granted rows / height) buffers when the readback is
 * non-zero and N is at least five, else it is not started. N_max = 5 by ADR-0084 annotation A-1 (2026-10-15): sitting (a)'s step 0 echoed
 * y = 2,560 as 2,048 (the sixth offset is not honoured) and honoured 0 .. 2,048; the grant was virt_h = 2,560 (five buffers). The calibration
 * image is sitting (a)'s instrument, not A-1's product: it keeps the request as its cap (its step 0 tests every requested offset). */
#define AM_FB_RPI4_FC_NREQ     6u
#ifdef AM_CORES_FLIP_CAL
#define AM_FB_RPI4_FC_NMAX     AM_FB_RPI4_FC_NREQ
#else
#define AM_FB_RPI4_FC_NMAX     5u
#endif
#define AM_FB_RPI4_FC_NMIN     5u
/* R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): the wide request keeps R0546's six buffers asked, 3,072 virtual rows (ratification D4 (a)); one definition. The sixth buffer is unusable (ADR-0084 A-1, A-2); asking for 3,072 isolates the width as the only change from R0546's measured request. The standard fallback keeps NREQ * H either way. */
#define AM_FB_RPI4_WIDE_ROWS   (AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_REQ_HEIGHT)
/* R0581 (ADR-0058 A6.D5, ADR-0084 D4.1 annotated; spec FH-1.1, FH-5.1): the tall request keeps D4.1's six buffers asked, 6 x 572 = 3,432 virtual rows (the
 * grant, not the code, decides N; N_max is 5 by A-1). */
#define AM_FB_RPI4_TALL_ROWS   (AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_TALL_HEIGHT)
_Static_assert(AM_FB_RPI4_TALL_ROWS == AM_FB_RPI4_FC_NREQ * AM_FB_RPI4_TALL_HEIGHT && AM_FB_RPI4_TALL_ROWS == 3432u, "R0581-PIN: the tall request, 6 x 572 = 3,432 rows (FH-5.1)");
#endif

/*
 * R0564 (ADR-0086 D4, RATIFIED by Francesco 2026-11-17, "R0564: ratifico; tutte a»."; spec 6.2, 6.4): THE DISK MENU'S PANEL. Its
 * constants are spelled once, here (A3.D10's rule; ADR-0086 D4.8). The panel is stored as 8-bit colour indices, one byte a column, its rows
 * stored once and drawn on two framebuffer rows (as Denise's are), double-buffered.
 *
 * R0575 (ADR-0086 Amendment A5, RATIFIED by Francesco 2026-11-29, "a: ratifico, due avvii (Recommended)"; spec menu_frame.txt 1.1, 2.1): THE FRAME.
 * The panel is an opaque rectangle of AM_FB_PANEL_W x AM_FB_PANEL_H framebuffer pixels (640 x 272), centred in the presented rectangle:
 * rows AM_FB_PANEL_TOP .. + H - 1 (machine lines 104..239), columns (pres_cols - W) / 2 .. + W - 1 (16..655 at 672 wide, 0..639 at the 640
 * fallback). From its edge inwards: a BORDER of 2 pixels (palette index AM_FB_PANEL_FRAME, his "a: bianco": the text's colour), a MARGIN of 6
 * pixels (index 0), then the text grid of AM_FB_PANEL_COLS x AM_FB_PANEL_ROWS cells (78 x 16 = 624 x 256 pixels, 8 x 8 glyphs drawn at 1 column x
 * 2 rows a pixel). A stored row is two framebuffer rows, so the panel has AM_FB_PANEL_IDX_H = 136 index rows: 1 border row, 3 margin rows, the
 * 128 index rows of the 16 text rows, 3 margin rows, 1 border row. OWNERSHIP: text row 0 owns index rows 0..11 and text row 15 owns 124..135, every
 * other text row r owns 4 + 8r .. 11 + 8r, so the frame is drawn by the text rows' own draws (fb_panel_draw_row).
 */
#define AM_FB_PANEL_BORDER   2u     /* pixels; a stored row is two framebuffer rows, so one index row on the top and bottom */
#define AM_FB_PANEL_MARGIN   6u     /* pixels between the border and the text grid (his "a: 6 pixel") */
#define AM_FB_PANEL_PAD      (AM_FB_PANEL_BORDER + AM_FB_PANEL_MARGIN)   /* 8: the distance from the panel's edge to the text grid, on every side */
#define AM_FB_PANEL_COLS     78u    /* text columns (cells) */
#define AM_FB_PANEL_CELL_W   8u     /* a glyph is 8 pixels wide */
#define AM_FB_PANEL_ROWS     16u    /* text rows */
#define AM_FB_PANEL_TEXT_W   (AM_FB_PANEL_COLS * AM_FB_PANEL_CELL_W)   /* 624 */
#define AM_FB_PANEL_TEXT_H   256u   /* 16 text rows x 16 framebuffer rows */
#define AM_FB_PANEL_W        (AM_FB_PANEL_TEXT_W + 2u * AM_FB_PANEL_PAD)   /* the presented standard window's width: the panel fits both grants */
#define AM_FB_PANEL_H        (AM_FB_PANEL_TEXT_H + 2u * AM_FB_PANEL_PAD)   /* 272 */
#define AM_FB_PANEL_TOP      120u   /* framebuffer row of the panel's first row: (512 - H) / 2; machine line 44 + 60 = 104 (the 512 frames; R0581: the tall frame's is AM_FB_PANEL_TOP_TALL) */
/* R0581 (ADR-0058 A6.D9 = ADR-0086 A5 amended, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; spec FH-8.2):
 * on the TALL frame the panel is centred in the 572 rows, (572 - H) / 2 = 150: rows 150..421, the SAME machine lines 104..239 (29 + 75 .. 29 + 210) as at
 * 120 on the 512 frame. A literal pin of his ratified number (below). Read only through am_fb_rpi4_panel_top(). */
#define AM_FB_PANEL_TOP_TALL ((AM_FB_RPI4_TALL_HEIGHT - AM_FB_PANEL_H) / 2u)
#define AM_FB_PANEL_IDX_H    (AM_FB_PANEL_H / 2u)   /* index rows (each stored once, drawn on two framebuffer rows): 136 */
#define AM_FB_PANEL_BYTES    (AM_FB_PANEL_W * AM_FB_PANEL_IDX_H)   /* 87,040 */
#define AM_FB_PANEL_TEXT_IDX0 (AM_FB_PANEL_PAD / 2u)   /* 4: the first index row of the text grid (text row 0's own 8 rows start here) */
/* The menu header spells its own grid (AM_DM_COLS 78, AM_DM_ROWS 16, AM_DM_PAGE 10); main.c, which includes both, holds the one place
 * they are tied: _Static_assert(AM_DM_COLS == AM_FB_PANEL_COLS && AM_DM_ROWS == AM_FB_PANEL_ROWS && AM_DM_PAGE == AM_FB_PANEL_ROWS - 6u). (C-11) */
#define AM_FB_PANEL_ROWPX    8u     /* index rows per text row */
/* The "shown" encoding of the latched word panel_top_x (spec 6.2): 0 = hidden (every hand-built struct), shown = TOP ^ this. */
#define AM_FB_PANEL_SHOWN_X  0x80000000u

/* R0564 (ADR-0086 D5.2, Q11 a): Workbench 1.3's four colours as 12-bit RGB, COLOR00..COLOR03. SOURCE: an OBSERVATION, not a manual
 * citation (spec 8, fall-back 2, decided by Francesco 2026-11-17, "A": no ROM Kernel Reference Manual text carrying them was found):
 * releases/R0564_Disk_Menu/docs/gate3/host_observation.md section 1 - Workbench 1.3 (Wb13_1.adf, Kickstart 1.3 Rev 34.005) on the Frozen
 * Reference host model, den_color[0..3] = 05A FFF 002 F80 at the end of every field 524..5999, no deviation. Roles (spec 8): index 0 the
 * panel's background (COLOR00), 1 the text (COLOR01), 2 the separators (COLOR02), 3 the cursor bar (COLOR03, its text in index 0). */
#define AM_FB_PANEL_RGB12  { /* COLOR00 */ 0x05Au, /* COLOR01 */ 0xFFFu, /* COLOR02 */ 0x002u, /* COLOR03 */ 0xF80u }
#define AM_FB_PANEL_BG       0u     /* palette index: background */
#define AM_FB_PANEL_FG       1u     /* palette index: text */
#define AM_FB_PANEL_RULE     2u     /* palette index: a separator */
#define AM_FB_PANEL_BAR      3u     /* palette index: the cursor bar */
#define AM_FB_PANEL_FRAME    AM_FB_PANEL_FG   /* R0575 (A5.1; his "a: bianco"): the border's palette index: the text's colour, no new colour */
/* A text row's attribute, as the menu's composer returns it (AM_DM_ATTR_TEXT/_BAR/_RULE; main.c ties the two by _Static_assert). */
#define AM_FB_PANEL_ATTR_TEXT 0u
#define AM_FB_PANEL_ATTR_BAR  1u
#define AM_FB_PANEL_ATTR_RULE 2u
/* A separator text row: index rows 3 and 4 of its 8 carry the rule (spec 6.5). */
#define AM_FB_PANEL_RULE_IR0 3u
#define AM_FB_PANEL_RULE_IR1 4u

/* R0575 (ADR-0086 A5.2; spec 1.3 (a), (a')): the constants are tied, so that a wrong one does not build. The derived asserts restate the definitions and
 * the LITERAL PINS catch a consistent wrong pair; they are his numbers (a change of one is a revision of A5). The panel's width is the standard window's
 * (AM_FB_RPI4_REQ_WIDTH_STD, 640: R0461 bans the literal), so the panel fits both grants. */
_Static_assert(AM_FB_PANEL_W == AM_FB_PANEL_COLS * AM_FB_PANEL_CELL_W + 2u * AM_FB_PANEL_PAD, "R0575 A5: the panel's width is the text grid plus two pads");
_Static_assert(AM_FB_PANEL_H == AM_FB_PANEL_ROWS * 2u * AM_FB_PANEL_ROWPX + 2u * AM_FB_PANEL_PAD, "R0575 A5: the panel's height is the text grid plus two pads");
_Static_assert((AM_FB_PANEL_H % 2u) == 0u && (AM_FB_PANEL_PAD % 2u) == 0u && (AM_FB_PANEL_BORDER % 2u) == 0u, "R0575 A5: a stored row is two framebuffer rows");
_Static_assert((AM_FB_PANEL_TOP % 2u) == 0u, "R0575 A5: P_TOP is even (the parity of top under LACE)");
_Static_assert(AM_FB_PANEL_TOP + AM_FB_PANEL_H <= AM_FB_RPI4_REQ_HEIGHT, "R0575 A5: the panel lies inside the presented rows");
_Static_assert(AM_FB_PANEL_TOP == (AM_FB_RPI4_REQ_HEIGHT - AM_FB_PANEL_H) / 2u, "R0575 A5: the panel is centred");
_Static_assert(AM_FB_PANEL_TOP / 2u + AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE >= AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE
               && (AM_FB_PANEL_TOP + AM_FB_PANEL_H - 1u) / 2u < AM_CHIPSET_PAL_STD_WINDOW_LINES, "R0575 A5: the panel lies inside the display window (lines 104..239)");
_Static_assert(AM_FB_PANEL_BYTES == AM_FB_PANEL_W * (AM_FB_PANEL_H / 2u), "R0575 A5: the buffer holds H / 2 index rows");
_Static_assert(AM_FB_PANEL_W <= AM_FB_RPI4_REQ_WIDTH_STD, "R0575 A5: the panel fits the fallback grant (the standard window width)");
_Static_assert(AM_FB_PANEL_TEXT_IDX0 == AM_FB_PANEL_PAD / 2u && 2u * (AM_FB_PANEL_TEXT_IDX0 + AM_FB_PANEL_ROWPX) + (AM_FB_PANEL_ROWS - 2u) * AM_FB_PANEL_ROWPX == AM_FB_PANEL_IDX_H,
               "R0575 A5: the ownership of the index rows covers every one exactly once (12 + 14 x 8 + 12)");
_Static_assert(AM_FB_PANEL_W == AM_FB_RPI4_REQ_WIDTH_STD && AM_FB_PANEL_H == 272u && AM_FB_PANEL_TOP == 120u && AM_FB_PANEL_IDX_H == 136u && AM_FB_PANEL_BYTES == 87040u
               && AM_FB_PANEL_COLS == 78u && AM_FB_PANEL_BORDER == 2u && AM_FB_PANEL_MARGIN == 6u && AM_FB_PANEL_FRAME == AM_FB_PANEL_FG,
               "R0575 A5: the literal pins of his numbers (the standard window wide, 272 high, P_TOP 120, 136 index rows, 87,040 B, 78 columns, a 2-pixel white border, a 6-pixel margin)");
/* R0581 (ADR-0058 A6.D9; spec FH-8.2, FH-8.4): the tall frame's panel - the pin of his number, centred, even, inside the frame, and on the same machine lines as
 * the 512 frame's (104..239), inside the frame's presented lines. */
_Static_assert(AM_FB_PANEL_TOP_TALL == 150u, "R0581-PIN: his ratified AM_FB_PANEL_TOP 150 on the tall frame (A6.D9)");
_Static_assert((AM_FB_PANEL_TOP_TALL % 2u) == 0u, "R0581 A6.D9: the tall frame's P_TOP is even (the parity of top under LACE)");
_Static_assert(AM_FB_PANEL_TOP_TALL + AM_FB_PANEL_H <= AM_FB_RPI4_TALL_HEIGHT && AM_FB_PANEL_TOP_TALL == (AM_FB_RPI4_TALL_HEIGHT - AM_FB_PANEL_H) / 2u,
               "R0581 A6.D9: the panel lies inside the tall frame and is centred in it");
_Static_assert(AM_FB_PANEL_TOP_TALL / 2u + AM_FB_RPI4_TALL_FIRST_LINE == AM_FB_PANEL_TOP / 2u + AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE
               && (AM_FB_PANEL_TOP_TALL + AM_FB_PANEL_H - 1u) / 2u + AM_FB_RPI4_TALL_FIRST_LINE == (AM_FB_PANEL_TOP + AM_FB_PANEL_H - 1u) / 2u + AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE
               && (AM_FB_PANEL_TOP_TALL + AM_FB_PANEL_H - 1u) / 2u < AM_FB_RPI4_TALL_LINES,
               "R0581 A6.D9: the panel covers the same machine lines on both frames (104..239), inside the tall frame's lines");
/* R0579 (ADR-0058 A5.D9, ADR-0086 A5 annotated; spec VA-7.2, VA-7.3): the panel stays centred in the presented width by its existing formula, px0 = (cols - W) / 2:
 * on every rung that is the standard window's columns (px0 == the left margin), and the panel never meets the tail or the pad (px0 + W <= the head's columns). */
_Static_assert((AM_FB_RPI4_PRES_PERIODS - AM_FB_PANEL_W) / 2u == AM_FB_RPI4_PRES_MARGIN_PERIODS
               && (AM_FB_RPI4_MID_PERIODS - AM_FB_PANEL_W) / 2u == AM_FB_RPI4_MID_MARGIN_PERIODS
               && (AM_FB_RPI4_REQ_WIDTH_STD - AM_FB_PANEL_W) / 2u == 0u, "R0579 A5.D9: the panel covers the standard window's columns on every rung");
_Static_assert((AM_FB_RPI4_PRES_PERIODS - AM_FB_PANEL_W) / 2u + AM_FB_PANEL_W <= AM_FB_RPI4_LINE_PERIODS - AM_FB_RPI4_PRES_FIRST_PERIOD
               && (AM_FB_RPI4_MID_PERIODS - AM_FB_PANEL_W) / 2u + AM_FB_PANEL_W <= AM_FB_RPI4_LINE_PERIODS - AM_FB_RPI4_MID_FIRST_PERIOD
               && AM_FB_PANEL_W <= AM_FB_RPI4_REQ_WIDTH_STD, "R0579 A5.D9: the panel never meets the tail or the pad (px0 + W <= head on each rung)");

/*
 * The panel's state (spec 6.4). Declared here (C-11: am_fb_rpi4_t holds a pointer to it, and this driver does not depend on the menu
 * header); the object is main.c's (.bss), attached once by am_fb_rpi4_panel_attach. ONE WRITER PER WORD (N-11): [render] members are
 * written only by am_fb_panel_set_row/_render/_show/_hide (called from main.c's ks_menu_step), [latch] members only by
 * am_fb_rpi4_panel_latch, [wiring] members only by am_fb_rpi4_panel_attach. Render and latch are two core-0 contexts in program order.
 */
typedef struct am_fb_panel {
    uint8_t  buf[2][AM_FB_PANEL_BYTES] __attribute__((aligned(64)));   /* 163,840 B: the panel, double-buffered    [render] */
    uint32_t pal[16];                          /* index -> XRGB8888, from AM_FB_PANEL_RGB12 by expand_12_to_xrgb8888 [wiring] */
    char     cell[AM_FB_PANEL_ROWS][AM_FB_PANEL_COLS];   /* the logical text rows now on the panel (1,280 B)      [render] */
    uint8_t  attr[AM_FB_PANEL_ROWS];                      /*                                                      [render] */
#ifdef AM_EXT_DRIVES
    uint8_t  span[AM_FB_PANEL_ROWS][2];        /* R0572 (ADR-0086 A3.5; spec 7.1): per text row, cells [c0, c1) drawn in the bar's colours; (0, 0) none  [render] */
#endif
    uint16_t stale[2];                         /* per buffer, one bit a text row: rows the buffer lacks             [render] */
    uint8_t  want;                             /* the menu is open or inserting                                    [render] */
    uint8_t  fits;                             /* the grant holds the whole panel: width >= px0 + W, height >= TOP + H  [wiring] */
    uint32_t rseq;                             /* renders completed                                                [render] */
    uint32_t mark_seq;                         /* renders that drew a new Inserting row (am_fb_panel_mark)         [render] */
    uint32_t lseq;                             /* `rseq` as of the last latch that swapped                           [latch] */
    uint8_t  back;                             /* the buffer the next render draws into; the other is the latched one   [latch] */
    uint32_t latched_mark;                     /* `mark_seq` as of the latch that carried the Inserting row          [latch] */
    uint8_t  carried;                          /* a latch has carried the Inserting row                              [latch] */
    uint8_t  published_nf;                     /* a later latch point has been reached (the non-flip rule)           [latch] */
    uint64_t row_latch_head;                   /* fb->fc.head at the carrying latch (flip images)                     [latch] */
} am_fb_panel_t;

typedef struct am_fb_rpi4 {
    volatile uint32_t *base;   /* framebuffer base, ARM-visible virtual addr */
    uint32_t pitch;            /* bytes per row, as the firmware returns it  */
    uint32_t width;            /* pixels per row, as granted                 */
    uint32_t height;           /* rows, as granted                           */
    uint32_t depth;            /* bits per pixel, as granted                 */
    int      ready;            /* non-zero once the mailbox sequence succeeded */

    /*
     * R0436 D4 VERIFY diagnostics - the firmware's OWN response words,
     * captured whether the sequence succeeds or fails, so one bare-metal
     * session is conclusive rather than reporting a bare "failed" (main.c
     * prints them). resp_* are g_mbox[1] response codes: 0x80000000 =
     * success, 0x80000001 = "error parsing request buffer" (partial).
     * The base_ and pitch_ fields are the raw allocate-base and pitch
     * output words the firmware wrote back.
     */
    uint32_t resp_combined;    /* one-message attempt: response code       */
    uint32_t base_combined;    /* one-message attempt: raw base word        */
    uint32_t pitch_combined;   /* one-message attempt: raw pitch word       */
    uint32_t resp_cfg;         /* split attempt: config message response    */
    uint32_t resp_alloc;       /* split attempt: allocate message response  */
    uint32_t base_split;       /* split attempt: raw base word              */
    uint32_t pitch_split;      /* split attempt: raw pitch word             */
    int      attempt;          /* which attempt gave a usable FB: 1, 2, 0=none */

    /*
     * R0444 (ADR-0052 D2): the double-buffer + zero-copy-flip state.
     * `virt_height` is the VIRTUAL height the firmware granted (the request
     * is 2x physical, §1.1); `double_buffered` is set only when the grant is
     * >= 2x physical, so the second half is a real back buffer. If the
     * firmware refuses 2x, double_buffered stays 0 and am_fb_rpi4_flip is a
     * no-op - the single-buffer fallback (D2 alternative B, recorded on the
     * UART). `back_parity` is the half fb_on_line draws into (0 = the low
     * half, 1 = the high half at y = height); the governor toggles it at
     * each flip - every field with LACE clear, once per field PAIR under
     * LACE (R0488, ADR-0058 A2.D3 option (b)) - and the flip presents the
     * other half. Single-buffered runs leave
     * back_parity 0 and draw into the one buffer, as before this release.
     */
    uint32_t virt_height;      /* virtual height granted (2x physical wanted) */
    int      double_buffered;  /* non-zero once a real 2x back buffer exists   */
    unsigned back_parity;      /* the half fb_on_line draws into: 0 or 1       */
    uint32_t flip_resp;        /* D4 VERIFY: last set-virtual-offset response  */
    uint32_t flip_yoff;        /* D4 VERIFY: granted y offset read back        */

    /*
     * R0456 (ADR-0052 Amendment A1.1): the half am_fb_rpi4_flip most
     * recently presented (0 or 1; 0 in the single-buffer fallback, which
     * has no offset but still records what it cleaned). am_fb_rpi4_init
     * resets this to 0 to match its own reset of the scan-out to y=0, so
     * the record survives every re-init. main.c's gov_prime reads it to
     * start the NEXT run drawing into the OTHER half - the field-after-
     * prime gap A1.1 closes (the first field after a prime that started
     * on the half already on screen would otherwise present stale data).
     */
    unsigned last_flip_parity;

    /*
     * R0488 (ADR-0058 Amendment A2, RATIFIED 2026-09-23): THE FIELD'S
     * PARITY, handed to the sink once per field by the governor's per-field
     * function (am_fb_rpi4_set_field), read from the timing's flop AFTER
     * the wrap so it names the NEW field (A2.D2). `lace` = BPLCON0's LACE as
     * the timing consulted it at the wrap; `field_parity` = 0 for the long
     * field (LOF = 1, the odd field, the picture's line 1 - AHRM node0074/
     * 005C/0069, F-IP1) and 1 for the short. With `lace` set fb_on_line puts
     * a window line on ONE row, 2*(vpos-44) + field_parity - the weave; with
     * it clear the line is doubled as ADR-0058 D3 says. am_fb_rpi4_init sets
     * both to 0, so a draw path that never calls set_field (the R-PO stage's
     * busy+output, +fb, +fb+audio and the bands stage, which have no
     * governor) presents progressively, exactly as before this release.
     */
    unsigned lace;
    unsigned field_parity;
#ifdef AM_CORES_FLIP
    /*
     * R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.2, D3.8, D4; SPEC 3.3, 3.4, 6.1): THE FLIP CORE'S DRIVER STATE.
     * fc_virt_h is the virtual height the firmware read back (0: it left the word 0 - never taken for a grant); fc_nbuf the buffers the flip
     * core may use (min(N_max, fc_virt_h / height) when that is at least five, else 0: the not-started path, R0543's double buffer above);
     * fc_rerequest is 1 when the 3,072-row request failed in both shapes and today's 1,024 rows were requested instead. fc_on is 1 once
     * am_fb_rpi4_fc_start ran (the started mode): fb_on_line then draws into buffer fc.d - THE DRAW INDEX D of ADR-0084 D4.3, "none of busy,
     * reserved, closing" - and never into back_parity's half; in the not-started mode fc_on is 0 and the draw index is back_parity, toggled as
     * R0543 toggles it. fc is core 0's protocol state of smp_flip_cells.h (D, the closing list, the publication count, cdrop).
     */
    uint32_t fc_virt_h;
    uint32_t fc_nbuf;
    uint32_t fc_rerequest;
    int      fc_on;
    fc0_t    fc;
    /*
     * R0546 Gate 3 part B (ADR-0084 D6.1, D6.4; SPEC 6.1): `mix` and the cut hook. fc_rows_after_marker[b] counts the window rows drawn into
     * buffer b since the last field marker that found b as the draw buffer (fb_on_line increments it for D in the started mode; fb_on_frame
     * zeroes it for D); at a publication fc_mix counts each closing buffer whose counter is above zero - a published frame holding rows of
     * the field after its marker (T2). With the cut at the marker (AM_CORES_FLIP_CUT) the buffer is closed at the marker, so fc_mix is 0 as a
     * consequence of the code path (D6.4). fc_cut_hook / fc_cut_ctx: the hook fb_on_frame calls after zeroing the counter, installed by
     * am_fb_rpi4_set_cut_hook only (main.c's fc_start, after the grant was accepted: D3.2, D6.1); NULL until then.
     */
    uint32_t fc_rows_after_marker[FC_MAXBUF];
    uint64_t fc_mix;
    void   (*fc_cut_hook)(void *);
    void    *fc_cut_ctx;
#endif
    /*
     * R0579 (ADR-0058 A5; spec VA-1.3): margin_periods keeps its name and offset and now means the LEFT margin: 0 (STD), 16 (MID) or
     * AM_FB_RPI4_PRES_MARGIN_PERIODS (WIDE, 72), set only by am_fb_rpi4_init from the GRANTED width; am_fb_rpi4_margin() snaps any other value DOWN.
     * geom_fallback / geom_wide_*: the WIDE request's cause and digits (A5's first rung; A3 called it "the wide request"). The text below is R0550's.
     * R0550 (ADR-0058 Amendment A3, RATIFIED by Francesco 2026-11-02, "R0550 A3: sì; D1 a; D2 a; D3 a; D4 a»"): THE PRESENTED RECTANGLE'S
     * STATE. These fields are placed LAST in the struct, outside the flip block, so that no existing field's offset moves (the object-level
     * identity row of specs/presented_area.md 6). margin_periods: the margin in PERIODS each side: 16 (AM_FB_RPI4_PRES_MARGIN_PERIODS) when the
     * firmware granted a width of at least AM_FB_RPI4_PRES_PERIODS, else 0 -
     * the standard window. ZERO IS TODAY'S RECTANGLE, so every hand-built
     * struct of an earlier release's test (R0461, R0488, R0542, R0546) keeps
     * meaning what it meant. Read only through am_fb_rpi4_margin(); set only
     * by am_fb_rpi4_init, from the GRANTED width. geom_fallback: 0 none, 1 the
     * wide request was refused, 2 the wide grant had fewer than five buffers;
     * set once, by the FIRST cause, never overwritten. geom_wide_*: the wide
     * grant's own readback (width, virtual height, buffers), saved when a
     * second request is decided and before the jump, so the boot line never
     * prints the second pass's digits as "the wide grant"; zero otherwise.
     */
    uint32_t margin_periods;
    uint32_t geom_fallback;
    uint32_t geom_wide_w;
    uint32_t geom_wide_virt_h;
    uint32_t geom_wide_nbuf;
    /*
     * R0564 (ADR-0086 D4.1, D4.3; spec 6.2): THE PANEL'S LATCHED WORDS, placed LAST and outside every #ifdef, so that no existing offset
     * moves and a hand-built zero struct means "no panel" (R0550's rule for margin_periods). panel_top_x: 0 = hidden; shown,
     * AM_FB_PANEL_TOP ^ AM_FB_PANEL_SHOWN_X, so fb_on_line's test is one unsigned compare. panel_buf: the latched buffer (0 or 1). Both are
     * written by am_fb_rpi4_panel_latch only; `panel` is set once at wiring.
     */
    struct am_fb_panel *panel;      /* NULL: no panel attached; set once at wiring */
    uint32_t panel_top_x;           /* LATCHED. 0 = hidden. Shown: AM_FB_PANEL_TOP ^ 0x80000000u. Written by the latch only. */
    uint32_t panel_buf;             /* LATCHED buffer index (0 or 1). Written by the latch only. */
    /* R0564 (ADR-0086 A1.3, A1.4, A1.6; spec revision 3, 6.2): the switch's four pointers, [wiring] (am_fb_rpi4_panel_attach only). */
    am_display_sink_t  *panel_sink;         /* the sink whose on_line member the latch switches; NULL: no switch */
    am_display_line_fn  panel_line_closed;  /* the sink's on_line as am_fb_rpi4_sink built it (fb_on_line, or fb_on_line_c0p) */
    am_display_line_fn  panel_line_open;    /* fb_on_line_panel, or fb_on_line_panel_c0p (probe images) */
    am_display_line_fn  panel_base;         /* the base the panel function draws through: fb_on_line, unbracketed */
    /*
     * R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; spec VA-1.5, VA-5.3): THE LADDER'S SECOND CAUSE,
     * appended LAST (R0550's rule: no existing offset moves; a hand-built zero struct keeps meaning "no second cause"). geom_second: 0 none, 1 the MID
     * request was refused, 2 the MID grant had fewer than five buffers; set once, never overwritten. geom_mid_*: that grant's own readback, saved
     * before the second jump. (geom_fallback and geom_wide_* above keep their meaning: the FIRST cause, the WIDE request's.)
     */
    uint32_t geom_second;
    uint32_t geom_mid_virt_h;
    uint32_t geom_mid_nbuf;
    /*
     * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; spec FH-1.3, FH-1.5,
     * FH-5.4): THE VERTICAL MODE AND THE LADDER'S THIRD CAUSE, appended LAST (R0550's rule: no existing offset moves; a hand-built zero struct means TODAY'S
     * 256-LINE FRAME, so every earlier release's test keeps meaning what it meant). tall: exactly 1 = the TALL frame (lines 29..312 in 572 rows); any
     * other value = the 512 frame (a stray value can only narrow); set only by am_fb_rpi4_init, from the GRANTED height (am_fb_rpi4_tall_for_height);
     * read only through am_fb_rpi4_tall(). geom_tall: 0 none, 1 the tall request refused, 2 the tall grant short of buffers, 3 the tall grant had five
     * buffers but a granted HEIGHT below 572 (SHORTH); set once, never overwritten. geom_tall_virt_h / _nbuf / _h: that grant's own readback, saved
     * before the jump (so the line never prints the second pass's digits as the first).
     */
    uint32_t tall;
    uint32_t geom_tall;
    uint32_t geom_tall_virt_h;
    uint32_t geom_tall_nbuf;
    uint32_t geom_tall_h;
} am_fb_rpi4_t;

/*
 * R0579 (ADR-0058 Amendment A5, RATIFIED by Francesco 2026-12-04, "a: ratifico (Recommended)"; spec VA-1.3, VA-1.4): THE HELPERS, the ONLY places the
 * margin is read. fb_on_line and the two replicas in main.c present the same rectangle through them (R0550's A3.D2 / A3.D10 discipline).
 *   pres_first  the rectangle's first period: 186 (WIDE), 242 (MID), 258 (STD)
 *   pres_cols   its columns, BY TABLE (not 640 + 2 x margin: the WIDE rectangle need not be symmetric): 784, 672, 640
 *   write_end   min(first + cols, the manual's first blanked period 938): 938, 914, 898
 *   head_cols   the columns from the row's own periods first..907: 722, 666, 640
 *   tail_cols   the columns from the NEXT row's periods 0..tail-1: 30, 6, 0
 *   pad_cols    the columns at or past period 938, written by no sink (black from the boot clear): 32, 0, 0
 *   copy_*      the presentation log's declared copy range (ADR-0072 A1.D3 as annotated by A5.D8): (0, 908, 257 lines) with a tail, else (first, cols, 256)
 */
static inline uint32_t am_fb_rpi4_margin(const am_fb_rpi4_t *fb)
{
    /* a field out of range, from a corrupt struct, is snapped DOWN to the largest legal value not above it: it can never widen the crop beyond what it names */
    return (fb->margin_periods >= AM_FB_RPI4_PRES_MARGIN_PERIODS) ? AM_FB_RPI4_PRES_MARGIN_PERIODS
         : (fb->margin_periods >= AM_FB_RPI4_MID_MARGIN_PERIODS) ? AM_FB_RPI4_MID_MARGIN_PERIODS : 0u;
}
static inline uint32_t am_fb_rpi4_pres_first(const am_fb_rpi4_t *fb)
{
    return AM_CHIPSET_PAL_STD_WINDOW_FIRST_PERIOD - am_fb_rpi4_margin(fb);
}
static inline uint32_t am_fb_rpi4_pres_cols(const am_fb_rpi4_t *fb)
{
    uint32_t m = am_fb_rpi4_margin(fb);

    return (m == AM_FB_RPI4_PRES_MARGIN_PERIODS) ? AM_FB_RPI4_PRES_PERIODS
         : (m == AM_FB_RPI4_MID_MARGIN_PERIODS) ? AM_FB_RPI4_MID_PERIODS : AM_CHIPSET_PAL_STD_WINDOW_PERIODS;
}
static inline uint32_t am_fb_rpi4_write_end(const am_fb_rpi4_t *fb)
{
    uint32_t end = am_fb_rpi4_pres_first(fb) + am_fb_rpi4_pres_cols(fb);

    return (end < AM_FB_RPI4_BLANK_START_PERIOD) ? end : AM_FB_RPI4_BLANK_START_PERIOD;
}
static inline uint32_t am_fb_rpi4_head_cols(const am_fb_rpi4_t *fb)
{
    uint32_t end = am_fb_rpi4_write_end(fb);

    return ((end < AM_FB_RPI4_LINE_PERIODS) ? end : AM_FB_RPI4_LINE_PERIODS) - am_fb_rpi4_pres_first(fb);
}
static inline uint32_t am_fb_rpi4_tail_cols(const am_fb_rpi4_t *fb)
{
    uint32_t end = am_fb_rpi4_write_end(fb);

    return (end > AM_FB_RPI4_LINE_PERIODS) ? end - AM_FB_RPI4_LINE_PERIODS : 0u;
}
static inline uint32_t am_fb_rpi4_pad_cols(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_pres_first(fb) + am_fb_rpi4_pres_cols(fb) - am_fb_rpi4_write_end(fb);
}
static inline uint32_t am_fb_rpi4_copy_first(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_tail_cols(fb) ? 0u : am_fb_rpi4_pres_first(fb);
}
static inline uint32_t am_fb_rpi4_copy_periods(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_tail_cols(fb) ? AM_FB_RPI4_LINE_PERIODS : am_fb_rpi4_pres_cols(fb);
}
/*
 * R0581 (ADR-0058 Amendment A6, RATIFIED by Francesco 2026-12-06, "a: ratifico; Q-1 (b) alleggerisci; Q-2 compila (Recommended)"; spec FH-1.4, FH-3.5): THE
 * VERTICAL HELPERS, the ONLY places the vertical mode is read (fb_on_line, fb_on_line_panel and both replicas in main.c present through them):
 *   tall             fb->tall == 1 (any other value is the 512 frame)
 *   first_line       29 (tall) / 44: the frame's first presented line
 *   lines            284 (tall) / 256: its presented lines
 *   copy_first_line  the presentation log's first declared line = first_line
 *   copy_lines       284 (tall: no row past the field's last line supplies a tail) / 257 with a tail, else 256 (R0579's)
 *   panel_top        150 (tall) / 120: the F12 panel's first row
 *   clean_rows       the per-field clean's rows: 2 x 284 = 568 on the tall frame (never the black rows 568.. nor a taller grant's rows; ADR-0052 A1.x and
 *                    ADR-0084 D4.7 amended by A6.D4), height on the 512 frames (unchanged)
 */
static inline uint32_t am_fb_rpi4_tall(const am_fb_rpi4_t *fb)
{
    return (fb->tall == 1u) ? 1u : 0u;
}
static inline uint32_t am_fb_rpi4_first_line(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_tall(fb) ? AM_FB_RPI4_TALL_FIRST_LINE : AM_CHIPSET_PAL_STD_WINDOW_FIRST_LINE;
}
static inline uint32_t am_fb_rpi4_lines(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_tall(fb) ? AM_FB_RPI4_TALL_LINES : AM_CHIPSET_PAL_STD_WINDOW_LINES;
}
static inline uint32_t am_fb_rpi4_copy_first_line(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_first_line(fb);
}
static inline uint32_t am_fb_rpi4_copy_lines(const am_fb_rpi4_t *fb)
{
    /* R0581 (FH-1.4): one case added to R0579's function - the tall frame has no row past its last line to supply a tail */
    return am_fb_rpi4_tall(fb) ? AM_FB_RPI4_TALL_LINES : AM_CHIPSET_PAL_STD_WINDOW_LINES + (am_fb_rpi4_tail_cols(fb) ? 1u : 0u);
}
static inline uint32_t am_fb_rpi4_panel_top(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_tall(fb) ? AM_FB_PANEL_TOP_TALL : AM_FB_PANEL_TOP;
}
static inline uint32_t am_fb_rpi4_clean_rows(const am_fb_rpi4_t *fb)
{
    return am_fb_rpi4_tall(fb) ? 2u * AM_FB_RPI4_TALL_LINES : fb->height;
}
/* The vertical mode the GRANTED height allows (FH-1.3, FH-1.4): the tall frame when the grant holds its 572 rows. Pure. */
unsigned am_fb_rpi4_tall_for_height(uint32_t granted_h);
/* The height of the request of rung 3 (the tall one, 572) or of rungs 2 / 1 / 0 (512): used by put_config_tags AND as the default of a zero height
 * readback (R0550 Gate 2 C3's lesson), so the two cannot disagree. Pure. */
uint32_t am_fb_rpi4_req_height(unsigned rung);

/* The margin the GRANTED width allows (A5.D5, spec VA-1.4, VA-5.4): the WIDE margin when the grant holds the WIDE rectangle, 16 when it holds the MID one,
 * else 0. Pure. */
unsigned am_fb_rpi4_margin_for_width(uint32_t granted_w);
/* The width of the request of rung 2 / 1 / 0 (WIDE, MID, STD): used by put_config_tags AND as the default of a zero width readback (R0550 Gate 2 C3),
 * so the two cannot disagree. Pure. R0581 (FH-1.4): rung 3 (the tall request) is 784 wide as well. */
uint32_t am_fb_rpi4_req_width(unsigned rung);
#ifdef AM_CORES_FLIP
/* The events that decide a second request (A3.D5). R0581 (ADR-0058 A6.D5; spec FH-5.2, MA-5): SHORTH, a rung-3 grant with five or more buffers whose
 * granted HEIGHT is below 572 - tested by init at rung 3 only, after the readback. */
#define AM_FB_EV_REFUSED    1
#define AM_FB_EV_UNDERGRANT 2
#define AM_FB_EV_SHORTH     3
/*
 * R0579 (ADR-0058 A5.D5; spec VA-5.1): the ladder's table as a function, no mailbox, no state (A3.D5's, one rung longer). `rung` (2 WIDE, 1 MID,
 * 0 STD) and `virt_rows` are the request just made; `ev` is AM_FB_EV_REFUSED (both mailbox shapes failed) or AM_FB_EV_UNDERGRANT (granted below five
 * buffers, a readback of 0 included). Returns 1 with the next request in *rung_out / *rows_out, or 0 when the ladder is exhausted:
 * (2, WIDE_ROWS) + either -> (1, WIDE_ROWS) [new]; (1, WIDE_ROWS) + either -> (0, NREQ*H) [A3.D5's rows]; (0, NREQ*H) + REFUSED -> (0, 2*H)
 * [ADR-0084 D3.8 row 1]; (0, NREQ*H) + UNDERGRANT -> 0 [row 2]; (0, 2*H) + anything -> 0; anything else -> 0. At most four requests a boot.
 * R0581 (ADR-0058 A6.D5, RATIFIED 2026-12-06; spec FH-5.2): one row ahead of them - (3, TALL_ROWS) + REFUSED, UNDERGRANT or SHORTH -> (2, WIDE_ROWS), today's
 * 784 x 512 frame (his 3 a: "resta 256 righe"); SHORTH in any other cell -> 0. At most FIVE requests a boot.
 */
int am_fb_rpi4_request_next(unsigned rung, uint32_t virt_rows, int ev, unsigned *rung_out, uint32_t *rows_out);
#endif
/*
 * R0579 (ADR-0058 A5.D5; spec VA-6.1, VA-6.2): prints the boot line `[R0579] presented area: ...` (A3's `[R0550]` line is retired) through two
 * callbacks (main.c passes uart0_puts and its decimal printer; the host test passes capturing functions). The only place its text exists. No
 * mailbox, no state. The form is chosen from the margin and the causes init recorded, not from geom_fallback alone; the rectangle's numbers are
 * printed from the constants that define it, THE GRANT'S NUMBERS (width, pitch, virt_h, buffers) FROM THE STRUCT, in every form.
 * R0581 (ADR-0058 A6.D5; spec FH-6.1, FH-6.2): the prefix is `[R0581] presented area: ` (R0579's is retired with the code that printed it); the TALL form
 * when the frame is tall at the WIDE margin; the fell-back forms carry the tall request's cause in front; every form carries the grant's width, HEIGHT and
 * pitch from the struct.
 */
void am_fb_rpi4_geom_print(const am_fb_rpi4_t *fb, void (*puts)(const char *), void (*putu)(uint32_t));

/*
 * Runs the VideoCore mailbox framebuffer allocate/configure sequence and
 * fills `fb`. Returns 0 on success (fb->ready set); non-zero on a mailbox
 * failure (2), an implausible base/pitch response (3), or - R0456,
 * ADR-0052 Amendment A1.1 - a returned bus address whose alias bits are
 * not the datasheet's uncached range (bus>>30 != 3, code 4; the raw word
 * stays in fb->base_combined/base_split for the caller to print). On
 * success this ALSO, by construction (A1.2): zeroes and cleans the WHOLE
 * allocation (both halves when double-buffered) so no stage can ever
 * present another stage's pixels or an uninitialised byte, deriving the
 * cache-clean stride from CTR_EL0.DminLine; and resets the scan-out to
 * y=0 and fb->last_flip_parity to 0 to match, every time it runs.
 * Idempotent enough to call once at boot, or again per stage. No
 * allocation; `fb` is caller-owned static storage (ADR-0016 C10, the
 * target's no-heap rule).
 */
int am_fb_rpi4_init(am_fb_rpi4_t *fb);

/*
 * The HAL display sink backed by `fb`. on_line draws one line; on_frame
 * is a no-op in this release (single-buffered, ADR-0044 D3). `fb` must
 * outlive the returned sink and should be am_fb_rpi4_init'd first; if it
 * is not ready the callbacks are safe no-ops.
 */
am_display_sink_t am_fb_rpi4_sink(am_fb_rpi4_t *fb);

/*
 * R0444 (ADR-0052 D2), extended by R0456 (ADR-0052 Amendment A1.1):
 * present the field - or, under LACE, the woven PAIR the half holds
 * (R0488, ADR-0058 A2.D3 option (b): the flip's unit is the half, one
 * field or two). FIRST, before any early return, cleans the `parity`
 * half (or the one buffer in the single-buffer fallback) out of the ARM
 * D-cache to RAM - keyed on the `parity` ARGUMENT, never on
 * fb->back_parity, so every caller is correct by construction. THEN, and
 * only when double-buffered, issues one VideoCore "set virtual offset"
 * mailbox request (tag 0x00048009) to move the GPU's scan-out base to
 * y = parity * height. No CPU copy of PIXEL data either way (the D2
 * zero-copy property survives), but the clean's own cost means the flip
 * is no longer an O(1) present - it is measured (A1.3). The granted
 * offset is read back into fb->flip_yoff (the source requires the
 * response to be checked). Records the presented half in
 * fb->last_flip_parity either way, so the next gov_prime (main.c) starts
 * drawing into the OTHER half. No mailbox traffic in the single-buffer
 * fallback - it presents by continuous scan-out, as before this release.
 * `parity` selects which half to display (0 = low half, 1 = high half at
 * y = height). No-op (no clean, no record) if `fb` is NULL or not ready.
 */
void am_fb_rpi4_flip(am_fb_rpi4_t *fb, unsigned parity);

#ifdef AMINDS_KICKSTART
/*
 * R0592 (ADR-0097 D6, KS-8.3; RATIFIED by Francesco 2026-12-15): THE STOP SCREEN of a refused Kickstart ROM: the Aminds logo and `nlines` lines of text
 * (line_accent[i] != 0 marks the headline; may be NULL), drawn before any machine exists and presented through am_fb_rpi4_flip (or flush in the
 * single-buffer fallback). See the definition in am_fb_rpi4.c and the pure drawing in src/hal/am_stop_screen.h. It is a new CALLER of the flip's
 * mailbox call, registered in tests/check_flip_mbox.sh (P2_API) with its one caller in main.c.
 */
void am_fb_rpi4_stop_screen(am_fb_rpi4_t *fb, const char *const *lines, const uint8_t *line_accent, unsigned nlines);
#endif

/* R0510-B Gate 0 probe: one "set vsync" mailbox call (tag 0x0004800E); returns the response code word. */
uint32_t am_fb_rpi4_set_vsync_once(uint32_t *value_out);

/*
 * R0488 (ADR-0058 A2.D2): tell the sink which field is about to be drawn.
 * `lace` is the timing's LACE flop as consulted at the wrap, `lof` its
 * long-frame flop AFTER the wrap (1 = the long field). Called once per
 * field by the governor before that field's window lines arrive; the
 * window is lines 44..299, so the boundary read falls within one step of
 * vpos 0 (C-IP2's one-step exposure). No-op if `fb` is NULL.
 */
void am_fb_rpi4_set_field(am_fb_rpi4_t *fb, unsigned lace, unsigned lof);

/*
 * R0447 (boot 10): a hook the driver calls while it SPINS on the mailbox
 * (waiting for room, waiting for the reply). The flip's round-trip blocks
 * the core for longer than the PWM FIFO drains in - then believed 144 us,
 * and MEASURED by R0454's D8.10 VERIFY on 2026-09-12 as 64 words = 32
 * pairs, 568 us against ~577 us predicted (ADR-0056 R-AD3, discharged).
 * The observation is unaffected: the flip's round-trip was heard, and a
 * wait long enough to empty 32 pairs is longer still - which boot 9 heard as
 * crackles on every field with the flip and on none without it; with the
 * audio drain installed here the wait feeds the FIFO exactly as the
 * governor's throttle wait does since boot 3. The driver knows nothing of
 * audio - it runs whatever is installed, or nothing. NULL uninstalls.
 */
void am_fb_rpi4_set_wait_hook(void (*hook)(void *), void *ctx);

/*
 * Clean the drawn framebuffer out of the ARM D-cache so the GPU scans out
 * every written pixel (D4 coherency VERIFY). Call after drawing when the
 * framebuffer is mapped cacheable. Cleans only the CURRENT back buffer's
 * half (height * pitch from the back base, R0444 §1.3), not the whole 2x
 * allocation. No-op if the framebuffer is not ready. This is the R0436
 * bands stage's OWN one-shot clean - that stage never flips, so this
 * explicit flush stays its only clean (R0456, ADR-0052 Amendment A1.2). A
 * CONTINUOUSLY presented display's coherency is am_fb_rpi4_flip's job,
 * every present (A1.1); this function is not part of that path.
 */
void am_fb_rpi4_flush(const am_fb_rpi4_t *fb);

/*
 * R-PO diagnostics: the SoC's own core temperature (milli-degrees C) and
 * throttle flags (get-throttled: bit1 ARM-freq-capped, bit2 currently
 * throttled, bit3 soft-temp-limit; bits 16-19 = occurred-since-boot).
 * Returns non-zero on success. The primary-source thermal answer.
 */
int am_fb_rpi4_query_health(uint32_t *out_temp_mC, uint32_t *out_throttled);

/*
 * R0454 (ADR-0056 D1): the firmware's usable-DMA-channel mask (property tag
 * 0x00060001, bits 0-15 = channels 0-15, 1 = usable). One mailbox round
 * trip through this driver's single message buffer, so the CALLER orders it:
 * once per boot, after am_fb_rpi4_init, never concurrently with another
 * message. Returns 1 and *out_mask on success, 0 on a mailbox failure.
 */
int am_fb_rpi4_query_dma_mask(uint32_t *out_mask);

/*
 * R0463 (ADR-0059 D2, D7.3, D7.4): the storage path's mailbox read-backs.
 * They live here because this file owns the mailbox's ONE message buffer
 * (ADR-0059 D2: "The storage driver's mailbox queries are exported from that
 * file, as the health and DMA-mask queries are, and are called in sequence"),
 * and the EMMC2 block device itself makes no mailbox call at all (spec §1.1).
 *
 * All four are READ-ONLY: the clock is "read back, not set" and the power
 * device is "read back as a diagnostic and never set" (ADR-0059 D2). The
 * CALLER orders them, once per boot, after am_fb_rpi4_init and never
 * concurrently with another message. Each returns 1 and its output on
 * success, 0 on a mailbox failure.
 */
int am_fb_rpi4_query_firmware_revision(uint32_t *out_revision);
int am_fb_rpi4_query_power_state(uint32_t device_id, uint32_t *out_state);
int am_fb_rpi4_query_clock_rate(uint32_t clock_id, uint32_t *out_hz);
int am_fb_rpi4_query_clock_rate_measured(uint32_t clock_id, uint32_t *out_hz);
#if defined(AM_USB_PROBE) || defined(AM_CORES_USB)    /* R0568 (ADR-0090 Amends row 9): the probe or the USB host (usb0_prop) */
/*
 * R0567 (ADR-0089 D6.3, D6.7; RATIFIED by Francesco 2026-11-23, "a: ratifico (D1 a) (Recommended)"; spec 5.2): the USB board probe's
 * one-word property call - tag, request word, one u32 in - through this driver's one transport. Posts [tag, 4, req_word, value_in] and
 * the end tag; copies the overall code (word 1), the tag's third word (word 4) and the value (word 5) out WHETHER OR NOT the firmware
 * reported success. Returns 0 only if the transport refused (the flip core's guard), else 1. Its one caller is usb_probe.c's usbp_prop
 * (tests/check_flip_mbox.sh M2, M9). Compiled only in the probe image.
 */
int am_fb_rpi4_probe_property(uint32_t tag, uint32_t req_word, uint32_t value_in,
                              uint32_t *out_code, uint32_t *out_tag_word, uint32_t *out_value);
#endif

#ifdef AM_CORES_FLIP
/*
 * R0546 (ADR-0084, RATIFIED by Francesco 2026-10-15, "R0546 A-Q1 sì a tutti i gruppi; A-Q4 b; A-Q5 b; A-Q6 b"), D3.2, D3.3, D4.3, D4.7; SPEC 3.3, 4.3, 6.1): the flip core's accessors.
 *
 * g_fb_mbox_closed: set by core 0's fc_start (main.c) immediately before the release-store of ctl.start; from then on core 2 owns the property
 * mailbox, and this driver's transport refuses every call: it prints `WARNING flip-mbox: core 0 call after the handover` once and returns
 * failure without touching the mailbox. Never cleared (teardown does not reopen it, D3.8).
 *
 * am_fb_rpi4_fc_shown: the buffer the screen shows, from the CHECKED ECHO of the last "set virtual offset" this driver posted (Gate 2
 * attempt 5, C-B5): flip_yoff / height when flip_resp is the success code, flip_yoff is a whole number of buffers and the index is below
 * fc_nbuf; 0 otherwise. Never from last_flip_parity, which fb_post_virt_offset records whether or not the echo matched.
 *
 * am_fb_rpi4_fc_start: enters the started mode with `shown` on the screen: fc.d = the lowest index other than `shown`, the closing list empty,
 * no publication yet, fc.nbuf = fc_nbuf, fc_on = 1. No mailbox.
 *
 * am_fb_rpi4_fc_publish_closing: publishes each closing buffer in order (fc0_publish: the slots, then a release-store of head per buffer), stamped with
 * the counter after one dsb sy. Core 0's only publication path. No mailbox. R0582 (ADR-0084 Amendment A-4.D1, RATIFIED by Francesco 2026-12-07, "a: ratifico
 * (Recommended)"; L1): it CLEANS NOTHING - the flip worker on core 2 cleans the newest publication before posting it (was: R0546's clean of each closing
 * buffer, D4.7, with the cut no wait hook).
 *
 * am_fb_rpi4_clean_stride (R0582, CC-7.1 [r2, N-2]): the clean's line in bytes (CTR_EL0.DminLine's, read at init; 64 before the first init), for main.c's
 * fc_start to fill ctl.clean_stride. No mailbox.
 */
extern volatile int g_fb_mbox_closed;
uint32_t am_fb_rpi4_fc_shown(const am_fb_rpi4_t *fb);
void am_fb_rpi4_fc_start(am_fb_rpi4_t *fb, uint32_t shown);
void am_fb_rpi4_fc_publish_closing(am_fb_rpi4_t *fb, fc_pub_t *P);
uint32_t am_fb_rpi4_clean_stride(void);
/*
 * am_fb_rpi4_set_cut_hook (R0546 Gate 3 part B, ADR-0084 D6.1; SPEC 6.1): installs the function fb_on_frame calls at each field marker (after
 * the hash tap and after zeroing D's fc_rows_after_marker counter), with its context; NULL removes it. Compiled only with AM_CORES_FLIP_CUT,
 * called only by main.c's fc_start once the flip core is started (tests/check_flip_mbox.sh M8). No mailbox.
 */
#ifdef AM_CORES_FLIP_CUT
void am_fb_rpi4_set_cut_hook(am_fb_rpi4_t *fb, void (*fn)(void *), void *ctx);
#endif
#endif

#ifdef AMINDS_DISK_MENU
/*
 * R0564 (ADR-0086 D4; spec 6.4, 6.5): the panel's functions.
 *
 * am_fb_rpi4_panel_attach (wiring, after am_fb_rpi4_init and after the sink is filled): sets fb->panel, p->pal (16 entries; 4..15 equal
 * index 0) and p->fits, from the granted geometry, and the switch's four pointers (A1.3): the sink, its on_line as built, the panel's line
 * function, and the base (fb_on_line); p is left with nothing to show.
 *
 * am_fb_rpi4_panel_latch (core 0; at the presentation unit's start, ks_cut or gov_present_gated, ADR-0086 D4.3): if a render completed
 * since the last latch it swaps the buffers; then writes the two latched words (panel_top_x, panel_buf) and THE SWITCH, the sink's on_line
 * member (the panel's line function when shown, else the sink's own; ADR-0086 A1.3); and, in the Inserting flow only,
 * records the carrying latch (latched_mark, carried, published_nf, row_latch_head: one load of core 0's own fc.head). No load of a core-2
 * cell, no clean, no mailbox, no UART, no wait, no write to a machine object.
 *
 * am_fb_rpi4_panel_row_published (pure core-0 reads): 1 once a frame drawn with the latest Inserting row has been published: flip started,
 * fc.head advanced by 2 since the carrying latch; otherwise a latch point later than the carrying one reached. A field late, never early
 * (but see R-DM-STOPFRAME's not-started calibrated-vsync clause, N-7).
 *
 * am_fb_panel_set_row: the logical text row; marks it stale in both buffers if it differs. am_fb_panel_render: draws the back buffer's
 * stale rows (every row changed since that buffer was last drawn), clears its mask, rseq++ if it drew; returns the text rows drawn.
 * am_fb_panel_show: at open, both masks full, cell[] cleared, want = 1. am_fb_panel_hide: want = 0 (no erase).
 */
void     am_fb_rpi4_panel_attach(am_fb_rpi4_t *fb, am_fb_panel_t *p, am_display_sink_t *sink);
void     am_fb_rpi4_panel_latch(am_fb_rpi4_t *fb);
int      am_fb_rpi4_panel_row_published(const am_fb_rpi4_t *fb);
void     am_fb_panel_set_row(am_fb_panel_t *p, unsigned text_row, const char cells[AM_FB_PANEL_COLS], unsigned attr);
#ifdef AM_EXT_DRIVES
/* R0572 (ADR-0086 A3.5; spec 7.1): the same with a span, cells [c0, c1) drawn with ink index 0 on paper index 3; a row whose cells, attribute OR span differ
 * is stale in both buffers. am_fb_panel_set_row is this with the span (0, 0). */
void     am_fb_panel_set_row_span(am_fb_panel_t *p, unsigned text_row, const char cells[AM_FB_PANEL_COLS], unsigned attr, unsigned c0, unsigned c1);
#endif
unsigned am_fb_panel_render(am_fb_panel_t *p);
void     am_fb_panel_show(am_fb_panel_t *p);
void     am_fb_panel_hide(am_fb_panel_t *p);
void     am_fb_panel_mark(am_fb_panel_t *p);   /* a render drew a new Inserting row: mark_seq++ (spec revision 3, 6.5) */
#endif

#endif /* AMINDS_HAL_RPI4_AM_FB_RPI4_H */
