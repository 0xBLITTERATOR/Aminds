/*
 * kbd_input.c - the RPi4 keyboard-input platform driver (R0422, R-c).
 *
 * The Pi side of ADR-0034 D2's path: it drains the RP2040's UART byte
 * stream into the platform-neutral packet decoder (am_input_bridge),
 * which produces Ordered Input Events, and hands each to the input port
 * (src/hal/am_input_port.c), which applies them to the Virtual CIA-A
 * keyboard model and the pointing model at the machine's next line
 * boundary.
 *
 * This is the FIRST HARDWARE-TOUCHING code of the Input work, and the
 * ONLY part of R0422 that cannot be host-tested: the decoder, the
 * event mapping and their whole behaviour are proven by
 * tests/machine/test_input_bridge.c against the contract's reference
 * codec; what remains for real hardware is only that uart0 delivers the
 * bytes the RP2040 sent. That check is Francesco's, on the board
 * (host/validation_report.md).
 *
 * WHERE THE DETERMINISTIC EVENT BOUNDARY GOES: R0520 (ADR-0068 D3, D4,
 * ratified 2026-10-03) builds it. The decode below is the host-facing half
 * and may run wherever the board runs it (the drain, the wait hooks, the
 * field), because it touches no machine state; the three sinks only PUSH an
 * event to the port's queue, and the port's boundary - called by the
 * Kickstart loop between steps, after every step that closes a line - is
 * the only place the models are entered (ADR-0034 D2: "the CIA model is
 * mutated solely at the event boundary, with scanline-boundary
 * visibility"). Until R0520 the sinks posted into the models mid-line.
 *
 * Confined to src/hal/rpi4/ per ADR-0008; never included from
 * src/machine/.
 */
#include <stddef.h>
#include "aminds/am_input_bridge.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_input_port.h"
#include "uart0.h"
#include "am_disk_select.h"
#include "kbd_input.h"
#ifdef AM_CORES_FLIP_DIAG_HOOK
/* R0546 GATE 4 FINDING B1-HANG, DIAGNOSTIC kernels D10 and D10R only (-DAMINDS_FLIP_DIAG=D10|D10R; Francesco, 2026-10-17: "R0546: D10.";
 * releases/R0546_Flip_Core/docs/gate4_diag5_kernels.md): kbd_input_poll's entry and exit (D10) (flip_diag_watch.h). The recorder writes only its area outside .data/.bss and
 * calls nothing. Never a product. */
#include "flip_diag_watch.h"
#endif
#ifdef AMINDS_BOARD_HASH
#include "aminds/am_input_record.h"
#include "guest.h"
#include "board_hash.h"
#endif

static am_input_bridge_t     g_bridge;
/* R0520 (ADR-0068 D3, D4): the queue the sinks push into and the boundary
 * pops - 4,096 events, in .bss (C-0068-Q). It holds the two model pointers
 * the sinks used to post into directly. */
static am_input_port_t       g_port;
/* R0479: the disk-change gesture watches the same event stream the model
 * receives. It is a Platform Input convention and NOT machine behaviour, so it
 * sits beside the model rather than inside it. */
static am_disk_select_t      g_disk_select;

/*
 * R0479 - THE GUEST GETS THE EVENT FIRST AND ALWAYS. The gesture only
 * WATCHES; it swallows nothing, because a real A500 has no host hotkeys
 * and forwarding is the more faithful of the two options. The order also
 * means a bug in the watcher can never cost the guest a keystroke.
 * R0520: the port calls this observer after the model, at the boundary, for
 * every key event it applies - the recovery's synthesized BREAKs included, so
 * the gesture sees what the guest sees.
 */
static void observe_key(void *ctx, am_kbd_event_t ev)
{
    (void)ctx;
    (void)am_disk_select_event(&g_disk_select, ev);
}

static void sink_event(void *ctx, am_kbd_event_t ev)
{
    (void)ctx;
    (void)am_input_port_push_key(&g_port, ev);
}

static void sink_reset(void *ctx)
{
    (void)ctx;
    (void)am_input_port_push_reset(&g_port);
}

/*
 * R0471: the third sink. The pointing and switch families share this one
 * bridge - one SEQ stream over one wire - and reach their own model, never
 * the chipset: ADR-0034 D2's invariant, "No physical input driver directly
 * changes CIA state", is why there is a model to post into at all. R0520:
 * through the port's queue, like the other two.
 */
static void sink_pointing(void *ctx, am_pointing_event_t ev)
{
    (void)ctx;
    (void)am_input_port_push_pointing(&g_port, ev);
}

