/*
 * test_dm_firmware.c - R0564 T-FW (ADR-0086 Acceptance 3, D1.1, D1.3; spec 2.1, 10.2): F12 on the RP2040. Built from the firmware's
 * host-tested modules (am_hid_report, am_keymap, am_hostmap, am_kbd_state, am_packetizer) and the Pi's bridge, as test_rp2040_firmware is.
 *
 *   - F12 (usage 0x45) gives ONE HOST packet (type 0x0A, ARG 0x10) on the press and none on the release;
 *   - a repeated identical report gives none; no MAKE or BREAK is ever sent for F12;
 *   - the first report after am_hid_report_init with F12 held gives one HOST;
 *   - the rollover rule: no edge from a rollover report (F12 held through it is not pressed again);
 *   - with `host == NULL` F12 gives nothing;
 *   - the bytes through the packetizer decode on the Pi bridge to `host == 1`;
 *   - the host map: 0x45 -> MENU and every other usage AM_HOST_NONE; the keymap still leaves F11 and F12 unmapped as keys.
 */
#include "am_hid_report.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_kbd_state.h"
#include "am_packetizer.h"
#include "aminds/am_input_bridge.h"
#include "dm_test.h"

#define F12 HID_USAGE_F12
#define USAGE_A 0x04u     /* HID 'a' */

typedef struct { unsigned n; am_kbd_out_t out[64]; } emits_t;
static emits_t g_em;
static am_kbd_mcu_t g_mcu;
static uint8_t g_keymap[256], g_hostmap[256];

static void st_emit(void *ctx, am_kbd_out_t o) { (void)ctx; if (g_em.n < 64) g_em.out[g_em.n++] = o; }
static void key_edge(void *ctx, uint8_t code, bool down) { (void)ctx; am_kbd_mcu_key(&g_mcu, code, down); }
static void host_edge(void *ctx, uint8_t fn, bool down) { (void)ctx; am_kbd_mcu_host(&g_mcu, fn, down); }
static const am_hid_host_sink_t g_sink = { g_hostmap, host_edge, NULL };

static void feed(am_hid_report_t *st, const am_hid_host_sink_t *h, uint8_t k0, uint8_t k1, uint8_t k2)
{
    uint8_t r[8];
    memset(r, 0, sizeof r);
    r[2] = k0; r[3] = k1; r[4] = k2;
    am_hid_report_feed(st, r, (uint16_t)sizeof r, g_keymap, key_edge, NULL, h);
}
static unsigned count(uint8_t type, uint8_t arg) { unsigned i, c = 0; for (i = 0; i < g_em.n; i++) if (g_em.out[i].type == type && g_em.out[i].arg == arg) c++; return c; }
static unsigned count_type(uint8_t type) { unsigned i, c = 0; for (i = 0; i < g_em.n; i++) if (g_em.out[i].type == type) c++; return c; }

/* the bytes the packetizer writes, fed to the Pi's bridge */
static am_input_bridge_t g_br;
static unsigned g_host_seen;
static void br_host(void *c, uint8_t fn) { (void)c; if (fn == AM_PKT_HOST_MENU) g_host_seen++; }
static void br_ev(void *c, am_kbd_event_t e) { (void)c; (void)e; }
static void br_rs(void *c) { (void)c; }
static void tx(void *ctx, uint8_t byte) { (void)ctx; am_input_bridge_byte(&g_br, byte); }
static am_packetizer_t g_pk;
static void pk_emit(void *ctx, am_kbd_out_t o) { (void)ctx; am_packetizer_send(&g_pk, o); }

