/*
 * test_input_bridge.c - R0422 (R-c) host acceptance: the packet decoder
 * against the contract's own reference codec. encode -> byte-wise
 * resync + decode -> Ordered Input Events, the same pass/fail discipline
 * as the other oracles. No hardware.
 */
#include "aminds/am_input_bridge.h"
#include "aminds/am_packet.h"
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
#define CHECK(cond, msg) do { \
    if (cond) { printf("  [PASS] %s\n", msg); } \
    else { printf("  [FAIL] %s\n", msg); g_failures++; } \
} while (0)

typedef struct { uint8_t kind; uint8_t code; } rec_t;
typedef struct { rec_t ev[256]; int n; } recorder_t;
#define REC_RESET 0xFEu

static void on_event(void *ctx, am_kbd_event_t ev) {
    recorder_t *r = (recorder_t *)ctx;
    if (r->n < 256) { r->ev[r->n].kind = (uint8_t)ev.kind; r->ev[r->n].code = ev.code; r->n++; }
}
static void on_reset(void *ctx) {
    recorder_t *r = (recorder_t *)ctx;
    if (r->n < 256) { r->ev[r->n].kind = REC_RESET; r->ev[r->n].code = 0; r->n++; }
}
static void feed_frame(am_input_bridge_t *b, uint8_t seq, uint8_t type, uint8_t arg) {
    uint8_t f[AM_PKT_LEN]; unsigned i;
    am_pkt_encode(f, seq, type, arg);
    for (i = 0; i < AM_PKT_LEN; i++) am_input_bridge_byte(b, f[i]);
}

static void test_roundtrip_basic(void) {
    am_input_bridge_t b; recorder_t r; uint8_t seq = 0;
    printf("round-trip: encode -> decode gives the events back:\n");
    memset(&r, 0, sizeof(r));
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    feed_frame(&b, seq++, AM_PKT_STATUS, AM_PKT_STATUS_ATTACHED);
    feed_frame(&b, seq++, AM_PKT_MAKE,  0x35u);
    feed_frame(&b, seq++, AM_PKT_BREAK, 0x35u);
    feed_frame(&b, seq++, AM_PKT_RESET, 0x00u);
    CHECK(r.n == 4, "four events decoded");
    CHECK(r.ev[0].kind == AM_KBD_EV_STATUS && r.ev[0].code == AM_PKT_STATUS_ATTACHED,
          "STATUS attached first (the RP2040's bring-up packet)");
    CHECK(r.ev[1].kind == AM_KBD_EV_MAKE  && r.ev[1].code == 0x35u, "MAKE $35");
    CHECK(r.ev[2].kind == AM_KBD_EV_BREAK && r.ev[2].code == 0x35u, "BREAK $35");
    CHECK(r.ev[3].kind == REC_RESET, "RESET -> the /KBRST request, not an SDR byte");
}
static void test_exhaustive_codes(void) {
    printf("every raw code 0x00..0x7F survives make+break round-trip:\n");
    int ok = 1;
    for (unsigned c = 0; c < 128u; c++) {
        am_input_bridge_t b; recorder_t r; memset(&r, 0, sizeof(r));
        am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
        feed_frame(&b, 0, AM_PKT_MAKE,  (uint8_t)c);
        feed_frame(&b, 1, AM_PKT_BREAK, (uint8_t)c);
        if (!(r.n == 2 && r.ev[0].code == c && r.ev[1].code == c
              && r.ev[0].kind == AM_KBD_EV_MAKE && r.ev[1].kind == AM_KBD_EV_BREAK)) ok = 0;
    }
    CHECK(ok, "all 128 codes decode identically both directions");
}
static void test_byte_resync(void) {
    am_input_bridge_t b; recorder_t r; memset(&r, 0, sizeof(r));
    printf("byte-wise resync: garbage before a frame is discarded:\n");
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    am_input_bridge_byte(&b, 0x00u);
    am_input_bridge_byte(&b, 0xFFu);
    am_input_bridge_byte(&b, 0x7Eu);
    feed_frame(&b, 0, AM_PKT_MAKE, 0x20u);
    CHECK(r.n == 1 && r.ev[0].kind == AM_KBD_EV_MAKE && r.ev[0].code == 0x20u,
          "the frame after the garbage decodes; the garbage never did");
    CHECK(b.bad_sync == 3u, "the three non-FRAME_VER bytes were counted as bad_sync");
}
static void test_corrupt_frame_recovers(void) {
    am_input_bridge_t b; recorder_t r; memset(&r, 0, sizeof(r));
    uint8_t f[AM_PKT_LEN]; unsigned i;
    printf("a corrupt frame is dropped and the stream resyncs:\n");
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    am_pkt_encode(f, 0, AM_PKT_MAKE, 0x30u);
    f[4] ^= 0xFFu;
    for (i = 0; i < AM_PKT_LEN; i++) am_input_bridge_byte(&b, f[i]);
    feed_frame(&b, 1, AM_PKT_MAKE, 0x31u);
    CHECK(r.n == 1 && r.ev[0].code == 0x31u, "only the good frame decoded");
    CHECK(b.bad_frame >= 1u, "the corrupt frame was counted");
}
static void test_seq_gap_releases_all(void) {
    am_input_bridge_t b; recorder_t r; memset(&r, 0, sizeof(r));
    printf("a SEQ gap releases all held keys (a lost BREAK cannot strand one):\n");
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    feed_frame(&b, 10u, AM_PKT_MAKE, 0x40u);
    feed_frame(&b, 11u, AM_PKT_MAKE, 0x41u);
    r.n = 0;
    feed_frame(&b, 13u, AM_PKT_MAKE, 0x42u);
    CHECK(r.n == 3, "release-all synthesized two BREAKs, then the new MAKE");
    CHECK(r.ev[0].kind == AM_KBD_EV_BREAK && r.ev[0].code == 0x40u
          && r.ev[1].kind == AM_KBD_EV_BREAK && r.ev[1].code == 0x41u,
          "the held keys are released in ascending code order (deterministic)");
    CHECK(r.ev[2].kind == AM_KBD_EV_MAKE && r.ev[2].code == 0x42u,
          "then the packet that exposed the gap is applied");
    CHECK(b.seq_gaps == 1u, "the gap was counted");
}
static void test_detach_releases_and_marks_absent(void) {
    am_input_bridge_t b; recorder_t r; memset(&r, 0, sizeof(r));
    printf("STATUS detached releases held keys and marks the keyboard absent:\n");
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    feed_frame(&b, 0, AM_PKT_STATUS, AM_PKT_STATUS_ATTACHED);
    feed_frame(&b, 1, AM_PKT_MAKE, 0x50u);
    r.n = 0;
    feed_frame(&b, 2, AM_PKT_STATUS, AM_PKT_STATUS_DETACHED);
    CHECK(r.n == 2, "detach emits the held key's BREAK then the STATUS");
    CHECK(r.ev[0].kind == AM_KBD_EV_BREAK && r.ev[0].code == 0x50u,
          "the held key is released so the Amiga cannot latch a phantom");
    CHECK(r.ev[1].kind == AM_KBD_EV_STATUS && r.ev[1].code == AM_PKT_STATUS_DETACHED,
          "then STATUS detached");
    CHECK(b.present == false, "the keyboard is marked absent");
}
static void test_arg_high_bit_masked(void) {
    am_input_bridge_t b; recorder_t r; memset(&r, 0, sizeof(r));
    printf("an out-of-range ARG (bit 7 set) is masked to a 7-bit raw code:\n");
    /* am_pkt_valid does not range-check ARG - a MAKE 0x85 is a
     * well-formed frame. The raw-code space is 0x00..0x7F, so the
     * decoder masks: 0x85 -> 0x05, on both the emitted event and the
     * held-set (so release-all breaks exactly 0x05, not out of bounds). */
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    feed_frame(&b, 0, AM_PKT_MAKE, 0x85u);
    CHECK(r.n == 1 && r.ev[0].kind == AM_KBD_EV_MAKE && r.ev[0].code == 0x05u,
          "MAKE 0x85 emits code 0x05 - the high bit is masked, not passed through");
    r.n = 0;
    feed_frame(&b, 1, AM_PKT_STATUS, AM_PKT_STATUS_DETACHED);
    CHECK(r.n == 2 && r.ev[0].kind == AM_KBD_EV_BREAK && r.ev[0].code == 0x05u,
          "release-all breaks exactly 0x05 - the held-set indexed the masked code");
}

