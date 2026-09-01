// ============================================================================
// Aminds - Host oracle for the Virtual CIA-A keyboard-receive model (Sol. B)
// File : test_am_kbd_model.c
// Build: cc -std=c11 -Wall -Wextra test_am_kbd_model.c am_kbd_model_ref.c -o am_kbd_model_test
// Run  : ./am_kbd_model_test
//
// This is the CONFORMANCE CONTRACT for ADR-0034 D6. It drives the model with a
// scripted stream of Ordered Input Events and asserts every guest-observable
// behaviour (D3). It needs no Pico SDK, no Pi SDK, no hardware — it is the
// Gate 4 signal the release agent can close on its own, since bare-metal
// validation is Francesco's alone. R-a/R-b's real implementations must pass it.
//
// Each [G0] mark = a place where the assertion's ABSOLUTE truth waits on the
// Gate 0 primary-source record; the STRUCTURE it checks does not.
// ============================================================================
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include "am_kbd_model.h"

static int g_failures = 0;

#define CHECK(cond, ...) do {                        \
    if (!(cond)) {                                   \
        printf("FAIL: "); printf(__VA_ARGS__);       \
        printf("  (%s:%d)\n", __FILE__, __LINE__);   \
        g_failures++;                                \
    }                                                \
} while (0)

// A minimal "guest": whenever SP is pending, read SDR, decode it back to the
// logical byte (as Kickstart's handler would), record it, and handshake.
// Returns the number of logical bytes collected. Bounded so a stuck model can
// never hang the suite.
static int drain(am_kbd_model_t *m, uint8_t *out, int max) {
    int n = 0, guard = 0;
    while (guard++ < 200000) {
        am_kbd_model_tick(m, 10);                 // 10us steps, << handshake TO
        if (am_kbd_sp_pending(m)) {
            uint8_t sdr = am_kbd_read_sdr(m);
            if (n < max) out[n++] = am_kbd_wire_decode(sdr);
            am_kbd_guest_handshake(m);
        } else if (am_kbd_idle_empty(m)) {
            break;
        }
    }
    return n;
}

// Init, then swallow the power-up stream so scenarios start from a synced idle.
static void init_and_sync(am_kbd_model_t *m) {
    uint8_t tmp[8];
    am_kbd_model_init(m);
    (void)drain(m, tmp, 8);
}

static bool seq_eq(const uint8_t *a, const uint8_t *b, int n) {
    for (int i = 0; i < n; i++) if (a[i] != b[i]) return false;
    return true;
}
static bool seq_contains(const uint8_t *a, int n, uint8_t v) {
    for (int i = 0; i < n; i++) if (a[i] == v) return true;
    return false;
}

// R0419 Gate 0 (F-KB2) turned the knob from PROVISIONAL into CONFIRMED, so the
// absolute SDR value can now be asserted, not merely round-tripped. These are
// the numbers the AHRM's own rotation + MSB-first framing + active-low KDAT
// produce, and the numbers DiagROM's ~ror(SDR,1) recovery inverts to.
static void test_wire_absolute_values(void) {
    // 0x20 -> rol1 = 0x40 -> ~ = 0xBF
    CHECK(am_kbd_wire_encode(0x20) == 0xBF,
          "encode(0x20) must be 0xBF (rol1 then complement), got %02X\n",
          am_kbd_wire_encode(0x20));
    // The up/down flag is the LAST bit sent, so it lands in SDR bit 0.
    CHECK((am_kbd_wire_encode(0x20) & 0x01) == 0x01 &&
          (am_kbd_wire_encode(0xA0) & 0x01) == 0x00,
          "the up/down flag is SDR bit 0, inverted: down->1, up->0\n");
    // A special code takes the same rotation (node017B, F-KB5).
    // 0xFD -> rol1 = 0xFB -> ~ = 0x04
    CHECK(am_kbd_wire_encode(AM_KBD_SP_POWERUP_BEG) == 0x04,
          "encode($FD) must be 0x04 - specials share the rotation, got %02X\n",
          am_kbd_wire_encode(AM_KBD_SP_POWERUP_BEG));
    // DiagROM's recovery, spelled as DiagROM spells it, must agree.
    {
        uint8_t sdr = am_kbd_wire_encode(0x62);            // Caps Lock
        uint8_t diagrom = (uint8_t)~(uint8_t)((sdr >> 1) | (sdr << 7));
        CHECK(diagrom == 0x62,
              "DiagROM's ~ror(SDR,1) must recover the code, got %02X\n", diagrom);
    }
}

