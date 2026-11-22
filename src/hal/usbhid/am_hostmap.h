/*
 * am_hostmap.h - R0564 (ADR-0086 D1.1): the RP2040's usage -> HOST FUNCTION
 * table, beside the keymap (am_keymap.h).
 *
 * ADR-0034 D5 places the usage-to-meaning tables on the RP2040 (the keymap,
 * the Caps Lock locking, the reset combo); ADR-0086 D1.1 adds this one. A
 * usage the keymap leaves unmapped (AM_KEY_NONE) is looked up here by
 * am_hid_report's optional host sink; one that names a host function leaves
 * as an AM_PKT_HOST packet (am_kbd_mcu_host), never as key data.
 *
 * Freestanding, no SDK: host-tested (R0564 T-FW).
 */
#ifndef AM_HOSTMAP_H
#define AM_HOSTMAP_H

#include <stdint.h>
#include "aminds/am_packet.h"            /* AM_PKT_HOST_MENU (only am_hostmap.c and the targets that link it need the shared include path) */

/* HID Usage Tables, Keyboard/Keypad page 0x07, F12; HID_KEY_F12 0x45 in the
 * SDK the firmware builds with (pico-sdk lib/tinyusb/src/class/hid/hid.h:435).
 * The keymap's own test treats it as unmapped (test_am_keymap.c:175). */
#define HID_USAGE_F12  0x45u

/* Every entry AM_HOST_NONE, then map[HID_USAGE_F12] = AM_PKT_HOST_MENU. */
void am_hostmap_build(uint8_t map[256]);

#endif /* AM_HOSTMAP_H */
