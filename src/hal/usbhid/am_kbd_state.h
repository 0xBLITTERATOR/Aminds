/*
 * am_kbd_state.h - the RP2040 keyboard state machine (R0424, R-d).
 *
 * This is what a real A500 keyboard MCU owns and the CIA-A model must
 * NOT (ADR-0034 D3.5/D3.6, the placement principle): Caps Lock LOCKING,
 * and the Ctrl-Left-Amiga-Right-Amiga reset combo. It consumes
 * already-keymapped Amiga RAW key events (the HID->Amiga keymap ran
 * upstream) and produces the event stream the packetizer frames.
 *
 * HOST-BUILDABLE: no RP2040 SDK, no TinyUSB. The USB HID host and the
 * UART/PIO transmit are the hardware glue (handed off); this logic is
 * proven on the host against the packet contract.
 */
#ifndef AM_KBD_STATE_H
#define AM_KBD_STATE_H

#include "aminds/am_packet.h"
#include "am_keymap.h"     /* single source of truth for the Amiga raw codes */
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

/* The Amiga raw codes this MCU must recognise by name (R0419 Gate 0,
 * node019C): the lock key and the reset-combo qualifiers. These are the
 * SAME ground-truth constants am_keymap.h defines (0x62/0x63/0x66/0x67);
 * to avoid two sources of truth for one value (Manifest §16.3, Gate 2
 * R0424 Condition 1) they are aliased here, not redefined. */
#define AM_KEY_CAPS_LOCK   AM_KEY_CAPSLOCK
#define AM_KEY_CTRL        AM_MOD_CTRL
#define AM_KEY_LEFT_AMIGA  AM_MOD_LAMIGA
#define AM_KEY_RIGHT_AMIGA AM_MOD_RAMIGA

/* The event the state machine emits, for the packetizer to frame. */
typedef struct {
    uint8_t type;   /* AM_PKT_MAKE / BREAK / RESET / STATUS / HOST (R0564) */
    uint8_t arg;    /* Amiga raw code, or a STATUS arg */
} am_kbd_out_t;

/* The emit sink: the state machine calls this for each output event. */
typedef void (*am_kbd_emit_fn)(void *ctx, am_kbd_out_t out);

typedef struct am_kbd_mcu {
    bool     caps_locked;                 /* the lock the MCU owns (node0175) */
    uint8_t  combo_held;                  /* bit0 Ctrl, bit1 LAmiga, bit2 RAmiga */
    bool     reset_sent;                  /* one RESET per combo, not a storm */
    am_kbd_emit_fn emit;
    void    *ctx;
} am_kbd_mcu_t;

void am_kbd_mcu_init(am_kbd_mcu_t *s, am_kbd_emit_fn emit, void *ctx);

/* Bring-up: emit STATUS attached (the RP2040's first packet, contract §3). */
void am_kbd_mcu_attached(am_kbd_mcu_t *s);
void am_kbd_mcu_detached(am_kbd_mcu_t *s);

/* A keymapped Amiga raw key transition from the USB HID layer.
 * `down` = pressed, false = released. */
void am_kbd_mcu_key(am_kbd_mcu_t *s, uint8_t amiga_code, bool down);

/* A host-function edge from the USB layer (ADR-0086 D1.1). Emits AM_PKT_HOST with ARG = host_fn on a PRESS only;
 * a release emits nothing (the Pi toggles; bit 7 of ARG is reserved for a later release edge). */
void am_kbd_mcu_host(am_kbd_mcu_t *s, uint8_t host_fn, bool down);

#endif /* AM_KBD_STATE_H */