int main(void) {
    am_kbd_model_t m;
    uint8_t out[64];
    int n;

    // ---- S8. Wire transform: round-trip + structure (the [G0] knob) --------
    // ROUND TRIP holds for all 256 values regardless of the exact transform.
    for (unsigned b = 0; b < 256; b++) {
        CHECK(am_kbd_wire_decode(am_kbd_wire_encode((uint8_t)b)) == (uint8_t)b,
              "wire round-trip broken at 0x%02X\n", b);
        if (g_failures > 4) break;
    }
    // MAKE vs BREAK of the same key differ ONLY by the up flag after decode.
    CHECK(am_kbd_wire_decode(am_kbd_wire_encode(0x20)) == 0x20 &&
          am_kbd_wire_decode(am_kbd_wire_encode(0x20 | AM_KBD_UP_FLAG)) == 0xA0,
          "make/break decode mismatch\n");
    // Injectivity on a sample: distinct logical -> distinct SDR.
    CHECK(am_kbd_wire_encode(0x20) != am_kbd_wire_encode(0x21),
          "encoding not injective on 0x20/0x21\n");
    // And, since R0419's Gate 0, the ABSOLUTE values too.
    test_wire_absolute_values();

    // ---- S0. Power-up stream is exactly {$FD, $FE} (no keys down). D3.4 -----
    am_kbd_model_init(&m);
    n = drain(&m, out, 64);
    // The SYNC PHASE comes first, and its garbage character with it. node0177:
    // the keyboard "must not transmit anything until it has achieved
    // synchronization with the computer", by "slowly clocking out 1 bits ...
    // until it receives a handshake pulse". Eight logical 1s are eight
    // electrical LOWS (KDAT is active low), so SDR $00 -> decode $FF: a key
    // RELEASE, node0176's stated class. Only THEN does {$FD,$FE} follow.
    // (Corrected at R0420 Gate 2 attempt 2: expecting {$FD,$FE} alone encoded
    // a model that transmits before synchronizing, which deadlocks any guest
    // slower than 143 ms - and node0177 allows minutes.)
    CHECK(n == 3 && out[0] == 0xFF
              && out[1] == AM_KBD_SP_POWERUP_BEG && out[2] == AM_KBD_SP_POWERUP_END,
          "power-up expected {FF,FD,FE} - sync garbage then the stream - got n=%d "
          "{%02X,%02X,%02X}\n",
          n, n > 0 ? out[0] : 0, n > 1 ? out[1] : 0, n > 2 ? out[2] : 0);
    // And $F9 must NOT appear: node0177 forbids a lost-sync code after a
    // power-up or restart resync, only after a handshake time-out.
    CHECK(!seq_contains(out, n, AM_KBD_SP_LOST_SYNC),
          "power-up must NOT emit $F9 - node0177 forbids it on this path\n");

    // ---- S1. Single make -> one byte, correct code -------------------------
    init_and_sync(&m);
    CHECK(am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE, 0x20}), "post make A\n");
    n = drain(&m, out, 64);
    CHECK(n == 1 && out[0] == 0x20, "make A expected {20}, got n=%d out0=%02X\n",
          n, n ? out[0] : 0);

    // ---- S2. Make then break -> {code, code|UP} ----------------------------
    init_and_sync(&m);
    am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE,  0x20});
    am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_BREAK, 0x20});
    n = drain(&m, out, 64);
    { uint8_t exp[] = {0x20, 0xA0};
      CHECK(n == 2 && seq_eq(out, exp, 2),
            "make+break A expected {20,A0}, got n=%d\n", n); }

    // ---- S3/S4. Serialization + handshake flow-control ---------------------
    // Three keys "at once": they must leave ONE per handshake, in order, and
    // the model must NOT advance without a handshake.
    init_and_sync(&m);
    am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE, 0x20}); // A
    am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE, 0x21}); // S
    am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE, 0x22}); // D
    am_kbd_model_tick(&m, 10);
    CHECK(am_kbd_sp_pending(&m) && am_kbd_wire_decode(am_kbd_read_sdr(&m)) == 0x20,
          "serialize: first byte should be A\n");
    am_kbd_model_tick(&m, 10);   // no handshake yet
    CHECK(am_kbd_sp_pending(&m) && am_kbd_wire_decode(am_kbd_read_sdr(&m)) == 0x20,
          "flow-control: must NOT advance without a handshake\n");
    am_kbd_guest_handshake(&m); am_kbd_model_tick(&m, 10);
    CHECK(am_kbd_wire_decode(am_kbd_read_sdr(&m)) == 0x21, "serialize: second byte should be S\n");
    am_kbd_guest_handshake(&m); am_kbd_model_tick(&m, 10);
    CHECK(am_kbd_wire_decode(am_kbd_read_sdr(&m)) == 0x22, "serialize: third byte should be D\n");
    am_kbd_guest_handshake(&m); am_kbd_model_tick(&m, 10);
    CHECK(!am_kbd_sp_pending(&m) && am_kbd_idle_empty(&m), "serialize: should be idle after 3\n");

    // ---- S5. Handshake timeout -> resync -> {$F9, retransmit}. D3.3 --------
    init_and_sync(&m);
    am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE, 0x20});
    am_kbd_model_tick(&m, 10);
    CHECK(am_kbd_sp_pending(&m) && am_kbd_wire_decode(am_kbd_read_sdr(&m)) == 0x20,
          "resync setup: A presented\n");
    am_kbd_model_tick(&m, 200000);               // 200 ms: blow the 143 ms deadline
    CHECK(!am_kbd_sp_pending(&m), "resync: SP dropped after timeout\n");
    am_kbd_guest_handshake(&m);                   // the guest finally responds
    n = drain(&m, out, 64);
    { uint8_t exp[] = {AM_KBD_SP_LOST_SYNC, 0x20};
      CHECK(n == 2 && seq_eq(out, exp, 2),
            "resync expected {F9,20}, got n=%d\n", n); }

    // ---- S6. Overflow -> $FA emitted, and post_event reports the drop ------
    init_and_sync(&m);
    bool saw_full = false;
    for (int i = 0; i < 40; i++) {
        if (!am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE, 0x20})) saw_full = true;
    }
    CHECK(saw_full, "overflow: at least one post_event must report the queue full\n");
    n = drain(&m, out, 64);
    CHECK(seq_contains(out, n, AM_KBD_SP_BUF_OVERFLOW),
          "overflow: the drained stream must contain $FA\n");
    // And its POSITION, which a membership scan cannot see (R0420 Gate 2,
    // F-5): CC-39 puts $FA ahead of the codes that survived, because it
    // reports a loss that has already happened. A later release could flip
    // that and every previous spelling of this check would still pass.
    CHECK(n >= 2 && out[1] == AM_KBD_SP_BUF_OVERFLOW,
          "overflow: $FA must arrive SECOND - behind the byte already in flight "
          "and ahead of the survivors, got out[1]=%02X\n", n >= 2 ? out[1] : 0);
    // And the DEPTH itself: eleven accepted, one in flight plus ten queued.
    // THE LITERAL TEN, not AM_KBD_FIFO_DEPTH. Writing this in terms of the
    // constant it exists to pin makes it a tautology that survives any value -
    // R0372's whole subject, recurring. node0198 sources the number: "the
    // keyboard microprocessor holds keys in a 10 keycode type-ahead buffer",
    // and that buffer is separate from the byte already being transmitted
    // ("If another keystroke is received BEFORE THE PREVIOUS ONE HAS BEEN
    // ACCEPTED"), so twelve codes drain: one in flight, $FA, and ten queued.
    CHECK(n == 12,
          "overflow: exactly 12 codes must drain - 1 in flight + $FA + node0198's "
          "TEN queued - got %d\n", n);

    // ---- S7. Reset line is out-of-band, then re-power-up. D3.6 -------------
    init_and_sync(&m);
    am_kbd_post_event(&m, (am_kbd_event_t){AM_KBD_EV_MAKE, 0x20}); // in flight-ish
    am_kbd_post_reset(&m);
    CHECK(am_kbd_reset_asserted(&m), "reset: /KBRST must be asserted\n");
    // post_reset enters SYNC (the keyboard is restarting - node0179's internal
    // cold power-on), so idle_empty is legitimately false; assert the CLEARING.
    CHECK(m.head == m.tail && !am_kbd_sp_pending(&m),
          "reset: pending input must be cleared\n");
    am_kbd_model_reset(&m);                       // machine completes the reset
    CHECK(!am_kbd_reset_asserted(&m), "reset: /KBRST released after machine reset\n");
    n = drain(&m, out, 64);
    CHECK(n == 3 && out[0] == 0xFF
              && out[1] == AM_KBD_SP_POWERUP_BEG && out[2] == AM_KBD_SP_POWERUP_END,
          "reset: the keyboard RE-SYNCHRONIZES and then replays the stream - "
          "node0177 requires the phase after a restart exactly as after power-up, "
          "and node0179 requires the replay - got n=%d\n", n);
    CHECK(!seq_contains(out, n, AM_KBD_SP_LOST_SYNC),
          "reset: no $F9 after a RESTART resync either (node0177)\n");

    printf(g_failures ? "\n%d FAILURE(S)\n" : "\nAll keyboard-model oracle tests passed.\n",
           g_failures);
    return g_failures ? 1 : 0;
}
