/*
 * test_dm_bridge.c - R0564 T-BRIDGE (ADR-0086 Acceptance 4, D1.4; spec 3.2, 10.2): the bridge's fourth sink. NULL on_host drops (counted);
 * a sink receives MENU once per packet; `host` and `host_reserved` count; a HOST packet leaves held[] and `present` untouched and calls no
 * release-all; the SEQ-gap rule before a HOST packet still releases the held keys and clears the pointing words. (The existing cases of
 * tests/machine/test_input_bridge.c run on the new signature there.)
 */
#include "aminds/am_packet.h"
#include "aminds/am_input_bridge.h"
#include "dm_test.h"

#define MAXEV 32
typedef struct { unsigned n; unsigned ev[MAXEV]; unsigned host; } rec_t;   /* (family<<16)|(kind<<8)|arg */
static void on_ev(void *c, am_kbd_event_t e) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (1u << 16) | ((unsigned)e.kind << 8) | e.code; }
static void on_rs(void *c) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (2u << 16); }
static void on_pt(void *c, am_pointing_event_t e) { rec_t *r = c; if (r->n < MAXEV) r->ev[r->n++] = (3u << 16) | ((unsigned)e.kind << 8) | e.arg; }
static void on_host(void *c, uint8_t fn) { rec_t *r = c; r->host++; if (r->n < MAXEV) r->ev[r->n++] = (4u << 16) | fn; }

static void frame(am_input_bridge_t *b, uint8_t seq, uint8_t type, uint8_t arg)
{
    uint8_t f[AM_PKT_LEN]; unsigned i;
    am_pkt_encode(f, seq, type, arg);
    for (i = 0; i < AM_PKT_LEN; i++) am_input_bridge_byte(b, f[i]);
}
static int heldbit(const am_input_bridge_t *b, uint8_t c) { return (b->held[(c & 0x7Fu) >> 3] >> (c & 7u)) & 1u; }

int main(void)
{
    am_input_bridge_t b;
    rec_t r;
    uint8_t held_before[16];
    unsigned k;

    SECTION("NULL on_host: the packet is counted and dropped");
    memset(&r, 0, sizeof r);
    am_input_bridge_init(&b, on_ev, on_rs, on_pt, (am_input_on_host_fn)0, &r);
    frame(&b, 0u, AM_PKT_HOST, AM_PKT_HOST_MENU);
    frame(&b, 1u, AM_PKT_HOST, 0x11u);
    CHECK(b.host == 1u && b.host_reserved == 1u && r.n == 0u, "counted (host 1, reserved 1), nothing delivered");

    SECTION("a sink receives MENU once per packet");
    memset(&r, 0, sizeof r);
    am_input_bridge_init(&b, on_ev, on_rs, on_pt, on_host, &r);
    frame(&b, 0u, AM_PKT_HOST, AM_PKT_HOST_MENU);
    frame(&b, 1u, AM_PKT_HOST, AM_PKT_HOST_MENU);
    frame(&b, 2u, AM_PKT_HOST, 0x90u);
    CHECK(r.host == 2u && b.host == 2u && b.host_reserved == 1u, "two MENU delivered, one reserved code counted (got sink %u, host %u, reserved %u)", r.host, b.host, b.host_reserved);
    CHECK(r.n == 2u && r.ev[0] == ((4u << 16) | AM_PKT_HOST_MENU) && r.ev[1] == r.ev[0], "only the two host events, nothing else");

    SECTION("HOST touches neither held[] nor present, and calls no release-all");
    memset(&r, 0, sizeof r);
    am_input_bridge_init(&b, on_ev, on_rs, on_pt, on_host, &r);
    frame(&b, 0u, AM_PKT_STATUS, AM_PKT_STATUS_ATTACHED);
    frame(&b, 1u, AM_PKT_MAKE, 0x20u);
    frame(&b, 2u, AM_PKT_MAKE, 0x45u);
    memcpy(held_before, b.held, sizeof held_before);
    k = r.n;
    frame(&b, 3u, AM_PKT_HOST, AM_PKT_HOST_MENU);
    CHECK(memcmp(held_before, b.held, sizeof held_before) == 0, "held[] unchanged by HOST");
    CHECK(b.present, "present unchanged by HOST");
    CHECK(r.n == k + 1u && r.ev[k] == ((4u << 16) | AM_PKT_HOST_MENU), "the HOST packet delivered only the host event (no BREAK synthesised)");
    CHECK(heldbit(&b, 0x20u) && heldbit(&b, 0x45u), "the held keys are still held");
    frame(&b, 4u, AM_PKT_BREAK, 0x20u);
    CHECK(!heldbit(&b, 0x20u) && b.seq_gaps == 0u, "the stream goes on in sequence after HOST (no gap counted)");

    SECTION("a SEQ gap before a HOST packet still releases the keys and clears the pointing words");
    memset(&r, 0, sizeof r);
    am_input_bridge_init(&b, on_ev, on_rs, on_pt, on_host, &r);
    frame(&b, 10u, AM_PKT_MAKE, 0x21u);
    k = r.n;
    frame(&b, 12u, AM_PKT_HOST, AM_PKT_HOST_MENU);   /* SEQ 11 lost */
    CHECK(b.seq_gaps == 1u, "the gap is counted");
    CHECK(r.n == k + 4u, "four events after the gap: the BREAK, BTN 0, SW 0, then the host event (got %u)", r.n - k);
    CHECK(r.ev[k] == ((1u << 16) | ((unsigned)AM_KBD_EV_BREAK << 8) | 0x21u), "the gap released raw 0x21");
    CHECK(r.ev[k + 1] == ((3u << 16) | ((unsigned)AM_PTR_EV_BTN << 8)) && r.ev[k + 2] == ((3u << 16) | ((unsigned)AM_PTR_EV_SW << 8)), "clear_pointing's BTN 0, SW 0");
    CHECK(r.ev[k + 3] == ((4u << 16) | AM_PKT_HOST_MENU), "then the host event");
    CHECK(!heldbit(&b, 0x21u), "the key is no longer held");
    return dm_done("T-BRIDGE");
}
