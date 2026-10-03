/*
 * am_pad_quirk.h - R0472: the one device-specific path in the firmware.
 *
 * WHY IT EXISTS (No Magic, Manifest 7.2). The Speedlink COMPETITION PRO
 * EXTRA USB (USB 0079:181c) enumerates on the Pico, accepts SET_IDLE, and
 * then DROPS OFF THE BUS the moment the host asks for its HID report
 * descriptor; TinyUSB 0.18 then panics on the root port's no-device state
 * ("Invalid speed", hcd_rp2040.c). Recorded verbatim in
 * releases/R0472_Joystick_Delivery_Path/docs/gate4_diag1.md. On a PC the
 * same device answers that request, so its descriptor is known: it was read
 * on 2026-10-03 from the Linux kernel's report_descriptor (gate4_sitting1.md)
 * and is reproduced below byte for byte.
 *
 * So for this one VID:PID the firmware does not ask: it claims the
 * interface with its own TinyUSB application driver (main.c), skips the
 * report descriptor request, and walks the descriptor stored here with the
 * same am_hid_descriptor_walk every other pad goes through. The mapping is
 * therefore C-PAD1 extended / C-PAD2 unchanged; only the descriptor's
 * SOURCE differs. Convention C-PAD3 in the R0472 spec.
 */
#ifndef AM_PAD_QUIRK_H
#define AM_PAD_QUIRK_H

#include <stdbool.h>
#include <stdint.h>

#define AM_PAD_QUIRK_CPRO_VID 0x0079u
#define AM_PAD_QUIRK_CPRO_PID 0x181Cu
#define AM_PAD_QUIRK_CPRO_DESC_LEN 123u

extern const uint8_t am_pad_quirk_cpro_desc[AM_PAD_QUIRK_CPRO_DESC_LEN];

/* True for the one device this file is about. */
bool am_pad_quirk_cpro(uint16_t vid, uint16_t pid);

#endif /* AM_PAD_QUIRK_H */