/* Bind the input path to the machine's keyboard model. Call once, after
 * uart0_init and after the model is initialised and bound to CIA-A. */
void kbd_input_init(am_kbd_model_t *model)
{
    am_input_port_init(&g_port, model, g_port.ptr);
    g_port.observer = observe_key;
    am_input_bridge_init(&g_bridge, sink_event, sink_reset, sink_pointing,
                         (void *)0);
}

/*
 * R0471: install the pointing/switch model. Separate from kbd_input_init
 * because the two models have separate lifetimes and separate bindings -
 * the keyboard's is to CIA-A, this one's is to the chipset - and because
 * folding a second model into the keyboard's init would put a call between
 * am_kbd_model_init and am_kbd_bind, which ADR-0034 D9 makes normative and
 * a structural guard enforces.
 *
 * THE FILE KEEPS ITS KEYBOARD NAME. Renaming it, and am_kbd_out_t with it,
 * is a Sec 6.5 refactor and does not belong inside a feature release; the
 * debt is registered as R-PT2 rather than paid quietly here.
 */
void kbd_input_bind_pointing(am_pointing_model_t *model)
{
    g_port.ptr = model;
}

#ifdef AMINDS_BOARD_HASH
/*
 * R0522 (ADR-0070 D3, D4, ratified 2026-10-04) - THE RECORD SINK, the hash
 * image's only. The port calls it right after each call of its three event
 * entry points (am_kbd_post_event, am_kbd_post_reset, am_pointing_post), at
 * the pop loop and in the recovery, with the call's result - inside the
 * port's boundary. So it does exactly two things and nothing that can wait,
 * print or touch the machine:
 *   - folds the record into the line's pub_digest/pub_count with the shared
 *     unit's fold (ADR-0069 D5; R0521's rendering R2) - the only writer of
 *     them on the board;
 *   - appends the record's [BI] line, keyed with the boundary's key that
 *     guest.c captured at entry, to the RAM buffer (bh_append never blocks;
 *     it counts the field's bi_count and digest, and drops the line under
 *     the reserve rule).
 * It calls no am_machine_step, am_machine_line*, model entry point or push
 * (ADR-0068 D3's list as ADR-0070 amends it; check_input_boundary.sh (6)).
 */
static void record_sink(void *ctx, const am_input_record_t *r)
{
    am_line_t *line = guest_line_terms();
    uint64_t field;
    uint16_t at;
    char buf[AM_INREC_LINE_MAX];

    (void)ctx;
    line->pub_digest = am_inrec_fold(line->pub_digest, r);
    line->pub_count++;
    guest_boundary_key(&field, &at);
    if (am_inrec_format(buf, sizeof buf, field, at, r) > 0) {
        bh_append(buf);
    }
}

/* R0522: install the record sink. After kbd_input_init, which clears the
 * port's callbacks. */
void kbd_input_bind_record(void)
{
    g_port.record = record_sink;
    g_port.record_ctx = (void *)0;
}
#endif

/* Drain whatever the RP2040 has sent since the last call into the
 * decoder. Non-blocking: returns when the RX FIFO is empty. Call once
 * per main-loop iteration (or per scanline once the boundary exists). */
void kbd_input_poll(void)
{
    int c;

#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();   /* R0546 B1-HANG, D10: kbd_input_poll entered */
#endif
    while ((c = uart0_getc_nb()) >= 0) {
        am_input_bridge_byte(&g_bridge, (uint8_t)c);
    }
#ifdef AM_CORES_FLIP_DIAG_HOOK
    FDW_HPC();   /* R0546 B1-HANG, D10: kbd_input_poll returns */
#endif
}

/* R0520 (ADR-0068 D3, D5): the port, for the Kickstart loop's boundary
 * callbacks (ks_boundary, ks_field), the /KBRST re-anchor they install, and
 * the status line's refusal count. */
am_input_port_t *kbd_input_port(void)
{
    return &g_port;
}

/* For the on-hardware validation report: the decoder's counters, so
 * Francesco can see a clean link report zero bad frames. */
const am_input_bridge_t *kbd_input_bridge(void)
{
    return &g_bridge;
}

/*
 * R0479: the disk-change gesture's state, for main.c to fill with the
 * catalogue and to poll at a field boundary. Exposed rather than acted on
 * here, for R0475's reason: this file is called from the guest loop's drain
 * at ~28,000 times a second, and a disk swap costs a write-back to the SD
 * card. It belongs at a field boundary, taken by the same hand that takes
 * the /KBRST line.
 */
am_disk_select_t *kbd_input_disk_select(void)
{
    return &g_disk_select;
}
