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
 * R0524 (ADR-0068 Amendment A1): the port has two halves. The HOST half
 * (the pushes, port_take and their helpers) gathers and publishes; the
 * MACHINE half (am_input_port_boundary and what it calls) pulls the
 * publication through port_take, the one hand-off, at a line boundary. Every
 * member of am_input_port_t has one owner (the tags in the header);
 * tests/check_component_observation.sh checks the split.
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
#ifdef AM_CORES_USB_PAD2
            port->dev_pending[am_input_dev_class(ev.arg)] = (uint8_t)(ev.arg + 1u);   /* R0578 (ADR-0068 A3.1): per class */
#else
            port->dev_pending[(ev.arg >> 1) & 1u] = (uint8_t)(ev.arg + 1u);
#endif
        }
        return false;
    }
    e.kind = (uint8_t)AM_INPUT_EV_POINTING;
    e.u.ptr = ev;
    port_enqueue(port, &e);
    return true;
}

/* R0564 (ADR-0086 D2.4): the disk menu's release of the guest's held keys at
 * its open. A host-group function: it reads and writes only [host] members
 * (through the existing push path) and calls no model, no callback and no
 * machine-half function. A refused BREAK leaves the bit in `down` for the
 * recovery, exactly as any refused BREAK does; out_codes reports it all the
 * same, so the menu owns it and drops the later physical BREAK. */
unsigned am_input_port_release_held(am_input_port_t *port, uint8_t keep, uint8_t out_codes[16])
{
    unsigned code, n = 0u;

    if (out_codes != NULL) {
        memset(out_codes, 0, 16u);
    }
    if (port == NULL) {
        return 0u;
    }
    for (code = 0u; code < 128u; code++) {
        if (code == (unsigned)keep || !bit_get(port->down, (uint8_t)code)) {
            continue;
        }
        if (out_codes != NULL) {
            bit_set(out_codes, (uint8_t)code);
        }
        n++;
        {
            am_kbd_event_t ev;
            ev.kind = AM_KBD_EV_BREAK;
            ev.code = (uint8_t)code;
            (void)am_input_port_push_key(port, ev);
        }
    }
    return n;
}

/* R0564 (ADR-0086 D2.4): one bit of `down`. A host-group read. */
bool am_input_port_key_down(const am_input_port_t *port, uint8_t code)
{
    if (port == NULL) {
        return false;
    }
    return bit_get(port->down, (uint8_t)(code & 0x7Fu)) != 0;
}

typedef enum {
    TAKE_START,      /* nothing taken yet: fix the queue's length */
    TAKE_QUEUE,      /* the queue's events, then the end-of-queue test */
    TAKE_DOWN,       /* the BREAK scan over `down`, codes ascending */
    TAKE_BTN,        /* pointing BTN 0 */
    TAKE_SW,         /* pointing SW 0 */
#ifdef AM_CORES_USB_PAD2
    TAKE_SW2,        /* R0578 (ADR-0068 A3.2): player 2's SW 0x40 */
    TAKE_DEV,        /* R0578: the remembered DEV_STATUS, class 2, then 1, then 0 */
#else
    TAKE_DEV,        /* the remembered DEV_STATUS, device 0 then 1 */
#endif
    TAKE_RESET,      /* RESET, if one was refused */
    TAKE_DONE        /* exhausted: every later call is false */
} port_take_stage_t;

typedef struct {     /* the machine half's: on the boundary's stack, zeroed at entry */
    uint32_t n;      /* queued events left to take (fixed at TAKE_START) */
    uint8_t  stage;  /* a port_take_stage_t */
    uint8_t  code;   /* the BREAK scan's next raw code */
    uint8_t  dev;    /* the DEV_STATUS scan's next device */
} port_cursor_t;

/* R0524 (ADR-0068 A1.D2): the host half's ONE hand-off, and the only place
 * the queue is popped. Each call yields the next event of the publication, or
 * false when it is exhausted: first the queue's events (their number fixed at
 * the first call, D3), then, if a refusal is pending, the recovery (D4) in its
 * order - a BREAK for every `down` key ascending, BTN 0, SW 0, each
 * remembered DEV_STATUS (device 0, then 1), then the RESET if one was refused.
 * The cursor is the machine half's: it lives on the boundary's stack, zeroed
 * at entry, and the host half keeps nothing between calls. Each change of a
 * host-owned word that an event reflects is made BEFORE the call returns that
 * event: the head advanced and `count` decremented (so a push from a callback
 * cannot corrupt the queue and waits for the next boundary); the flag
 * `recovering` cleared, at the end of the queue and before the first recovery
 * event (so a refusal raised during the recovery re-arms it for the next
 * boundary); the `down` bit, `dev_pending[d]` and `reset_pending` cleared
 * before their events. It reads and writes only host-owned members, calls no
 * model, no callback and no machine-half function. */