static void test_seq_wrap(void) {
    am_input_bridge_t b; recorder_t r; memset(&r, 0, sizeof(r));
    printf("SEQ wraps 0xFF->0x00 without a false gap:\n");
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    feed_frame(&b, 0xFFu, AM_PKT_MAKE, 0x60u);
    r.n = 0;
    feed_frame(&b, 0x00u, AM_PKT_MAKE, 0x61u);
    CHECK(r.n == 1 && r.ev[0].code == 0x61u && b.seq_gaps == 0u,
          "0xFF->0x00 is contiguous - no spurious release-all");
}
/* ------------------------------------------------------------------ */
/* R0474: the one counter that is not an error                         */
/* ------------------------------------------------------------------ */
static void test_packets_counted(void) {
    am_input_bridge_t b; recorder_t r; uint8_t seq = 0; unsigned i;
    printf("R0474: validated frames are counted, so silence is distinguishable:\n");
    memset(&r, 0, sizeof(r));
    am_input_bridge_init(&b, on_event, on_reset, (am_input_on_pointing_fn)0, (am_input_on_host_fn)0, &r);
    CHECK(b.packets == 0u, "a fresh bridge has accepted nothing");

    for (i = 0; i < 50u; i++) {
        feed_frame(&b, seq++, AM_PKT_MAKE, (uint8_t)(i & 0x7Fu));
    }
    CHECK(b.packets == 50u, "fifty valid frames give packets == 50 - so 'no errors' "
          "and 'no traffic' can no longer print identically, which is the ambiguity "
          "that cost R0470 three board sittings");

    /* A corrupt frame must NOT be counted as accepted. */
    {
        uint8_t f[AM_PKT_LEN]; unsigned k;
        am_pkt_encode(f, seq++, AM_PKT_MAKE, 0x20u);
        f[4] ^= 0xFFu;                      /* break the checksum */
        for (k = 0; k < AM_PKT_LEN; k++) am_input_bridge_byte(&b, f[k]);
        CHECK(b.packets == 50u, "a frame that fails validation is not counted");
        CHECK(b.bad_frame == 1u, "it is counted as a bad frame instead");
    }
}

int main(void) {
    printf("R0422 host validation: the Pi packet decoder (ADR-0034 D2)\n\n");
    test_roundtrip_basic();
    test_exhaustive_codes();
    test_byte_resync();
    test_corrupt_frame_recovers();
    test_seq_gap_releases_all();
    test_detach_releases_and_marks_absent();
    test_arg_high_bit_masked();
    test_seq_wrap();
    test_packets_counted();
    if (g_failures == 0) { printf("\nALL TESTS PASSED\n"); return 0; }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
