/*
 * test_dm_packet.c - R0564 T-PKT (ADR-0086 Acceptance 1, D1.2, D1.7; spec 3.1, 10.2): the codec with the HOST type. The constants; the
 * bound (0x0A valid, 0x0B invalid); for every ARG 0x00..0xFF the round trip (encode, the bytes fed one at a time through the bridge's
 * resync and am_pkt_valid, the decode); the 256 ARGs partition into 1 accepted (0x10) and 255 reserved, counted by the bridge.
 */
#include "aminds/am_packet.h"
#include "aminds/am_input_bridge.h"
#include "dm_test.h"

typedef struct { unsigned host_calls; uint8_t last; unsigned ev, rs, pt; } sink_t;
static void on_ev(void *c, am_kbd_event_t e) { (void)e; ((sink_t *)c)->ev++; }
static void on_rs(void *c) { ((sink_t *)c)->rs++; }
static void on_pt(void *c, am_pointing_event_t e) { (void)e; ((sink_t *)c)->pt++; }
static void on_host(void *c, uint8_t fn) { ((sink_t *)c)->host_calls++; ((sink_t *)c)->last = fn; }

int main(void)
{
    uint8_t f[AM_PKT_LEN];
    unsigned arg, accepted = 0, reserved = 0, i;
    am_input_bridge_t b;
    sink_t s;

    SECTION("the constants");
    CHECK(AM_PKT_HOST == 0x0A, "AM_PKT_HOST == 0x0A");
    CHECK(AM_PKT_HOST_MENU == 0x10u, "AM_PKT_HOST_MENU == 0x10");
    CHECK(AM_PKT_HOST == AM_PKT_DEV_STATUS + 1, "HOST is the type after DEV_STATUS (A1's extension, inside the v1 frame)");

    SECTION("the bound");
    am_pkt_encode(f, 7u, AM_PKT_HOST, AM_PKT_HOST_MENU);
    CHECK(am_pkt_valid(f), "a HOST frame is valid");
    am_pkt_encode(f, 7u, (uint8_t)(AM_PKT_HOST + 1), 0x10u);
    CHECK(!am_pkt_valid(f), "type 0x0B is invalid");
    am_pkt_encode(f, 7u, 0x00u, 0x10u);
    CHECK(!am_pkt_valid(f), "type 0x00 is invalid");
    am_pkt_encode(f, 7u, AM_PKT_HOST, 0x10u);
    f[4] ^= 1u;
    CHECK(!am_pkt_valid(f), "a HOST frame with a bad checksum is invalid");

    SECTION("every ARG: the round trip through the bridge, one byte at a time");
    for (arg = 0; arg < 256u; arg++) {
        memset(&s, 0, sizeof s);
        am_input_bridge_init(&b, on_ev, on_rs, on_pt, on_host, &s);
        am_pkt_encode(f, (uint8_t)arg, AM_PKT_HOST, (uint8_t)arg);
        CHECK(f[0] == AM_PKT_FRAME_VER && f[2] == AM_PKT_HOST && f[3] == (uint8_t)arg && f[4] == (uint8_t)(f[0] ^ f[1] ^ f[2] ^ f[3]), "encode ARG 0x%02x", arg);
        CHECK(am_pkt_valid(f), "ARG 0x%02x valid", arg);
        for (i = 0; i < AM_PKT_LEN; i++) am_input_bridge_byte(&b, f[i]);
        CHECK(b.packets == 1u && b.bad_frame == 0u && b.bad_sync == 0u, "ARG 0x%02x: one packet accepted, no bad frame", arg);
        CHECK(s.ev == 0u && s.rs == 0u && s.pt == 0u, "ARG 0x%02x: no keyboard, reset or pointing event", arg);
        if (arg == AM_PKT_HOST_MENU) {
            CHECK(b.host == 1u && b.host_reserved == 0u && s.host_calls == 1u && s.last == AM_PKT_HOST_MENU, "MENU: host counted, the sink called with 0x10");
            accepted++;
        } else {
            CHECK(b.host == 0u && b.host_reserved == 1u && s.host_calls == 0u, "ARG 0x%02x: reserved - ignored and counted, the sink not called", arg);
            reserved++;
        }
    }
    CHECK(accepted == 1u && reserved == 255u, "the 256 ARGs partition into 1 accepted and 255 reserved (got %u, %u)", accepted, reserved);

    SECTION("a byte-wise resync before a HOST frame (noise, then the frame)");
    memset(&s, 0, sizeof s);
    am_input_bridge_init(&b, on_ev, on_rs, on_pt, on_host, &s);
    am_input_bridge_byte(&b, 0x00u);
    am_input_bridge_byte(&b, 0x55u);
    am_pkt_encode(f, 1u, AM_PKT_HOST, AM_PKT_HOST_MENU);
    for (i = 0; i < AM_PKT_LEN; i++) am_input_bridge_byte(&b, f[i]);
    CHECK(b.bad_sync == 2u && b.host == 1u && s.host_calls == 1u, "two noise bytes counted as bad_sync, then the HOST frame decoded");
    return dm_done("T-PKT");
}
