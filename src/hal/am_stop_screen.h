/*
 * am_stop_screen.h - R0592 (ADR-0097 D6, RATIFIED by Francesco 2026-12-15; spec KS-8.3, KS-8.4): THE PURE PART OF THE STOP SCREEN. The Aminds logo
 * (am_splash_logo) and the lines of text of one refusal (at most AM_KSROM_MAX_LINES, am_kickstart_rom.h) in the project font (am_menu_font) at 2x, drawn into one half of a framebuffer
 * given as numbers: base, pitch, width, height and the half's parity. It calls no hardware, no mailbox and no cache operation; the board's entry
 * point, am_fb_rpi4_stop_screen (am_fb_rpi4.c), chooses the half and presents it. A pure unit so that the geometry - the point of the screen - is
 * host-tested over every grant the images use (AT-5).
 *
 * THE GEOMETRY (KS-8.3), all read from the grant as given, never from the request constants: the half [parity * height, (parity + 1) * height) rows is
 * filled with the screen colour; the logo (450 x 120) is centred horizontally (x0 = (width - 450) / 2) with its top at height / 8; the text lines
 * are drawn below it, each glyph an 8 x 8 cell replicated to 16 x 16, left-aligned on a column centred as a block (x = (width - 16 * the longest line's
 * length) / 2), line pitch 24 rows, the first line 32 rows under the logo; every pixel is clipped to the width and to the height; a line is never
 * wrapped. Every row address is base + row * pitch (the pitch is the firmware's and may exceed 4 * width). Colours (XRGB8888): screen $002, text
 * $EEF, the headline (line_accent != 0) $E46.
 */
#ifndef AMINDS_AM_STOP_SCREEN_H
#define AMINDS_AM_STOP_SCREEN_H

#include <stdint.h>

#define AM_STOP_SCREEN_COLOUR_BG    0x00000022u   /* $002 */
#define AM_STOP_SCREEN_COLOUR_TEXT  0x00EEEEFFu   /* $EEF */
#define AM_STOP_SCREEN_COLOUR_HEAD  0x00EE4466u   /* $E46, plane 3 of the logo */
#define AM_STOP_SCREEN_CELL         16u           /* an 8 x 8 glyph at 2x */
#define AM_STOP_SCREEN_LINE_PITCH   24u
#define AM_STOP_SCREEN_GAP          32u           /* rows between the logo's bottom and the first line's top */

/* The geometry, from the grant's own numbers (KS-8.3). */
uint32_t am_stop_screen_top(uint32_t height);                          /* the logo's first row: height / 8 */
uint32_t am_stop_screen_text_row(uint32_t height, unsigned line);      /* the first row of text line `line` */
uint32_t am_stop_screen_logo_x(uint32_t width);                        /* the logo's first column: (width - 450) / 2, or 0 when narrower */
uint32_t am_stop_screen_text_x(uint32_t width, uint32_t longest);      /* the text block's first column; longest in characters */

/*
 * Draw into the half `parity` (0 or 1; the single-buffer fallback passes 0 and has only the one buffer). `lines` are NUL-terminated ASCII, `line_accent`
 * may be NULL (none accented). Every pixel is clipped to [0, width) x [0, height) of the half: nothing outside the half is written.
 */
void am_stop_screen_render(volatile uint32_t *base, uint32_t pitch, uint32_t width, uint32_t height, unsigned parity,
                           const char *const *lines, const uint8_t *line_accent, unsigned nlines);

#endif /* AMINDS_AM_STOP_SCREEN_H */
