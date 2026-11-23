/*
 * am_mouse_report.h - USB HID boot MOUSE report -> Amiga pointing events.
 *
 * R0473, against ADR-0034 Amendment A1 revision 8 (RATIFIED 2026-09-19).
 * The sibling of am_hid_report.h, and here for the same reason that file
 * exists: R0424 left its report conversion inside main.c, the one file
 * this project cannot host-test, so the device enumerated, sent STATUS,
 * and could never send a keystroke. Every piece of logic this release
 * adds is therefore in a host-testable module; what stays in main.c is
 * the call.
 *
 * THE LAYOUT, and where it comes from. No USB HID specification exists
 * in this repository, so the citation is to the implementation this
 * firmware actually compiles against - TinyUSB's
 * src/class/hid/hid.h:293-301, "Standard HID Boot Protocol Mouse
 * Report":
 *
 *     uint8_t buttons;   int8_t x;   int8_t y;   int8_t wheel;   int8_t pan;
 *
 * FIVE bytes, not the classic three. A device may send 3, 4 or 5, so a
 * SHORT report is honoured rather than rejected - a parser demanding
 * five would silently drop every mouse that sends three, which is most
 * cheap mice. The keyboard side already works this way.
 *
 * wheel and pan are read and DISCARDED: the OCS controller port has no
 * scroll axis. Said plainly so a later reader does not "fix" it.
 */
#ifndef AM_MOUSE_REPORT_H
#define AM_MOUSE_REPORT_H

#include "aminds/am_packet.h"
#include <stdint.h>
#include <stdbool.h>

#define AM_MOUSE_REPORT_MIN_LEN 3u   /* buttons, x, y - the usable part */

/* The boot report's button bits (TinyUSB hid.h, MOUSE_BUTTON_*). They
 * happen to equal the contract's PTR_BTN bits 0/1/2, which is why the
 * mapping below is an identity and is stated rather than computed. */
#define AM_MOUSE_BUTTON_LEFT   0x01u
#define AM_MOUSE_BUTTON_RIGHT  0x02u
#define AM_MOUSE_BUTTON_MIDDLE 0x04u
#define AM_MOUSE_BUTTON_MASK   0x07u

/*
 * THE DEFAULT CPI - a DECLARED CONVENTION, not a measurement, and the
 * one A1.5 carried into this release's Gate 1 to settle.
 *
 * A boot-protocol mouse never states its resolution: the report carries
 * displacements and no resolution field, so the value cannot be
 * discovered, only chosen. 1000 is the common modern optical default. A
 * 400-CPI device will feel 2.5x fast and a 1600-CPI one 1.6x slow, and
 * BOTH REMAIN USABLE, because this is a scale and not a correctness
 * property. Owner: Francesco; trigger: a pointer that feels wrong on his
 * own mouse - one constant changes it - or a later release that reads
 * the HID report DESCRIPTOR to recover the true resolution.
 */
#define AM_MOUSE_DEFAULT_CPI 1000u

/* Amiga quadrature resolution: 200 count pulses per inch (node0181,
 * node010A). The one number in this file that IS sourced. */
#define AM_MOUSE_AMIGA_CPI 200u

typedef struct am_mouse_report {
    uint8_t  buttons;        /* the previous button mask, for edges */
    int32_t  acc_x;          /* the CPI residual, in Amiga counts x cpi */
    int32_t  acc_y;
    uint16_t cpi;            /* the assumed resolution; see above */
    bool     have_previous;
} am_mouse_report_t;

/* One packet's worth of output: a contract TYPE and its ARG. */
typedef void (*am_mouse_out_fn)(void *ctx, uint8_t type, uint8_t arg);

void am_mouse_report_init(am_mouse_report_t *r);

/*
 * Feed one boot mouse report. Emits, through `out`, at most three events:
 *
 *   1. AM_PKT_PTR_BTN, only when the button mask CHANGED
 *   2. AM_PKT_PTR_DX,  only when the converted value is non-zero
 *   3. AM_PKT_PTR_DY,  same
 *
 * BUTTONS BEFORE MOTION, and it matters for the reason the keyboard's
 * ordering matters: a click is a state at a position, so presenting the
 * state first means the Pi's model never sees a button land where the
 * pointer has already left.
 *
 * `len` below AM_MOUSE_REPORT_MIN_LEN is ignored entirely rather than
 * partly parsed: two bytes cannot carry a displacement pair, and half a
 * sample is worse than none.
 */
void am_mouse_report_feed(am_mouse_report_t *r,
                          const uint8_t *report, uint16_t len,
                          am_mouse_out_fn out, void *ctx);

/*
 * The unconditional report floor (A1.2(16)): while a device is attached
 * the firmware sends a sample at least every 8 ms, moving or still,
 * because the Pi's gap rule and its button recovery both need samples
 * to arrive when nothing moves. This entry emits the CURRENT button
 * state - no motion is ever synthesised - and is called from the main
 * loop, never from a USB callback.
 */
void am_mouse_report_floor(am_mouse_report_t *r, am_mouse_out_fn out, void *ctx);

#endif /* AM_MOUSE_REPORT_H */
