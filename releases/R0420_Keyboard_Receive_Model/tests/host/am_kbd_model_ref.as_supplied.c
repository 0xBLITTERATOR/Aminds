// ============================================================================
// Aminds - Virtual CIA-A keyboard-receive model (Solution B)
// File : am_kbd_model_ref.c
// Role : REFERENCE / EXECUTABLE-SPEC implementation of am_kbd_model.h.
//
// This exists so the contract in test_am_kbd_model.c runs TODAY and so the
// behaviour is pinned unambiguously. It is BEHAVIOURAL ground truth distilled
// from the supplied proposal's flow-control FSM (itself sourced to AHRM App. G)
// PLUS the ADR-0034 event-boundary shape. It is NOT the emulator's CIA: the
// real R-a/R-b implementations live in am_cia.c / the input model and must pass
// the SAME test. Every value the guest could distinguish routes through
// am_kbd_wire_encode() (the single [G0] knob in the header).
// ============================================================================
#include <string.h>
#include "am_kbd_model.h"

// --- FIFO of logical bytes awaiting transmission ----------------------------
static uint32_t fifo_count(const am_kbd_model_t *m) {
    return (m->head - m->tail) & AM_KBD_FIFO_MASK;
}
static bool fifo_push(am_kbd_model_t *m, uint8_t b) {
    uint32_t next = (m->head + 1u) & AM_KBD_FIFO_MASK;
    if (next == m->tail) return false;                 // ring exhausted
    if (fifo_count(m) >= AM_KBD_FIFO_DEPTH) return false;  // node0198: ten
    m->fifo[m->head] = b;
    m->head = next;
    return true;
}
static bool fifo_push_front(am_kbd_model_t *m, uint8_t b) {
    uint32_t prev = (m->tail - 1u) & AM_KBD_FIFO_MASK;
    if (prev == m->head) return false;          // full
    m->fifo[prev] = b;
    m->tail = prev;
    return true;
}
static bool fifo_pop(am_kbd_model_t *m, uint8_t *b) {
    if (m->tail == m->head) return false;       // empty
    *b = m->fifo[m->tail];
    m->tail = (m->tail + 1u) & AM_KBD_FIFO_MASK;
    return true;
}
static bool fifo_empty(const am_kbd_model_t *m) { return m->head == m->tail; }

// --- Present the next byte into SDR and raise SP -----------------------------
static void present(am_kbd_model_t *m, uint8_t logical) {
    m->current_sdr     = am_kbd_wire_encode(logical);
    m->in_flight       = logical;
    m->in_flight_valid = true;
    m->sp_pending      = true;
    m->present_us      = m->now_us;
    m->state           = AM_KBD_WAIT_HS;
}

// If idle, start the next transmission (overflow $FA jumps ahead of the queue).
static void try_present(am_kbd_model_t *m) {
    if (m->state != AM_KBD_IDLE) return;
    if (m->pending_fa) { m->pending_fa = false; present(m, AM_KBD_SP_BUF_OVERFLOW); return; }
    uint8_t b;
    if (fifo_pop(m, &b)) present(m, b);
}

static void queue_powerup(am_kbd_model_t *m) {
    // No keys can be down at power-on, so the stream is just BEG, END. D3.4.
    fifo_push(m, AM_KBD_SP_POWERUP_BEG);
    fifo_push(m, AM_KBD_SP_POWERUP_END);
}

// --- Lifecycle --------------------------------------------------------------
void am_kbd_model_init(am_kbd_model_t *m) {
    memset(m, 0, sizeof(*m));
    m->state = AM_KBD_IDLE;
    queue_powerup(m);
}

void am_kbd_model_reset(am_kbd_model_t *m) {
    // Machine has finished the /KBRST pulse: drop the line and re-power-up.
    bool keep_now = false; (void)keep_now;
    uint64_t now = m->now_us;
    memset(m, 0, sizeof(*m));
    m->now_us = now;
    m->state  = AM_KBD_IDLE;
    queue_powerup(m);
}

