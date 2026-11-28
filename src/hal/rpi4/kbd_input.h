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
#include "am_disk_select.h"
/* for am_input_bridge_t, which kbd_input_bridge() below returns */
#include "aminds/am_input_bridge.h"
/* for am_pointing_model_t, R0471 */
#include "aminds/am_pointing_model.h"
/* for am_input_port_t, R0520 (ADR-0068 D3) */
#include "aminds/am_input_port.h"

/*
 * Install the model the decoded events are posted into. Until this is
 * called the driver's sinks see a NULL model and drop every event on the
 * floor - deliberately, so a partially wired image loses keystrokes instead
 * of dereferencing. (R0520: the sinks push to the input port; the port's
 * boundary drops a key event while its model is NULL, and this call
 * re-initialises the port's queue.)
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

/*
 * R0471: install the controller-port pointing/switch model, whose events
 * arrive on the same bridge and the same SEQ stream as the keyboard's.
 * Until this is called the third sink sees a NULL model and drops every
 * pointing event - deliberately, the same way the keyboard's sinks do, so
 * a partially wired image loses input instead of dereferencing.
 *
 * Call it AFTER kbd_input_init, which leaves ADR-0034 D9's normative
 * triple - am_kbd_model_init, am_kbd_bind, kbd_input_init - adjacent and
 * intact, as its structural guard requires.
 */
void kbd_input_bind_pointing(am_pointing_model_t *model);

/*
 * The driver's own packet bridge, read-only - its counters are the only
 * evidence that bytes are arriving at all.
 *
 * R0470 Gate 4, first sitting: THIS DECLARATION WAS MISSING FROM THE HEADER
 * I CREATED. kbd_input.c has exposed kbd_input_bridge() all along; I wrote
 * the header from the two functions main.c happened to need and never read
 * the rest of the file, which is the same defect - a claim about a file made
 * without reading it - that this release's own Gate 0 record warns about.
 * Found when the first sitting produced no characters and the capture could
 * not say whether any byte had arrived.
 */
const am_input_bridge_t *kbd_input_bridge(void);

/*
 * R0479: the disk-change gesture's state. main.c fills the catalogue from the
 * boot listing and polls it at a field boundary; this file only feeds it the
 * event stream. Declared here and not discovered later, which is the lesson
 * the note above this one records.
 */
struct am_disk_select;
am_disk_select_t *kbd_input_disk_select(void);
#ifdef AM_CORES_USB_KBD
uint32_t kbd_input_wire_rd(void);                 /* R0573 (KB-10.4): bytes drained from the virtual wire, for the status line */
#endif

/*
 * R0520 (ADR-0068 D3, D4): the input port the three sinks push into. The
 * Kickstart loop's boundary callbacks pass it to am_input_port_boundary - the
 * only place the keyboard and pointing models are entered - and the status
 * line prints its refusal count.
 */
am_input_port_t *kbd_input_port(void);

#ifdef AMINDS_DISK_MENU
/* R0564 (ADR-0086 D2.1): the disk menu, a wiring accessor. main.c's
 * ks_menu_step calls only the menu's driver group on it (the request, the
 * outcome and the view) and the status line its one diagnostic read; no
 * main.c code pushes into the port. */
#include "am_disk_menu.h"
am_disk_menu_t *kbd_input_disk_menu(void);
#endif

#ifdef AMINDS_BOARD_HASH
/* R0522 (ADR-0070 D3): the hash image installs the port's record sink (the
 * fold into the line's publications and the [BI] line); call after
 * kbd_input_init, which clears the port's callbacks. */
void kbd_input_bind_record(void);
#endif

#endif /* AMINDS_RPI4_KBD_INPUT_H */
