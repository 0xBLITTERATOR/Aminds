/*
 * am_hid_report.h - USB HID boot keyboard report -> Amiga key EDGES.
 *
 * WHY THIS FILE EXISTS. R0424 shipped `main.c` as an explicit skeleton:
 * the report-diff logic lived in its comments, so the firmware built,
 * enumerated and sent STATUS, and never sent a single keystroke. The
 * logic was in the one file the project cannot host-test, because that
 * file needs TinyUSB and the Pico SDK.
 *
 * So it is not in that file any more. HID reports carry a SET of held
 * keys; the state machine downstream (am_kbd_state.c) wants EDGES. That
 * conversion is pure, total, and depends on nothing but its arguments -
 * exactly the shape the other three firmware modules already have, and
 * therefore host-testable like them (test_rp2040_firmware). What is left
 * in `main.c` is one call.
 *
 * THE BOOT REPORT (USB HID 1.11, Appendix B.1): byte 0 is the modifier
 * bitfield, byte 1 is reserved, bytes 2..7 are up to six concurrently
 * held keycodes, order NOT significant. A keyboard that cannot report
 * what is held fills the array with 0x01 (ErrorRollOver).
 */
#ifndef AM_HID_REPORT_H
#define AM_HID_REPORT_H

#include <stdint.h>
#include <stdbool.h>

#define AM_HID_KEYS_IN_REPORT 6u
#define AM_HID_REPORT_LEN     8u

/* HID usage IDs that are STATUS, not keys (HID 1.11 Sec 10, usage page
 * 0x07): 0x00 means "no key here", 0x01..0x03 are the error codes a
 * keyboard sends when it cannot report the real set. Mapping any of
 * them would invent keystrokes out of a rollover. */
#define AM_HID_USAGE_NONE           0x00u
#define AM_HID_USAGE_ERR_ROLLOVER   0x01u
#define AM_HID_USAGE_ERR_POSTFAIL   0x02u
#define AM_HID_USAGE_ERR_UNDEFINED  0x03u

/* The previous report, which is all the state an edge detector needs. */
typedef struct am_hid_report {
    uint8_t mods;                          /* previous modifier bitfield */
    uint8_t keys[AM_HID_KEYS_IN_REPORT];   /* previous held usages */
    bool    have_previous;
} am_hid_report_t;

/* One key edge, already translated to an Amiga raw code. */
typedef void (*am_hid_key_fn)(void *ctx, uint8_t amiga_code, bool down);

void am_hid_report_init(am_hid_report_t *r);

/*
 * Feed one boot report. Emits, through `on_key`, exactly the edges that
 * separate it from the previous one, in this ORDER:
 *
 *   1. key releases      2. modifier releases
 *   3. modifier presses  4. key presses
 *
 * Releases before presses so a chord that swaps keys never reports both
 * held at once; modifiers pressed BEFORE the keys they qualify, and
 * released AFTER them, so a qualifier is never briefly absent while its
 * key is down. That ordering is what makes Ctrl-Amiga-Amiga arrive as a
 * chord rather than as three unrelated keys.
 *
 * `len` shorter than 8 is honoured rather than rejected: bytes that are
 * not there are treated as absent keys, so a short report releases the
 * keys it no longer mentions instead of being dropped silently.
 *
 * THE CTRL FOLD: HID bit 0 (Left Ctrl) and bit 4 (Right Ctrl) both map
 * to AM_MOD_CTRL, because the Amiga has exactly one Ctrl key. They are
 * therefore diffed as ONE derived state - held if either bit is set -
 * or releasing one while holding the other would send a BREAK for a key
 * the user is still pressing.
 */
void am_hid_report_feed(am_hid_report_t *r,
                        const uint8_t *report, uint16_t len,
                        const uint8_t keymap[256],
                        am_hid_key_fn on_key, void *ctx);

#endif /* AM_HID_REPORT_H */
