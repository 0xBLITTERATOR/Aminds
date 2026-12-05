/*
 * am_input_port.h - R0520 (ADR-0068 D3, D4, ratified 2026-10-03): the
 * HAL-side models' machine-facing steps in one function, and the queue the
 * host-facing halves publish their events through.
 *
 * A common HAL unit (src/hal/am_input_port.c), host-compilable, with no board
 * header. The host-facing half of the keyboard and the pointing device is the
 * RP2040 packet decode (am_input_bridge) up to the queued event: the bridge's
 * sinks only PUSH (am_input_port_push_*), wherever the board decodes (the
 * drain, the wait hooks, the field).
 *
 * R0524 (ADR-0068 Amendment A1) - THE TWO HALVES. The port has a HOST half
 * (the pushes, port_take and their helpers: it gathers and publishes;
 * port_take, a static function of the unit, is the one hand-off and the only
 * place the queue is popped) and a MACHINE half (am_input_port_boundary and
 * what it calls: it pulls the publication through port_take at a line
 * boundary, between the machine's steps, in Manifest v2.1 Sec 17.3's order):
 *
 *   1. if field_closed: am_kbd_model_tick(kbd, field_us), then
 *      am_pointing_model_field(ptr);
 *   2. the events port_take yields from the queue, those in it when the
 *      boundary starts (their number fixed at the first take), in pop order,
 *      through the models' own entry points (am_kbd_post_event, then the
 *      optional observer; am_kbd_post_reset; am_pointing_post) - each element
 *      is taken and the head advanced BEFORE port_take returns it, so a push
 *      from a decode inside a wait hook during a callback cannot corrupt the
 *      queue and waits for the next boundary;
 *   3. if a refusal is pending, the recovery (D4), the events port_take
 *      yields once the queue is exhausted: the flag cleared first, before the
 *      first recovery event, then a BREAK for every key still in `down` in
 *      ascending code order (also to the observer), BTN 0 and SW 0, each
 *      remembered DEV_STATUS, then the RESET if one was refused. Steps 2 and
 *      3 go through ONE dispatch: the same three functions, so the observer
 *      and the record sink see one path, in one sequence;
 *   4. if field_closed and am_kbd_reset_asserted: am_machine_reset, then
 *      on_machine_reset ONLY if the reset returned AM_OK, then
 *      am_kbd_model_reset ALWAYS (so the line clears); the reset's status is
 *      returned. /KBRST stays field-granular.
 *
 * FORBIDDEN inside on_machine_reset, the observer and the record sink:
 * am_machine_step, am_machine_line*, and any model entry point. They run at
 * the boundary, between the phases, and must not advance the machine
 * (tests/check_input_boundary.sh check (6)).
 *
 * R0522 (ADR-0070 D3, ratified 2026-10-04, amending ADR-0068 D3/D4) - THE
 * RECORD SINK. `record`, NULL by default (am_input_port_init clears it with
 * the other callbacks, so it is installed after it), is called right after
 * EACH call of the three event entry points - am_kbd_post_event,
 * am_kbd_post_reset, am_pointing_post - at the pop loop and in the recovery,
 * in that order, with the call's kind, named fields and result
 * (am_input_record.h: 0 for true or void, 1 for false). It is NOT called for
 * the tick, the pointing hook, am_machine_reset or am_kbd_model_reset: they
 * follow from the model state and the field boundary on both sides, and the
 * exporter records none of them. THE SINK ALONE MUST ALSO NOT PUSH to the
 * port: a push from it inside the recovery would change `down` mid-loop (the
 * pushes from decodes inside wait hooks are unaffected); and it prints
 * nothing (the board's sink appends to a RAM buffer, ADR-0070 D4). NULL, it
 * changes nothing.
 *
 * THE QUEUE IS NOT THE KEYBOARD'S TYPE-AHEAD. The model's own 10-deep buffer
 * and its $FA (ADR-0034) are unchanged. This queue holds 4,096 events
 * (C-0068-Q); the link has no flow control, so a full queue REFUSES (counts
 * `refused`) and closes until the next boundary recovers from what the models
 * received: `down` (MAKE accepted, BREAK not), `refused_make` (MAKE refused;
 * its BREAK is dropped), `reset_pending`, `dev_pending`. The bookkeeping is
 * updated at push, whether the event is accepted or refused.
 *
 * OWNERS (R0524, ADR-0068 A1). Each member of am_input_port_t carries one tag
 * in its comment, [host] or [machine]. Host members are written only by the
 * host group (the pushes, port_take and their helpers; am_input_port_init's
 * one memset at wiring). Machine members are set at wiring, before the run,
 * and read only by the machine group. The machine group names no host member
 * and calls no host function but port_take. Wiring (am_input_port_init and the
 * driver's init and bind functions) is single-threaded set-up, exempt by name.
 * tests/check_component_observation.sh checks it.
 */
#ifndef AMINDS_AM_INPUT_PORT_H
#define AMINDS_AM_INPUT_PORT_H

