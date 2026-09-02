/*
 * am_keymap.h - USB HID usage -> Amiga raw keycode (R0424, R-d).
 *
 * ================================ NOTE ================================
 * THE KEYMAP TABLE IS NOT LANDED. The Input milestone plan
 * (release_plan_input.md §0/§2 R-d) says R-d "reuses am_keymap.*
 * (+ its host test) WHOLESALE" from Francesco's supplied proposal
 * (am_usb_key_adapter.c / am_keymap.{c,h} / test_am_keymap.c). Those
 * files were never landed in this repository, so there is nothing to
 * reuse. R-d therefore delivers everything that does NOT depend on the
 * full table - the packetizer and the keyboard state machine, proven
 * host-side through the R-d -> R-c loop - and leaves this interface as
 * the seam the real table drops into. Building a fresh ~100-key table
 * and calling it "the reused one" would be a fabrication, and a wrong
 * entry only Francesco's on-hardware USB test could catch; that is
 * exactly why the plan reserved it as a reuse. Francesco's call:
 * land the supplied am_keymap.*, or instruct R-d to build it from the
 * AHRM raw-keycode tables (node019A-D, node017A) against the USB HID
 * Usage Tables (keyboard page 0x07).
 * =====================================================================
 */
#ifndef AM_KEYMAP_H
#define AM_KEYMAP_H

#include <stdint.h>

/* Map one USB HID keyboard usage (page 0x07) to an Amiga raw keycode
 * 0x00..0x7F, or return 0xFF for "no Amiga key" (unmapped). The state
 * machine (am_kbd_mcu_key) consumes the 0x00..0x7F result. */
uint8_t am_keymap_hid_to_amiga(uint8_t hid_usage);

#endif /* AM_KEYMAP_H */
