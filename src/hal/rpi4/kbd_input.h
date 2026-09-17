/*
 * kbd_input.h - the RPi4 keyboard ingest driver's two entry points.
 *
 * R0470 (specs/input_integration.md) CREATED THIS FILE, and the reason is
 * worth stating rather than leaving to be noticed: kbd_input.c has shipped
 * since R0422 with NO header at all, alone among the units in this directory
 * (uart0.h, guest.h, am_fb_rpi4.h, am_audio_rpi4.h, am_sd_rpi4.h,
 * am_storage_rpi4.h and am_sha256.h all have one). Nothing needed it, because
 * nothing called the driver: kbd_input_init was dead code in every shipped
 * image, which is the gap R0470 exists to close.
 *
 * The declarations are copied from the definitions in kbd_input.c, not
 * remembered.
 */
#ifndef AMINDS_RPI4_KBD_INPUT_H
#define AMINDS_RPI4_KBD_INPUT_H

#include "aminds/am_kbd_model.h"

/*
 * Install the model the decoded events are posted into. Until this is
 * called the driver's sinks see a NULL model and drop every event on the
 * floor - deliberately, so a partially wired image loses keystrokes instead
 * of dereferencing.
 *
 * ADR-0034 D9's order is normative and is the CALLER's to honour:
 * am_kbd_model_init, THEN am_kbd_bind, and only then this.
 */
void kbd_input_init(am_kbd_model_t *model);

/*
 * Drain UART0's receive FIFO into the packet bridge, non-blocking: it
 * returns as soon as no byte is waiting. Safe to call from inside a guest
 * run - uart0's wait hook is installed on the TRANSMIT wait only, so a
 * receive drain cannot re-enter the audio drain.
 */
void kbd_input_poll(void);

#endif /* AMINDS_RPI4_KBD_INPUT_H */