static bool port_take(am_input_port_t *port, port_cursor_t *cur, am_input_ev_t *out)
{
    memset(out, 0, sizeof *out);
    if (cur->stage == TAKE_START) {
        cur->n = port->count;
        cur->stage = TAKE_QUEUE;
    }
    if (cur->stage == TAKE_QUEUE) {
        if (cur->n > 0u) {
            *out = port->q[port->head];
            port->head = (port->head + 1u) % AM_INPUT_PORT_CAP;
            port->count--;
            cur->n--;
            return true;
        }
        if (!port->recovering) {
            cur->stage = TAKE_DONE;
            return false;
        }
        port->recovering = 0u;
        cur->stage = TAKE_DOWN;
        cur->code = 0u;
    }
    if (cur->stage == TAKE_DOWN) {
        while (cur->code < 128u) {
            uint8_t code = cur->code++;
            if (bit_get(port->down, code)) {
                bit_clr(port->down, code);
                out->kind = (uint8_t)AM_INPUT_EV_KEY;
                out->u.key.kind = AM_KBD_EV_BREAK;
                out->u.key.code = code;
                return true;
            }
        }
        cur->stage = TAKE_BTN;
    }
    if (cur->stage == TAKE_BTN) {
        cur->stage = TAKE_SW;
        out->kind = (uint8_t)AM_INPUT_EV_POINTING;     /* the bridge's clear_pointing pair */
        out->u.ptr.kind = AM_PTR_EV_BTN;
        out->u.ptr.arg = 0u;
        return true;
    }
#ifdef AM_CORES_USB_PAD2
    if (cur->stage == TAKE_SW) {
        cur->stage = TAKE_SW2;
        out->kind = (uint8_t)AM_INPUT_EV_POINTING;
        out->u.ptr.kind = AM_PTR_EV_SW;
        out->u.ptr.arg = 0u;
        return true;
    }
    if (cur->stage == TAKE_SW2) {
        cur->stage = TAKE_DEV;
        cur->dev = 0u;
        out->kind = (uint8_t)AM_INPUT_EV_POINTING;     /* R0578 (ADR-0068 A3.2): player 2's word cleared, the owner untouched */
        out->u.ptr.kind = AM_PTR_EV_SW;
        out->u.ptr.arg = AM_PKT_SW_P2;
        return true;
    }
    if (cur->stage == TAKE_DEV) {
        while (cur->dev < 3u) {
            uint8_t d = (uint8_t)(2u - cur->dev++);       /* R0578 (ADR-0068 A3.2, G2-8): the classes 2, 1, 0 - a remembered mouse attach applied LAST */
            if (port->dev_pending[d] != 0u) {
                uint8_t arg = (uint8_t)(port->dev_pending[d] - 1u);
                port->dev_pending[d] = 0u;
                out->kind = (uint8_t)AM_INPUT_EV_POINTING;
                out->u.ptr.kind = AM_PTR_EV_DEV_STATUS;
                out->u.ptr.arg = arg;
                return true;
            }
        }
        cur->stage = TAKE_RESET;
    }
#else
    if (cur->stage == TAKE_SW) {
        cur->stage = TAKE_DEV;
        cur->dev = 0u;
        out->kind = (uint8_t)AM_INPUT_EV_POINTING;
        out->u.ptr.kind = AM_PTR_EV_SW;
        out->u.ptr.arg = 0u;
        return true;
    }
    if (cur->stage == TAKE_DEV) {
        while (cur->dev < 2u) {
            uint8_t d = cur->dev++;
            if (port->dev_pending[d] != 0u) {
                uint8_t arg = (uint8_t)(port->dev_pending[d] - 1u);
                port->dev_pending[d] = 0u;
                out->kind = (uint8_t)AM_INPUT_EV_POINTING;
                out->u.ptr.kind = AM_PTR_EV_DEV_STATUS;
                out->u.ptr.arg = arg;
                return true;
            }
        }
        cur->stage = TAKE_RESET;
    }
#endif
    if (cur->stage == TAKE_RESET) {
        cur->stage = TAKE_DONE;
        if (port->reset_pending) {
            port->reset_pending = 0u;
            out->kind = (uint8_t)AM_INPUT_EV_RESET;
            return true;
        }
    }
    return false;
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

    /* 2.-3. the host half's publication, pulled through its one hand-off in
     *    D3/D4's order (the queue's events, then the recovery), each event
     *    through the one dispatch: the observer after the model (R0479), the
     *    record sink after each model call (ADR-0070 D3) */
    {
        port_cursor_t cur;
        am_input_ev_t e;

        memset(&cur, 0, sizeof cur);
        while (port_take(port, &cur, &e)) {
            switch (e.kind) {
            case AM_INPUT_EV_KEY:      port_key(port, e.u.key); break;
            case AM_INPUT_EV_RESET:    port_reset(port); break;
            case AM_INPUT_EV_POINTING: port_pointing(port, e.u.ptr.kind, e.u.ptr.arg); break;
            default: break;
            }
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
