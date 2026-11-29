/*
 * test_usbk_filter.c - R0573 Gate 3, T-WIRE's last clause (spec revision 5, KB-14.1: "T-FILTER's P1-P4 are re-run through the wire (ADR-0086
 * D2.9's technique)"): R0564's T-FILTER (releases/R0564_Disk_Menu/tests/host/test_dm_filter.c) with the hand's events carried over the
 * virtual wire. The harness is INCLUDED, rewritten at build time by gen_usbk_filter.sh in exactly six places (its four sink calls, its
 * poll step, its session reset); it is otherwise the harness as merged: P1 (identity with the menu never opened, 200 seeds, gaps included), P2
 * and P2' (the menu used, 1,000 seeds x 20,000 steps each), P3 (with SEQ gaps), P4 (no MAKE reaches the queue while the menu is open) and C5's
 * deterministic cases. What is carried: kbd_input.c (#included, the wire body of kbd_input_poll, its real bridge, its real sinks, its real menu
 * and port) behind a ring written as core 3 writes it (data stores, then stlr wr). The unfiltered reference of P1 is the harness's own direct
 * push (g_filter == 0), as at R0564.
 * Built -DAM_CORES_USB_KBD -DAMINDS_DISK_MENU; the generated file is named by WF_INC.
 */
#include "usb_cells.h"
#include "aminds/am_input_bridge.h"
#include "aminds/am_packet.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

usb_cells_t g_usb_cells;

#define sink_event kbi_sink_event
#define sink_reset kbi_sink_reset
#define sink_pointing kbi_sink_pointing
#define sink_host kbi_sink_host
#include "kbd_input.c"
#undef sink_event
#undef sink_reset
#undef sink_pointing
#undef sink_host
#define g_menu g_disk_menu                    /* the harness's menu IS kbd_input.c's */

static uint8_t g_wf_seq;
static unsigned long g_wf_frames, g_wf_bad_sessions, g_wf_sessions, g_wf_polls_full;
static int g_filter;
static void sink_event(am_kbd_event_t ev);          /* the harness's own sinks: its g_filter == 0 path, the unfiltered reference of P1 */
static void sink_reset(void);
static void sink_pointing(am_pointing_event_t ev);
static void sink_host(uint8_t fn);

/* a session's start: the ring and the bridge are fresh; the previous session's link must have been clean */
static void wf_session_start(void)
{
    if (g_wf_sessions != 0u && (g_bridge.bad_frame != 0u || g_bridge.bad_sync != 0u)) g_wf_bad_sessions++;
    g_wf_sessions++;
    memset(&g_usb_cells.kbw, 0, sizeof g_usb_cells.kbw);
    memset(&g_usb_cells.kbr, 0, sizeof g_usb_cells.kbr);
    g_wire_rd = 0u;
    g_wire_live = 1u;                  /* R0573 Gate 3b (N-8): this harness wires its own bridge and never calls kbd_input_init: the wire is live from here */
    g_wf_seq = 0u;
    am_input_bridge_init(&g_bridge, kbi_sink_event, kbi_sink_reset, kbi_sink_pointing, kbi_sink_host, (void *)0);
}

/* core 3's publication of one frame: the room test, the data stores, then stlr wr (KB-4.3, KB-6.6) */
static void wf_send(uint8_t type, uint8_t arg)
{
    uint8_t f[AM_PKT_LEN];
    uint32_t wr = g_usb_cells.kbw.wr, i;

    am_pkt_encode(f, g_wf_seq++, type, arg);
    while (USB_KBW_N - (wr - __atomic_load_n(&g_usb_cells.kbr.rd, __ATOMIC_ACQUIRE)) < AM_PKT_LEN) {   /* core 0 is behind: the hold of KB-6.9 */
        kbd_input_poll();
        g_wf_polls_full++;
    }
    for (i = 0u; i < AM_PKT_LEN; i++) g_usb_cells.kbw.data[(wr + i) & (USB_KBW_N - 1u)] = f[i];
    __atomic_store_n(&g_usb_cells.kbw.wr, wr + AM_PKT_LEN, __ATOMIC_RELEASE);
    g_wf_frames++;
}

static void wf_key(am_kbd_event_t ev)
{
    if (!g_filter) { sink_event(ev); return; }
    wf_send(ev.kind == AM_KBD_EV_MAKE ? AM_PKT_MAKE : ev.kind == AM_KBD_EV_BREAK ? AM_PKT_BREAK : AM_PKT_STATUS, ev.code);
}
static void wf_ptr(am_pointing_event_t ev)
{
    static const uint8_t t[] = { AM_PKT_PTR_DX, AM_PKT_PTR_DY, AM_PKT_PTR_BTN, AM_PKT_SW_STATE, AM_PKT_DEV_STATUS };
    if (!g_filter) { sink_pointing(ev); return; }
    wf_send(t[ev.kind], ev.arg);
}
static void wf_host(uint8_t fn) { if (g_filter) wf_send(AM_PKT_HOST, fn); else sink_host(fn); }
static void wf_reset(void) { if (!g_filter) { sink_reset(); return; } wf_send(AM_PKT_RESET, 0u); }

#define main r0564_filter_main
#include WF_INC
#undef main

int main(void)
{
    int rc = r0564_filter_main();
    printf("T-WIRE (filter): %lu frames carried over the wire in %lu sessions (%lu waits for room); sessions with a bad frame or bad sync: %lu\n",
           g_wf_frames, g_wf_sessions, g_wf_polls_full, g_wf_bad_sessions);
    if (g_wf_bad_sessions != 0u || g_wf_frames < 1000000u) {
        printf("  [FAIL] the wire carried a clean stream (%lu bad sessions, %lu frames)\n[FAIL] T-WIRE (filter)\n", g_wf_bad_sessions, g_wf_frames);
        return 1;
    }
    printf("[%s] T-WIRE (filter)\n", rc == 0 ? "PASS" : "FAIL");
    return rc;
}