int main(void)
{
    am_hid_report_t st;
    unsigned u, other = 0;

    am_keymap_build(g_keymap, AM_KEYMAP_ISO);
    am_hostmap_build(g_hostmap);

    SECTION("the host map and the keymap");
    CHECK(g_hostmap[F12] == AM_PKT_HOST_MENU, "usage 0x45 -> MENU");
    for (u = 0; u < 256u; u++) if (u != F12 && g_hostmap[u] != AM_HOST_NONE) other++;
    CHECK(other == 0u, "every other usage is AM_HOST_NONE (%u are not)", other);
    CHECK(g_keymap[F12] == AM_KEY_NONE && g_keymap[0x44] == AM_KEY_NONE, "F12 and F11 stay unmapped as keys (test_am_keymap.c:174-175)");

    SECTION("F12: one HOST on the press, none on the release, none on a repeat");
    memset(&g_em, 0, sizeof g_em);
    am_kbd_mcu_init(&g_mcu, st_emit, NULL);
    am_hid_report_init(&st);
    feed(&st, &g_sink, 0, 0, 0);            /* the first report: nothing held */
    feed(&st, &g_sink, F12, 0, 0);          /* press */
    CHECK(g_em.n == 1u && count(AM_PKT_HOST, AM_PKT_HOST_MENU) == 1u, "the press: exactly one HOST 0x10 (emitted %u)", g_em.n);
    feed(&st, &g_sink, F12, 0, 0);          /* the same report again */
    feed(&st, &g_sink, F12, 0, 0);
    CHECK(g_em.n == 1u, "a repeated identical report gives nothing (emitted %u)", g_em.n);
    feed(&st, &g_sink, 0, 0, 0);            /* release */
    CHECK(g_em.n == 1u, "the release gives nothing");
    CHECK(count_type(AM_PKT_MAKE) == 0u && count_type(AM_PKT_BREAK) == 0u, "no MAKE or BREAK for F12");

    SECTION("F12 with other keys: only the keys become MAKE/BREAK");
    memset(&g_em, 0, sizeof g_em);
    feed(&st, &g_sink, USAGE_A, 0, 0);
    feed(&st, &g_sink, USAGE_A, F12, 0);
    feed(&st, &g_sink, F12, 0, 0);
    feed(&st, &g_sink, 0, 0, 0);
    CHECK(count(AM_PKT_HOST, AM_PKT_HOST_MENU) == 1u && count_type(AM_PKT_MAKE) == 1u && count_type(AM_PKT_BREAK) == 1u && g_em.n == 3u,
          "a then F12: one MAKE, one HOST, one BREAK (emitted %u)", g_em.n);

    SECTION("the first report after am_hid_report_init with F12 held gives one HOST (D1.3)");
    memset(&g_em, 0, sizeof g_em);
    am_hid_report_init(&st);
    feed(&st, &g_sink, F12, 0, 0);
    CHECK(g_em.n == 1u && count(AM_PKT_HOST, AM_PKT_HOST_MENU) == 1u, "one HOST (emitted %u)", g_em.n);

    SECTION("the rollover rule: a rollover report emits no key edge");
    memset(&g_em, 0, sizeof g_em);
    feed(&st, &g_sink, AM_HID_USAGE_ERR_ROLLOVER, AM_HID_USAGE_ERR_ROLLOVER, AM_HID_USAGE_ERR_ROLLOVER);
    CHECK(g_em.n == 0u, "the rollover report: nothing (emitted %u)", g_em.n);
    feed(&st, &g_sink, F12, 0, 0);          /* F12 was held before the rollover: the previous report stood, so no new press */
    CHECK(g_em.n == 0u, "F12 held through the rollover is not pressed again (emitted %u)", g_em.n);

    SECTION("host == NULL: F12 gives nothing");
    memset(&g_em, 0, sizeof g_em);
    am_hid_report_init(&st);
    feed(&st, NULL, 0, 0, 0);
    feed(&st, NULL, F12, 0, 0);
    feed(&st, NULL, 0, 0, 0);
    CHECK(g_em.n == 0u, "no packet (emitted %u)", g_em.n);

    SECTION("end to end: the packetizer's bytes decode on the Pi bridge to host == 1");
    am_input_bridge_init(&g_br, br_ev, br_rs, (am_input_on_pointing_fn)0, br_host, NULL);
    am_packetizer_init(&g_pk, tx, NULL);
    am_kbd_mcu_init(&g_mcu, pk_emit, NULL);
    am_hid_report_init(&st);
    feed(&st, &g_sink, 0, 0, 0);
    feed(&st, &g_sink, F12, 0, 0);
    feed(&st, &g_sink, 0, 0, 0);
    CHECK(g_br.host == 1u && g_host_seen == 1u && g_br.host_reserved == 0u && g_br.bad_frame == 0u && g_br.seq_gaps == 0u,
          "one HOST decoded (host %u, sink %u, reserved %u, bad %u, gaps %u)", g_br.host, g_host_seen, g_br.host_reserved, g_br.bad_frame, g_br.seq_gaps);
    return dm_done("T-FW");
}
