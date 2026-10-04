/*
 * am_input_port.c - R0520 (ADR-0068 D3, D4): the HAL-side models'
 * machine-facing steps, and the queue the host-facing halves publish into.
 * The contract is in include/aminds/am_input_port.h.
 *
 * ADR-0034 D2 (ratified) is what this unit builds on the board for the first
 * time: "the CIA model is mutated solely at the event boundary, with
 * scanline-boundary visibility". The decode (am_input_bridge) touches no
 * machine state; this file is, in src/hal, the only caller of the keyboard
 * and pointing models' machine-entry functions and of the /KBRST machine
 * reset (tests/check_input_boundary.sh check (1); the R0422 bring-up smoke
 * stage in main.c is the one named exception - its model is unbound).
 *
 * Host-compilable; no board header.
 */
#include <stddef.h>
#include <string.h>
#include "aminds/am_input_port.h"

static int  bit_get(const uint8_t set[16], uint8_t code) { return (set[(code >> 3) & 15u] >> (code & 7u)) & 1u; }
static void bit_set(uint8_t set[16], uint8_t code)       { set[(code >> 3) & 15u] = (uint8_t)(set[(code >> 3) & 15u] | (1u << (code & 7u))); }
static void bit_clr(uint8_t set[16], uint8_t code)       { set[(code >> 3) & 15u] = (uint8_t)(set[(code >> 3) & 15u] & ~(1u << (code & 7u))); }

void am_input_port_init(am_input_port_t *port, am_kbd_model_t *kbd, am_pointing_model_t *ptr)
{
    if (port == NULL) {
        return;
    }
    memset(port, 0, sizeof *port);
    port->kbd = kbd;
    port->ptr = ptr;
}

/* The port is closed (a refusal is pending recovery) or full: refuse. */
static int port_closed(const am_input_port_t *port)
{
    return port->recovering || port->count >= AM_INPUT_PORT_CAP;
}

/* D4: on the first refused event the port enters recovery; every later push
 * is refused and counted the same way until a boundary has run */
static void port_refuse(am_input_port_t *port)
{
    port->refused++;
    port->recovering = 1u;
}

static void port_enqueue(am_input_port_t *port, const am_input_ev_t *ev)
{
    port->q[port->tail] = *ev;
    port->tail = (port->tail + 1u) % AM_INPUT_PORT_CAP;
    port->count++;
}

bool am_input_port_push_key(am_input_port_t *port, am_kbd_event_t ev)
{
    am_input_ev_t e;
    uint8_t code = (uint8_t)(ev.code & 0x7Fu);   /* the raw codes are 7-bit (the bridge masks them) */

    if (port == NULL) {
        return false;
    }
    e.kind = (uint8_t)AM_INPUT_EV_KEY;
    e.u.key = ev;
    switch (ev.kind) {
    case AM_KBD_EV_MAKE:
        if (port_closed(port)) {
            port_refuse(port);
            bit_set(port->refused_make, code);   /* its BREAK will be dropped */
            return false;
        }
        port_enqueue(port, &e);
        bit_set(port->down, code);
        bit_clr(port->refused_make, code);
        return true;
    case AM_KBD_EV_BREAK:
        if (bit_get(port->refused_make, code)) {
            /* contract Sec 4: a missed MAKE "simply never registers" - the
             * guest never had this key down, so its BREAK is dropped */
            bit_clr(port->refused_make, code);
            return true;
        }
        if (port_closed(port)) {
            port_refuse(port);                   /* the key stays in `down`: the recovery releases it */
            return false;
        }
        port_enqueue(port, &e);
        bit_clr(port->down, code);
        return true;
    case AM_KBD_EV_STATUS:
        if (ev.code == 1u) {
            /* ATTACHED: a fresh keyboard holds nothing (the bridge clears its
             * held set then, am_input_bridge.c) */
            memset(port->refused_make, 0, sizeof port->refused_make);
        }
        if (port_closed(port)) {
            port_refuse(port);                   /* lost: the model ignores STATUS */
            return false;
        }
        port_enqueue(port, &e);
        return true;
    default:
        if (port_closed(port)) {
            port_refuse(port);
            return false;
        }
        port_enqueue(port, &e);
        return true;
    }
}

bool am_input_port_push_reset(am_input_port_t *port)
{
    am_input_ev_t e;

    if (port == NULL) {
        return false;
    }
    if (port_closed(port)) {
        port_refuse(port);
        port->reset_pending = 1u;                /* never lost: applied at the recovery */
        return false;
    }
    memset(&e, 0, sizeof e);
    e.kind = (uint8_t)AM_INPUT_EV_RESET;
    port_enqueue(port, &e);
    return true;
}

bool am_input_port_push_pointing(am_input_port_t *port, am_pointing_event_t ev)
{
    am_input_ev_t e;

    if (port == NULL) {
        return false;
    }
    if (port_closed(port)) {
        port_refuse(port);
        if (ev.kind == AM_PTR_EV_DEV_STATUS) {
            /* remembered per device, the last one kept; refused motion, BTN
             * and SW are lost (R0471: no displacement is ever synthesised) */
            port->dev_pending[(ev.arg >> 1) & 1u] = (uint8_t)(ev.arg + 1u);
        }
        return false;
    }
    e.kind = (uint8_t)AM_INPUT_EV_POINTING;
    e.u.ptr = ev;
    port_enqueue(port, &e);
    return true;
}

