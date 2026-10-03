// ============================================================================
// Aminds - Virtual CIA-A keyboard-receive model (Solution B)
// File : am_kbd_model.h
// Role : the guest-observable contract of the keyboard as the Amiga sees it.
//
// STATUS: the CONFORMANCE CONTRACT for the R-b keyboard-receive model, scoped
// IN by R0419 and registered in `verify` so it cannot drift while R-b is built
// against it. Host-buildable (no Pico SDK, no Pi SDK). the real model
// (src/machine/am_kbd_model.c) is the thing under test; the supplied reference
// was retired at R0420's Gate 2 and survives as-supplied in the release folder.
//
// ADR-0034 is RATIFIED (2026-08-29), D1 and D9 included. Where this header and
// the ADR disagree, THE ADR WINS and this file is the defect - which is how
// R0419's Gate 2 found the event-kind and buffer-depth defects below, and how
// R0420's Gate 2 found that the synchronization phase D9.4 requires was absent.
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
//     codes/events it is given, and receives a distinct RESET event). ADR-0034
//     rev 1 folded this placement in; node0175 later CONFIRMED it (F-KB9).
//   - the physical KCLK/KDAT wire (intentionally unmodelled, ADR-0034 accuracy
//     classification).
// ============================================================================
#ifndef AM_KBD_MODEL_H
#define AM_KBD_MODEL_H

#include <stdint.h>
#include <stdbool.h>

// --- Special codes. CONFIRMED verbatim against AHRM node017B (F-KB5), which
// also settles the open question: "The special codes are 8-bit numbers; there
// is no up/down flag associated with them. However, the transmission bit order
// is the same as previously described" - they DO travel through the rotation.
#define AM_KBD_SP_RESET_WARN   0x78u  // reset warning (Ctrl-A-A pressed)
#define AM_KBD_SP_LOST_SYNC    0xF9u  // last code was garbled, next is a resend
#define AM_KBD_SP_BUF_OVERFLOW 0xFAu  // keyboard output buffer overflow
#define AM_KBD_SP_POWERUP_BEG  0xFDu  // begin power-up key stream
#define AM_KBD_SP_POWERUP_END  0xFEu  // end power-up key stream
#define AM_KBD_UP_FLAG         0x80u  // bit7 of the LOGICAL byte: 1 = key up

// Handshake deadline. CONFIRMED (F-KB7): node0176 - "If the handshake pulse
// does not arrive within 143 ms of the last clock of the transmission, the
// keyboard will assume that the computer is still waiting ... and is therefore
// out of sync."
#define AM_KBD_HANDSHAKE_TIMEOUT_US  143000u

// ----------------------------------------------------------------------------
// THE ONE GROUND-TRUTH KNOB - **[G0] DISCHARGED at R0419's Gate 0** (finding
// F-KB2; record: releases/R0419_CIA_A_Serial_Shift/docs/). The provisional
// value from the supplied proposal was CONFIRMED UNCHANGED. Its three legs:
//
//   1. Rotation, transcribed. AHRM node0173: "All codes transmitted to the
//      computer are rotated one bit before transmission. The transmitted order
//      is therefore 6-5-4-3-2-1-0-7" - the up/down flag last.
//   2. MSB-first framing, transcribed. node0140: "SDR data is shifted out MSB
//      first. Serial input data should appear in this same format." So the
//      first bit received lands in SDR bit 7, and (1)+(2) compose to exactly
//      rotate-left-by-one.
//   3. Polarity, DERIVED (the corpus never writes "SDR holds the complement").
//      node0173: "The KDAT line is active low; that is, a high level (+5V) is
//      interpreted as 0, and a low level (0V) is interpreted as 1"; node0197
//      wires KDAT to the CIA's SP pin; node013F shifts the pin's level in. So
//      a data bit of 1 arrives as an electrical low and shifts in as 0.
//
//   Family B corroboration (DiagROM, approved as a cross-check at R0415):
//   its own keyboard read is `raw = ~((raw >> 1) | (raw << 7))`, i.e.
//   code = ~ror(SDR,1). Complement and rotation commute, so that inverts to
//   SDR = ~rol(code,1) - identical to the derived value. A Family A
//   derivation and an independent Family B implementation agree.
//
// Both the model and the oracle route every SDR value through this pair, so
// nothing downstream re-derives it. The absolute value is now asserted
// directly in test_am_kbd_model.c, not merely round-tripped.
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
// ADR-0034 D2 fixes the kinds as {MAKE, BREAK, RESET, STATUS}, and fixes that
// the keyboard SPECIAL codes are NOT transported - they are generated inside
// this model as consequences of the keyboard<->Amiga serial contract. Revisions
// before R0419's Gate 2 carried an AM_KBD_EV_SPECIAL "inject a special code
// as-is" kind, which contradicted D2 outright and was a transport for $78 - the
// one code D3.6 refuses to model for the A500. Removed (Gate 2 finding F-5).
typedef enum {
    AM_KBD_EV_MAKE,     // key down; code = Amiga raw key code (0x00..0x7F)
    AM_KBD_EV_BREAK,    // key up;   code = Amiga raw key code (0x00..0x7F)
    AM_KBD_EV_RESET,    // Ctrl-Amiga-Amiga, detected keyboard-side (D3.6).
                        // NOT an SDR byte: see am_kbd_post_reset.
    AM_KBD_EV_STATUS    // keyboard attach/detach; code = 1 attached, 0 detached.
                        // Detach implies release-all (packet contract 3).
} am_kbd_ev_kind_t;