// --- Inputs -----------------------------------------------------------------
bool am_kbd_post_event(am_kbd_model_t *m, am_kbd_event_t ev) {
    uint8_t logical;
    switch (ev.kind) {
        case AM_KBD_EV_MAKE:    logical = (uint8_t)(ev.code & 0x7Fu);                    break;
        case AM_KBD_EV_BREAK:   logical = (uint8_t)((ev.code & 0x7Fu) | AM_KBD_UP_FLAG); break;
        case AM_KBD_EV_RESET:   am_kbd_post_reset(m); return true;
        case AM_KBD_EV_STATUS:
            /* Detach implies release-all. The model has no key-state
             * table (it is transport-agnostic and receives already-
             * serialized events), so there is nothing to release here;
             * R-b decides whether release-all is the boundary's job or
             * the model's. Attach is a no-op. */
            return true;
        default: return false;
    }
    if (!fifo_push(m, logical)) {
        // Buffer overflow: the keyboard announces $FA (D3.3). The overflowing
        // event is dropped and $FA goes ahead of the survivors (CC-39).
        m->pending_fa = true;
        try_present(m);
        return false;
    }
    // BROUGHT INTO AGREEMENT WITH THE REAL MODEL at R0420's Gate 2. This
    // sketch presented lazily, at the next tick; the real model presents on
    // arrival. The difference is guest-visible in exactly one place and the
    // strengthened oracle found it: the keyboard's capacity is the 10-keycode
    // type-ahead buffer (node0198) PLUS whatever is already being transmitted,
    // so eleven events are accepted, not ten. Presenting lazily loses that one.
    try_present(m);
    return true;
}

void am_kbd_post_reset(am_kbd_model_t *m) {
    // Distinct reset line (D3.6). Clear anything in flight; assert /KBRST.
    m->reset_asserted   = true;
    m->head = m->tail   = 0;
    m->in_flight_valid  = false;
    m->retransmit_valid = false;
    m->pending_fa       = false;
    m->sp_pending       = false;
    m->state            = AM_KBD_IDLE;
}

// --- Time / service ---------------------------------------------------------
void am_kbd_model_tick(am_kbd_model_t *m, uint32_t us) {
    m->now_us += us;

    if (m->state == AM_KBD_WAIT_HS &&
        (m->now_us - m->present_us) > AM_KBD_HANDSHAKE_TIMEOUT_US) {
        // No handshake within the deadline: the guest is mid-frame. The wire
        // resync (clocking '1' bits) is not modelled under B (no wire); what
        // the guest observes on recovery is $F9 + the retransmit, so we hold
        // the byte and wait for the late handshake. D3.3 / accuracy note.
        if (m->in_flight_valid) { m->retransmit = m->in_flight; m->retransmit_valid = true; }
        m->in_flight_valid = false;
        m->sp_pending      = false;
        m->state           = AM_KBD_RESYNC;
    }

    try_present(m);
}

// --- Guest-observable outputs ----------------------------------------------
bool    am_kbd_sp_pending    (const am_kbd_model_t *m) { return m->sp_pending; }
uint8_t am_kbd_read_sdr      (const am_kbd_model_t *m) { return m->current_sdr; }
bool    am_kbd_reset_asserted(const am_kbd_model_t *m) { return m->reset_asserted; }

void am_kbd_guest_handshake(am_kbd_model_t *m) {
    if (m->state == AM_KBD_WAIT_HS) {
        // Byte acknowledged; deliver the next.
        m->in_flight_valid = false;
        m->sp_pending      = false;
        m->state           = AM_KBD_IDLE;
        try_present(m);
    } else if (m->state == AM_KBD_RESYNC) {
        // The late handshake restores sync: announce $F9, then the resend.
        if (m->retransmit_valid) {
            fifo_push_front(m, m->retransmit);        // resend byte (after F9)
            fifo_push_front(m, AM_KBD_SP_LOST_SYNC);  // F9 goes out first
            m->retransmit_valid = false;
        }
        m->sp_pending = false;
        m->state      = AM_KBD_IDLE;
        try_present(m);
    }
    // Handshake while IDLE is a guest quirk; ignored (no byte in flight).
}

bool am_kbd_idle_empty(const am_kbd_model_t *m) {
    return m->state == AM_KBD_IDLE && fifo_empty(m) && !m->pending_fa;
}
