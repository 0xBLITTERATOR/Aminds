/*
 * kbd_input.c - the RPi4 keyboard-input platform driver (R0422, R-c).
 *
 * The Pi side of ADR-0034 D2's path: it drains the RP2040's UART byte
 * stream into the platform-neutral packet decoder (am_input_bridge),
 * which produces Ordered Input Events, and delivers each into the
 * Virtual CIA-A keyboard model (am_kbd_post_event / am_kbd_post_reset).
 *
 * This is the FIRST HARDWARE-TOUCHING code of the Input work, and the
 * ONLY part of R0422 that cannot be host-tested: the decoder, the
 * event mapping and their whole behaviour are proven by
 * tests/machine/test_input_bridge.c against the contract's reference
 * codec; what remains for real hardware is only that uart0 delivers the
 * bytes the RP2040 sent. That check is Francesco's, on the board
 * (host/validation_report.md).
 *
 * WHERE THE DETERMINISTIC EVENT BOUNDARY GOES: today this delivers
 * events straight into the model, which is correct for single-core
 * bring-up. The multi-core ordered queue (Exec-Architecture v1.4 §10,
 * Core 3 producer -> Core 0 consumer) is still PROPOSED, so it is NOT
 * built here (§6.3); when it is ratified, the two sinks below are the
 * seam it slots into - they already produce exactly the Ordered Input
 * Events it will carry.
 *
 * Confined to src/hal/rpi4/ per ADR-0008; never included from
 * src/machine/.
 */
#include <stddef.h>
#include "aminds/am_input_bridge.h"
#include "aminds/am_kbd_model.h"
#include "uart0.h"

static am_input_bridge_t g_bridge;
static am_kbd_model_t   *g_model;

static void sink_event(void *ctx, am_kbd_event_t ev)
{
    (void)ctx;
    if (g_model != NULL) {
        (void)am_kbd_post_event(g_model, ev);
    }
}

static void sink_reset(void *ctx)
{
    (void)ctx;
    if (g_model != NULL) {
        am_kbd_post_reset(g_model);
    }
}

/* Bind the input path to the machine's keyboard model. Call once, after
 * uart0_init and after the model is initialised and bound to CIA-A. */
void kbd_input_init(am_kbd_model_t *model)
{
    g_model = model;
    am_input_bridge_init(&g_bridge, sink_event, sink_reset, (void *)0);
}

/* Drain whatever the RP2040 has sent since the last call into the
 * decoder. Non-blocking: returns when the RX FIFO is empty. Call once
 * per main-loop iteration (or per scanline once the boundary exists). */
void kbd_input_poll(void)
{
    int c;

    while ((c = uart0_getc_nb()) >= 0) {
        am_input_bridge_byte(&g_bridge, (uint8_t)c);
    }
}

/* For the on-hardware validation report: the decoder's counters, so
 * Francesco can see a clean link report zero bad frames. */
const am_input_bridge_t *kbd_input_bridge(void)
{
    return &g_bridge;
}