typedef struct {
    am_kbd_ev_kind_t kind;
    uint8_t          code;
} am_kbd_event_t;

// --- Model state. Laid out in the header (house pattern, cf. am_cia_t). ------
// CAPACITY IS SOURCED (F-KB11). node0198: "If another keystroke is received
// before the previous one has been accepted by the processor, the keyboard
// microprocessor holds keys in a 10 keycode type-ahead buffer." Ten is the
// hardware's depth; the 16-slot array is only the power-of-two allocation that
// makes the ring mask cheap. Drafts before R0419's Gate 2 exposed 15 usable
// slots - the depth Gate 0 had already found wrong (finding F-5).
//
// STILL A CONVENTION, for R-b to row: which entry is dropped when the buffer
// fills, and whether $FA displaces or follows the queue, is stated NOWHERE in
// the corpus. Only the depth is sourced.
#define AM_KBD_FIFO_LOG2  4u
#define AM_KBD_FIFO_SIZE  (1u << AM_KBD_FIFO_LOG2)   // allocation only
#define AM_KBD_FIFO_MASK  (AM_KBD_FIFO_SIZE - 1u)
#define AM_KBD_FIFO_DEPTH 10u                        // node0198, the real limit

// AM_KBD_SYNC is R0420 rev 2's addition, and node0177 is why: "Whenever the
// keyboard is powered up (or restarted), it MUST NOT TRANSMIT ANYTHING until it
// has achieved synchronization with the computer. The way it does this is by
// slowly clocking out 1 bits ... until it receives a handshake pulse." The
// manual then anticipates the exact case that broke rev 1: "the keyboard may
// continue this process for SEVERAL MINUTES as the computer struggles to boot
// up and get running. The keyboard must continue clocking out 1s for however
// long is necessary." A model that presents $FD at t=0 and gives up 143 ms
// later deadlocks on any guest slower than that - which is every real boot.
typedef enum {
    AM_KBD_IDLE,
    AM_KBD_WAIT_HS,
    AM_KBD_SYNC,     // power-up/restart: clocking 1 bits, transmitting nothing
    AM_KBD_RESYNC    // handshake timeout: same clocking, then $F9 + retransmit
} am_kbd_state_t;

struct am_cia;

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
    // R0420: the optional CIA binding. When set, presenting a byte clocks it
    // bit by bit through R0419's serial receiver and the handshake is detected
    // from the SP pin the guest actually drives, instead of from a direct call.
    struct am_cia *cia;
    uint64_t       sync_us;                 // when the last sync bit was clocked
    uint8_t        sync_bits;               // sync 1-bits clocked so far, 0..7
} am_kbd_model_t;

// Bind (or unbind, with NULL) a CIA. Optional: unbound, the model is the pure
// behavioural contract the oracle drives directly.
void am_kbd_bind(am_kbd_model_t *m, struct am_cia *cia);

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
// --- R0521 (ADR-0069 D5): the model's state for the barrier hash ----------
// FNV-1a 64 continued from `h` over every member BY NAME (never the struct's
// bytes, so no padding enters), enums and bools widened to uint32_t, the host
// pointer `cia` excluded. The driver folds the result into am_line_t's
// model_hash; nothing in the model calls it.
uint64_t am_kbd_model_hash(const am_kbd_model_t *m, uint64_t h);

#endif // AM_KBD_MODEL_H
