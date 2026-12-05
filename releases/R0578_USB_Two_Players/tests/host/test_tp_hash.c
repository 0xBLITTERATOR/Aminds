/*
 * test_tp_hash.c - R0578 Gate 3 (ADR-0069 Amendment A2, ADR-0034 Amendment A3, RATIFIED by Francesco 2026-12-03, "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4,
 * TP-5.10, section 10 T-HASH (a) and T-WIREBITS' macro-off line). ONE source compiled TWICE: against the DEFAULT model, bridge and port (no AM_CORES_USB_PAD2: R0577's code) and against
 * this release's host variants (aminds_tp_machine, aminds_tp_hal: AM_CORES_USB_PAD2). Each build prints the model hash after each of 1,000 seeded event streams OVER THE DOMAIN of G2-16:
 * SW_STATE with bit 6 clear; DEV_STATUS with bit 3 clear or bit 1 clear (never bits 1 and 3 together); DX, DY, BTN; fed as FRAMES through the real bridge (a SEQ gap now and then: the
 * macro-on bridge then emits its SW 0x40 after its SW 0, at the place the consumer emits it) into the real port (an overflow now and then: the macro-on recovery then emits its SW 0x40
 * after its SW 0), boundaries closing fields between. compare_tp_hash.py requires the two outputs equal line for line except the "gap" line, whose expected texts differ by the SW 0x40
 * (the macro-off bridge's output unchanged: BTN 0, SW 0). A stream outside the domain (a bit-6 SW, 0x0A or 0x0B) legitimately hashes differently and is not generated here.
 * Usage: test_tp_hash [streams]
 */
#include "aminds/am_machine.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_input_port.h"
#include "aminds/am_input_bridge.h"
#include "aminds/am_packet.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static am_machine_t g_m;
static am_pointing_model_t g_p;
static am_input_port_t g_port;
static am_input_bridge_t g_b;
static uint64_t g_rng;
static uint32_t rnd(void) { g_rng = g_rng * 6364136223846793005ull + 1442695040888963407ull; return (uint32_t)(g_rng >> 33); }

static char g_gap[256];
static int g_gap_on;
static void on_ev(void *c, am_kbd_event_t e) { (void)c; (void)e; }
static void on_rst(void *c) { (void)c; }
static void on_host(void *c, uint8_t f) { (void)c; (void)f; }
static void on_ptr(void *c, am_pointing_event_t e)
{
    (void)c;
    if (g_gap_on) { size_t l = strlen(g_gap); snprintf(g_gap + l, sizeof g_gap - l, "%s%02X ", e.kind == AM_PTR_EV_BTN ? "BTN" : e.kind == AM_PTR_EV_SW ? "SW" : "EV", e.arg); return; }
    (void)am_input_port_push_pointing(&g_port, e);
}
static void frame(uint8_t seq, uint8_t type, uint8_t arg)
{
    uint8_t f[AM_PKT_LEN];
    unsigned i;
    am_pkt_encode(f, seq, type, arg);
    for (i = 0u; i < AM_PKT_LEN; i++) am_input_bridge_byte(&g_b, f[i]);
}
static uint8_t dev_in_domain(void)
{
    for (;;) {
        uint8_t a = (uint8_t)rnd();
        if ((a & 0x0Au) != 0x0Au) return a;                            /* bits 1 and 3 never together */
    }
}

int main(int argc, char **argv)
{
    int streams = argc > 1 ? atoi(argv[1]) : 1000, s, e;
    uint8_t seq;

    /* the macro-off line of T-WIREBITS: what the bridge emits for a SEQ gap */
    am_input_bridge_init(&g_b, on_ev, on_rst, on_ptr, on_host, NULL);
    frame(0u, AM_PKT_SW_STATE, 0x01u);
    g_gap_on = 1; g_gap[0] = '\0';
    frame(5u, AM_PKT_PTR_DX, 0x00u);
    g_gap_on = 0;
    printf("gap: %s\n", g_gap);

    for (s = 0; s < streams; s++) {
        g_rng = 0x9E3779B97F4A7C15ull ^ (uint64_t)s * 0x100000001B3ull;
        memset(&g_m, 0, sizeof g_m);
        (void)am_machine_init(&g_m);
        am_pointing_model_init(&g_p);
        am_pointing_bind(&g_p, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
        am_input_port_init(&g_port, NULL, &g_p);
        am_input_bridge_init(&g_b, on_ev, on_rst, on_ptr, on_host, NULL);
        seq = 0u;
        for (e = 0; e < 200; e++) {
            uint32_t r = rnd() % 100u;
            if (r < 15u) frame(seq++, AM_PKT_PTR_DX, (uint8_t)rnd());
            else if (r < 30u) frame(seq++, AM_PKT_PTR_DY, (uint8_t)rnd());
            else if (r < 42u) frame(seq++, AM_PKT_PTR_BTN, (uint8_t)rnd());
            else if (r < 62u) frame(seq++, AM_PKT_SW_STATE, (uint8_t)(rnd() & 0xBFu));     /* bit 6 clear */
            else if (r < 72u) frame(seq++, AM_PKT_DEV_STATUS, dev_in_domain());
            else if (r < 75u) { seq = (uint8_t)(seq + 1u + rnd() % 3u); frame(seq++, AM_PKT_SW_STATE, (uint8_t)(rnd() & 0x3Fu)); }   /* a SEQ gap: the bridge's clear */
            else if (r < 77u) {                                         /* an overflow: the port refuses, and the next boundary recovers */
                am_pointing_event_t z; z.kind = AM_PTR_EV_DX; z.arg = 0u;
                while (g_port.count < AM_INPUT_PORT_CAP) (void)am_input_port_push_pointing(&g_port, z);
                frame(seq++, AM_PKT_DEV_STATUS, dev_in_domain());
            }
            else if (r < 90u) (void)am_input_port_boundary(&g_port, &g_m, 1, 20000u);
            else (void)am_input_port_boundary(&g_port, &g_m, 0, 20000u);
        }
        (void)am_input_port_boundary(&g_port, &g_m, 1, 20000u);
        (void)am_input_port_boundary(&g_port, &g_m, 1, 20000u);
        printf("stream %d: hash %016llx fields %u gaps %u refused %u\n", s, (unsigned long long)am_pointing_model_hash(&g_p, 0xcbf29ce484222325ull), g_p.fields, g_b.seq_gaps, g_port.refused);
    }
    return 0;
}
