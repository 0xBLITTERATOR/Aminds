/*
 * am_hid_mount.h - which HID interfaces are keyboards, and when the
 * DEVICE as a whole appears and disappears.
 *
 * WHY THIS EXISTS. TinyUSB's mount and unmount callbacks fire once per
 * HID INTERFACE, not once per device, and a single USB keyboard
 * routinely presents several: the boot keyboard, a consumer-control
 * interface for the media keys, a system-control one for power. R0424's
 * glue called am_kbd_mcu_attached() straight from the mount callback,
 * so plugging one keyboard in sent STATUS attached three times and
 * unplugging it sent STATUS detached three times - which Francesco saw
 * on the board on 2026-09-03, three of each, and which matters because
 * every STATUS detached makes the Pi release all held keys.
 *
 * The packet contract's STATUS is about the KEYBOARD, not about a USB
 * descriptor. So the interfaces are counted here, and STATUS is emitted
 * only on the transitions that mean something: none-to-one, and
 * one-to-none.
 *
 * Pure and host-tested, deliberately: this is the second piece of logic
 * pulled out of main.c, for the same reason as the first.
 */
#ifndef AM_HID_MOUNT_H
#define AM_HID_MOUNT_H

#include <stdint.h>
#include <stdbool.h>

/* Four interfaces per device (CFG_TUH_HID), and headroom for a second
 * device on a hub - the firmware accepts more than one keyboard rather
 * than silently ignoring the second. */
#define AM_HID_MOUNT_SLOTS 8u

typedef struct am_hid_mount {
    uint8_t dev[AM_HID_MOUNT_SLOTS];
    uint8_t inst[AM_HID_MOUNT_SLOTS];
    bool    used[AM_HID_MOUNT_SLOTS];
    uint8_t count;
} am_hid_mount_t;

void am_hid_mount_init(am_hid_mount_t *m);

/*
 * Record a keyboard interface. Returns true only when this is the FIRST
 * one tracked, which is the moment "a keyboard is attached" becomes
 * true and the one moment STATUS attached should be sent.
 *
 * Adding the same (device, interface) twice is a no-op returning false:
 * a duplicate mount must not look like a second keyboard.
 */
bool am_hid_mount_add(am_hid_mount_t *m, uint8_t dev_addr, uint8_t instance);

/*
 * Forget a keyboard interface. Returns true only when the LAST one goes
 * away, which is the one moment STATUS detached should be sent. An
 * interface that was never tracked - a consumer-control one, say -
 * returns false and changes nothing.
 */
bool am_hid_mount_remove(am_hid_mount_t *m, uint8_t dev_addr, uint8_t instance);

/* Is this interface one we accepted? Reports from anything else are not
 * boot keyboard reports and must not reach the report parser. */
bool am_hid_mount_has(const am_hid_mount_t *m, uint8_t dev_addr, uint8_t instance);

/* How many keyboard interfaces are currently tracked. */
uint8_t am_hid_mount_count(const am_hid_mount_t *m);

#endif /* AM_HID_MOUNT_H */
