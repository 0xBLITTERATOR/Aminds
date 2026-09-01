// ============================================================================
// Aminds - Virtual CIA-A keyboard-receive model (Solution B)
// File : am_kbd_model.h
// Role : the guest-observable contract of the keyboard as the Amiga sees it.
//
// STATUS: DRAFT / EXECUTABLE SPEC accompanying the ADR-0034 draft. This is a
// HOST-BUILDABLE skeleton (no Pico SDK, no Pi SDK). It defines the interface
// the R-a/R-b releases must implement, and it is exercised by
// test_am_kbd_model.c. am_kbd_model_ref.c is a REFERENCE implementation that
// makes the contract executable today; the real releases replace it.
//
// SCOPE (ADR-0034 D2/D3): this is the SERIAL-RECEIVE SEAM on CIA-A. Ordered
// input events arrive already keymapped (HID->Amiga raw code is done upstream,
// on the RP2040, D5). This model owns only the KEYBOARD-SIDE serial behaviour
// the guest can observe: the byte presented in SDR, the SP interrupt, the
// handshake flow-control, the power-up / lost-sync / overflow special stream,
// and the reset line. It is TRANSPORT-AGNOSTIC by construction (that is the
// whole point of B): nothing here samples KCLK/KDAT.
//
// WHAT IS *NOT* HERE, on purpose:
//   - the HID->Amiga keymap (RP2040 side; reuse am_keymap.*)
//   - Caps Lock LOCKING semantics and the Ctrl-Amiga-Amiga combo detection
//     (keyboard-side = RP2040, historically; this model just transmits the
//     codes/events it is given, and receives a distinct RESET event). This is
//     a placement REFINEMENT of ADR-0034 D3.5/D3.6 worth folding back.
//   - the physical KCLK/KDAT wire (intentionally unmodelled, ADR-0034 accuracy
//     classification).
// ============================================================================
#ifndef AM_KBD_MODEL_H
#define AM_KBD_MODEL_H

#include <stdint.h>
#include <stdbool.h>

// --- Special codes (subset). [G0]: confirm the set/values against AHRM App. G.
#define AM_KBD_SP_RESET_WARN   0x78u  // reset warning (Ctrl-A-A pressed)
#define AM_KBD_SP_LOST_SYNC    0xF9u  // last code was garbled, next is a resend
#define AM_KBD_SP_BUF_OVERFLOW 0xFAu  // keyboard output buffer overflow
#define AM_KBD_SP_POWERUP_BEG  0xFDu  // begin power-up key stream
#define AM_KBD_SP_POWERUP_END  0xFEu  // end power-up key stream
#define AM_KBD_UP_FLAG         0x80u  // bit7 of the LOGICAL byte: 1 = key up

// Handshake deadline. [G0]: 143 ms per App. G; confirm exact value/edge.
#define AM_KBD_HANDSHAKE_TIMEOUT_US  143000u

// ----------------------------------------------------------------------------
// [G0] THE ONE GROUND-TRUTH KNOB. Both the model and the oracle route every
// SDR value through this single pair, so Gate 0 confirms/corrects EXACTLY here
// and every assertion follows. PROVISIONAL, from the supplied proposal:
//   - transmission order: rotate left 1, so the up/down flag (bit7) goes LAST
//     (this is the proposal's am_encode_byte);
//   - PLUS the active-low inversion of KDAT, which the proposal handled
//     physically in the PIO and which the model must now apply explicitly, so
//     SDR holds what a real CIA would have shifted in.
// The exact recovery the guest performs (NOT+ROR vs ROR+NOT, polarity) is the
// [G0] item; encode/decode here are defined as mutual inverses so the harness
// tests the ROUND TRIP, not an unverified absolute.
// ----------------------------------------------------------------------------
static inline uint8_t am_kbd_wire_encode(uint8_t logical) {
    uint8_t rotated = (uint8_t)((logical << 1) | (logical >> 7));
    return (uint8_t)(~rotated);
}
static inline uint8_t am_kbd_wire_decode(uint8_t sdr) {
    uint8_t rotated = (uint8_t)(~sdr);
    return (uint8_t)((rotated >> 1) | (rotated << 7));
}

// --- Ordered Input Event (produced by the HAL/event boundary, ADR-0034 D2) --
typedef enum {
    AM_KBD_EV_MAKE,     // key down; code = Amiga raw key code (0x00..0x7F)
    AM_KBD_EV_BREAK,    // key up;   code = Amiga raw key code (0x00..0x7F)
    AM_KBD_EV_SPECIAL   // inject a special code as-is (code = 0x78/0xFA/...)
} am_kbd_ev_kind_t;

typedef struct {
    am_kbd_ev_kind_t kind;
    uint8_t          code;
} am_kbd_event_t;

// --- Model state. Laid out in the header (house pattern, cf. am_cia_t). ------
#define AM_KBD_FIFO_LOG2 4u
#define AM_KBD_FIFO_SIZE (1u << AM_KBD_FIFO_LOG2)   // 16 slots, 15 usable
#define AM_KBD_FIFO_MASK (AM_KBD_FIFO_SIZE - 1u)

typedef enum { AM_KBD_IDLE, AM_KBD_WAIT_HS, AM_KBD_RESYNC } am_kbd_state_t;

typedef struct am_kbd_model {
    uint8_t        fifo[AM_KBD_FIFO_SIZE];  // LOGICAL bytes awaiting transmit
    uint32_t       head, tail;
    am_kbd_state_t state;
    uint64_t       now_us, present_us;      // virtual clock (host-testable time)
    uint8_t        in_flight;               // logical byte presented in SDR
    bool           in_flight_valid;
    uint8_t        current_sdr;             // guest-visible SDR (wire-encoded)
    bool           sp_pending;              // guest-visible SP interrupt level
    uint8_t        retransmit;              // held for lost-sync resend
    bool           retransmit_valid;
    bool           pending_fa;              // an overflow $FA owes transmission
    bool           reset_asserted;          // the /KBRST line (out of band)
} am_kbd_model_t;

// --- Lifecycle --------------------------------------------------------------
void am_kbd_model_init (am_kbd_model_t *m);   // power-on: queues the power-up stream
void am_kbd_model_reset(am_kbd_model_t *m);   // machine finished /KBRST: re-power-up

// --- Inputs (from the event boundary) ---------------------------------------
// Returns false if the model's queue is full (=> it will emit $FA). D3.3.
bool am_kbd_post_event(am_kbd_model_t *m, am_kbd_event_t ev);
// Ctrl-Amiga-Amiga detected upstream: a distinct RESET, not an SDR byte. D3.6.
void am_kbd_post_reset(am_kbd_model_t *m);

// --- Time / service ---------------------------------------------------------
// Advance the virtual clock by `us` and run the serial/handshake state machine.
void am_kbd_model_tick(am_kbd_model_t *m, uint32_t us);

// --- Guest-observable outputs (what Kickstart sees) -------------------------
bool    am_kbd_sp_pending    (const am_kbd_model_t *m); // SP interrupt asserted
uint8_t am_kbd_read_sdr      (const am_kbd_model_t *m); // read SDR (wire-encoded)
void    am_kbd_guest_handshake(am_kbd_model_t *m);      // the ~85us SPMODE ack
bool    am_kbd_reset_asserted(const am_kbd_model_t *m); // /KBRST line level

// --- Test/debug accessor (not part of the guest contract) -------------------
bool    am_kbd_idle_empty(const am_kbd_model_t *m);     // nothing left to send

#endif // AM_KBD_MODEL_H