/* R0522 (ADR-0070 D3): one record per entry-point call, right after it, with
 * its result (0 true or void, 1 false). The kind codes are the exporter's
 * (am_input_record.h); a model call outside D3's domain is AM_INREC_OTHER. */
static void port_record(am_input_port_t *port, uint32_t kind, uint32_t a, uint32_t b, int ok)
{
    am_input_record_t r;

    if (port->record != NULL) {
        r.kind = kind;
        r.a = a;
        r.b = b;
        r.result = ok ? 0u : 1u;
        port->record(port->record_ctx, &r);
    }
}

/* A key event through the model, then the observer (the guest first, R0479). */
static void port_key(am_input_port_t *port, am_kbd_event_t ev)
{
    if (port->kbd != NULL) {
        bool ok = am_kbd_post_event(port->kbd, ev);
        port_record(port, ev.kind == AM_KBD_EV_MAKE ? AM_INREC_KEY_MAKE
                        : ev.kind == AM_KBD_EV_BREAK ? AM_INREC_KEY_BREAK
                        : ev.kind == AM_KBD_EV_STATUS ? AM_INREC_KEY_STATUS : AM_INREC_OTHER,
                    ev.code, 0u, ok);
    }
    if (port->observer != NULL) {
        port->observer(port->observer_ctx, ev);
    }
}

/* The keyboard's RESET entry point (void: recorded with result 0). */
static void port_reset(am_input_port_t *port)
{
    if (port->kbd != NULL) {
        am_kbd_post_reset(port->kbd);
        port_record(port, AM_INREC_KEY_RESET, 0u, 0u, 1);
    }
}

static void port_pointing(am_input_port_t *port, am_pointing_ev_kind_t kind, uint8_t arg)
{
    am_pointing_event_t ev;

    if (port->ptr != NULL) {
        bool ok;
        ev.kind = kind;
        ev.arg = arg;
        ok = am_pointing_post(port->ptr, ev);
        port_record(port, kind == AM_PTR_EV_DX ? AM_INREC_MOUSE_DX
                        : kind == AM_PTR_EV_DY ? AM_INREC_MOUSE_DY
                        : kind == AM_PTR_EV_BTN ? AM_INREC_MOUSE_BTN
                        : kind == AM_PTR_EV_SW ? AM_INREC_JOY
                        : kind == AM_PTR_EV_DEV_STATUS ? AM_INREC_PAD_STATUS : AM_INREC_OTHER,
                    (uint32_t)kind, arg, ok);
    }
}

am_status_t am_input_port_boundary(am_input_port_t *port, am_machine_t *machine, int field_closed, uint32_t field_us)
{
    uint32_t n;
    unsigned code, d;

    if (port == NULL) {
        return AM_ERROR_INVALID_ARGUMENT;
    }

    /* 1. on the boundary that closes a field: the keyboard model's tick, then
     *    the pointing model's field hook (Manifest v2.1 Sec 17.3) */
    if (field_closed) {
        if (port->kbd != NULL) {
            am_kbd_model_tick(port->kbd, field_us);
        }
        if (port->ptr != NULL) {
            am_pointing_model_field(port->ptr);
        }
    }

    /* 2. the events in the queue when the boundary starts, in pop order: the
     *    element taken and the head advanced before the call */
    n = port->count;
    while (n > 0u) {
        am_input_ev_t e = port->q[port->head];
        port->head = (port->head + 1u) % AM_INPUT_PORT_CAP;
        port->count--;
        n--;
        switch (e.kind) {
        case AM_INPUT_EV_KEY:
            port_key(port, e.u.key);
            break;
        case AM_INPUT_EV_RESET:
            port_reset(port);
            break;
        case AM_INPUT_EV_POINTING:
            port_pointing(port, e.u.ptr.kind, e.u.ptr.arg);
            break;
        default:
            break;
        }
    }

    /* 3. the recovery, after the queue drains (D4): the flag cleared FIRST, so
     *    a refusal raised during these calls re-arms it for the next boundary;
     *    each remembered item cleared before its call */
    if (port->recovering) {
        port->recovering = 0u;
        for (code = 0u; code < 128u; code++) {
            if (bit_get(port->down, (uint8_t)code)) {
                am_kbd_event_t brk;
                bit_clr(port->down, (uint8_t)code);
                brk.kind = AM_KBD_EV_BREAK;
                brk.code = (uint8_t)code;
                port_key(port, brk);
            }
        }
        port_pointing(port, AM_PTR_EV_BTN, 0u);    /* the bridge's clear_pointing pair */
        port_pointing(port, AM_PTR_EV_SW, 0u);
        for (d = 0u; d < 2u; d++) {
            if (port->dev_pending[d] != 0u) {
                uint8_t arg = (uint8_t)(port->dev_pending[d] - 1u);
                port->dev_pending[d] = 0u;
                port_pointing(port, AM_PTR_EV_DEV_STATUS, arg);
            }
        }
        if (port->reset_pending) {
            port->reset_pending = 0u;
            port_reset(port);
        }
    }

    /* 4. /KBRST, field-granular: the machine first, then the driver's
     *    re-anchor (only on success), then the model - which alone clears the
     *    line (ks_field's normative order, check_kbd_reset.sh) */
    if (field_closed && am_kbd_reset_asserted(port->kbd)) {
        am_status_t st = am_machine_reset(machine);
        if (st == AM_OK && port->on_machine_reset != NULL) {
            port->on_machine_reset(port->reset_ctx);
        }
        am_kbd_model_reset(port->kbd);
        return st;
    }
    return AM_OK;
}