#include <stdbool.h>
#include <stdint.h>
#include "aminds/am_status.h"
#include "aminds/am_kbd_model.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_machine.h"
#include "aminds/am_input_record.h"

typedef enum {
    AM_INPUT_EV_KEY,
    AM_INPUT_EV_RESET,
    AM_INPUT_EV_POINTING
} am_input_ev_kind_t;

typedef struct {
    uint8_t kind;                    /* am_input_ev_kind_t */
    union {
        am_kbd_event_t      key;
        am_pointing_event_t ptr;
    } u;
} am_input_ev_t;

#define AM_INPUT_PORT_CAP 4096u

#ifdef AM_CORES_USB_PAD2
#include "aminds/am_packet.h"
/* R0578 (ADR-0068 A3.1, ADR-0086 A7.1; specs/usb_two_players.txt TP-6.2, TP-6.5): THE CLASS of a DEV_STATUS arg, the one definition the port's recovery and
 * the F12 menu's filter share: 0 pointing (bit 1 clear; bit 3 then ignored), 1 player 1's switch (bit 1 set, bit 3 clear), 2 player 2's (bits 1 and 3 set). */
static inline uint8_t am_input_dev_class(uint8_t arg)
{
    return (uint8_t)(((arg & AM_PKT_DEV_SWITCH) == 0u) ? 0u : (((arg & AM_PKT_DEV_P2) != 0u) ? 2u : 1u));
}
#endif

typedef struct am_input_port {
    am_kbd_model_t      *kbd;                /* [machine] the keyboard model (set at wiring) */
    am_pointing_model_t *ptr;                /* [machine] the pointing model (set at wiring) */
    am_input_ev_t        q[AM_INPUT_PORT_CAP];                       /* [host] the queue */
    uint32_t             head, tail, count;  /* [host] head: taken by port_take; tail: pushed; count: queued */
    uint32_t             refused;            /* [host] events refused, ever */
    uint8_t              recovering;         /* [host] a refusal happened; the queue is closed */
    uint8_t              down[16];           /* [host] raw codes whose MAKE was accepted, BREAK not */
    uint8_t              refused_make[16];   /* [host] raw codes whose MAKE was refused */
    uint8_t              reset_pending;      /* [host] a RESET was refused */
#ifdef AM_CORES_USB_PAD2
    uint8_t              dev_pending[3];     /* [host] R0578 (ADR-0068 A3.1): refused DEV_STATUS per CLASS (am_input_dev_class: 0 pointing, 1 player 1's switch, 2 player 2's): 0 none, else arg + 1 */
#else
    uint8_t              dev_pending[2];     /* [host] refused DEV_STATUS per device (arg bit 1): 0 none, else arg + 1 */
#endif
    void (*observer)(void *ctx, am_kbd_event_t ev);   void *observer_ctx;   /* [machine] */
    void (*on_machine_reset)(void *ctx);               void *reset_ctx;      /* [machine] */
    void (*record)(void *ctx, const am_input_record_t *r); void *record_ctx;   /* [machine] R0522 (ADR-0070 D3) */
} am_input_port_t;

/* Empties the queue and the bookkeeping, binds the two models (either may be
 * NULL: its events are then queued and dropped at the boundary) and clears
 * every callback (R0522: the record sink too). */
void        am_input_port_init(am_input_port_t *port, am_kbd_model_t *kbd, am_pointing_model_t *ptr);

/* Host-facing: never call a model. Return false when the event is refused
 * (and counted); a BREAK dropped for a refused MAKE returns true. */
bool        am_input_port_push_key     (am_input_port_t *port, am_kbd_event_t ev);
bool        am_input_port_push_reset   (am_input_port_t *port);
bool        am_input_port_push_pointing(am_input_port_t *port, am_pointing_event_t ev);

/* R0564 (ADR-0086 D2.4). Pushes a KEY BREAK, in ascending code order, for every code whose bit is set in `down`
 * except `keep` (0xFF = none), through the existing push path (am_input_port_push_key), so a refused BREAK leaves the
 * bit for the recovery exactly as today. out_codes (16 bytes, 128 bits, may be NULL) is cleared and then holds EVERY
 * code for which a BREAK was attempted, a refused one included. Returns the number of codes attempted. NULL port: 0. */
unsigned    am_input_port_release_held(am_input_port_t *port, uint8_t keep, uint8_t out_codes[16]);
/* R0564. One bit of `down`: 1 if the guest holds `code` (MAKE accepted, BREAK not). code is masked to 7 bits.
 * NULL port: 0. */
bool        am_input_port_key_down(const am_input_port_t *port, uint8_t code);

/* Machine-facing: at a line boundary, between steps (see the order above). */
am_status_t am_input_port_boundary(am_input_port_t *port, am_machine_t *machine, int field_closed, uint32_t field_us);

#endif /* AMINDS_AM_INPUT_PORT_H */
