/*
 * test_usbk_preinit.c - R0573 Gate 3b, T-PREINIT (spec revision 5, KB-10.2, section 21 N-8, written BEFORE the fix; docs/gate3_record.txt section 14): THE WIRE BEFORE kbd_input_init.
 *
 * The defect (S3a's first reading, docs/gate4/s3a_reading_1.txt item 2): core 3 publishes the keyboard's STATUS attached frame at mount, during the boot; core 0 drains the wire from
 * hal_wait_cb (inside the UART TX waits of the boot's prints) BEFORE ks_on_start's kbd_input_init, which re-initialises g_bridge: the frame was counted and lost (kbd_present false,
 * kbd_packets 0, wire_rd 5, so wire_rd - 5 * kbd_packets = 5 on every status line, I3 and I6 FAIL, NOT-PRESENT). The order the board has, in this file's scenarios:
 *   core 3 mounts and types (the real glue, usb_kbd.c) -> core 0 polls (the wait hook) -> kbd_input_init + bind (ks_on_start) -> core 0 polls -> the guest's boundary.
 * Each scenario runs in its OWN PROCESS (argv[1]: a | b): the module's state before kbd_input_init is the board's own (static zero), which a second scenario in one process would not have.
 *   a  one mount (STATUS attached) and one keypress (MAKE, BREAK) published before init, the polls in between: the wire is NOT read before init (kbr.rd 0, wire_rd 0, no packet, bridge untouched);
 *      after init everything is delivered: present true, 3 packets, wire_rd == 15 == 5 * packets (I3: wire_rd - 5 * packets == 0, wire_rd == rd), no bad frame, no gap, the guest's three events in order.
 *   b  the ring FILLS before init (core 0 polling and reading nothing, core 3 publishing until its hold and its drop, KB-6.6, KB-6.9): the ring never holds more than 512 bytes, nothing is overwritten,
 *      and after init the stream delivered is whole frames only (bad_frame 0, bad_sync 0), the keyboard present, I3 holds, and what was dropped is a SEQ gap the bridge sees at the NEXT packet (KB-6.6).
 * Built -DUSBH_HOST_FAKE -DAM_CORES_USB_KBD -DAMINDS_DISK_MENU.
 */
#include "usb_host.h"
#include "usb_cells.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "aminds/am_input_bridge.h"
#include "aminds/am_input_record.h"
#include "usbk_guest.h"
#include "am_disk_menu.h"
#include "am_keymap.h"
#include "am_hostmap.h"
#include "am_hid_report.h"
#include "am_hid_mount.h"
#include "am_kbd_state.h"
#include "am_packetizer.h"

static int fails, passes;
#define CHECK(c, ...) do { if (!(c)) { printf("  [FAIL] "); printf(__VA_ARGS__); printf("\n"); fails++; } else passes++; } while (0)

usb_cells_t g_usb_cells;
static uint64_t g_now = 1000u;
uint32_t usbh_hw_rd32(uint64_t pa) { (void)pa; return 0u; }
void usbh_hw_wr32(uint64_t pa, uint32_t v) { (void)pa; (void)v; }
uint64_t usbh_hw_now(void) { return g_now; }
uint64_t usbh_hw_freq(void) { return 1000000u; }
void usbh_hw_clean(const volatile void *p, uint32_t n) { (void)p; (void)n; }
void usbh_hw_civac(const volatile void *p, uint32_t n) { (void)p; (void)n; }
int usbh_hw_dma_ok(uint64_t pa, uint64_t len) { (void)pa; (void)len; return 1; }
uint64_t usbh_hw_pa(const volatile void *p) { return (uint64_t)(uintptr_t)p; }

#include "kbd_input.c"
#include "usb_kbd.c"

#define H_A 0x04u
static am_kbd_model_t g_model_stub;
static am_pointing_model_t g_ptr_stub;

/* core 3's side of the boot: the cells and the glue as the worker leaves them when the keyboard has been mounted (as test_usbk_wire.c's world_open_wire, without the core 0 half) */
static void core3_boot(void)
{
    memset(&g_usb_cells, 0, sizeof g_usb_cells);
    memset(&usbh_state, 0, sizeof usbh_state);
    usbh_state.cells = &g_usb_cells;
    usbh_state.freq = 1000000u;
    usbh_state.t0 = g_now;
    am_keymap_build(g_usb_cells.kbt.keymap, AM_KEYMAP_ISO);
    am_hostmap_build(g_usb_cells.kbt.hostmap);
    g_usb_cells.kbt.form = (uint32_t)AM_KEYMAP_ISO;
    g_usb_cells.kbt.magic = USB_KBT_MAGIC;
    usbh_kbd_init();
    usbh_state.s[0].used = 1u; usbh_state.s[0].p[0].dci = 3u; usbh_state.s[0].p[0].hid = 1u; usbh_state.s[0].p[0].kbd = 1u;
}
static void core3_report(const uint8_t r[8])
{
    uint32_t i;
    for (i = 0u; i < 8u; i++) ((volatile uint8_t *)usbh_pg(USBH_PG_SLOT0 + 0u * USBH_SLOT_PAGES + USBH_SPG_BUF))[USBH_BUF_RING(0u) + i] = r[i];
    usbh_kbd_report(0u, 0u, 8u);
}
/* core 0's side: ks_on_start's init and bind, the boundary, the drain to quiescence */
static void core0_start(void)
{
    kbd_input_init(&g_model_stub);
    kbd_input_bind_pointing(&g_ptr_stub);
}
static void boundary(void) { (void)am_input_port_boundary(kbd_input_port(), NULL, 1, 20000u); }
static void drain_all(void) { int k; for (k = 0; k < 100000; k++) { uint32_t w0 = g_wire_rd; kbd_input_poll(); if (g_wire_rd == w0) break; } }

static void scenario_a(void)
{
    uint8_t down[8] = { 0, 0, H_A, 0, 0, 0, 0, 0 }, up[8] = { 0 };
    const am_input_bridge_t *br;
    int k;

    usbk_guest_clear();
    core3_boot();
    usbh_kbd_mount(0u, 0u);                                   /* STATUS attached: 5 bytes, soon after "[USBH] boot start=1" */
    CHECK(g_usb_cells.kbw.wr == 5u, "core 3 published the attach frame (5 bytes) at mount (wr %u)", g_usb_cells.kbw.wr);
    for (k = 0; k < 20; k++) kbd_input_poll();                /* hal_wait_cb during the boot's prints: BEFORE kbd_input_init */
    CHECK(g_usb_cells.kbr.rd == 0u, "before kbd_input_init core 0 consumed nothing: kbr.rd is %u", g_usb_cells.kbr.rd);
    CHECK(kbd_input_wire_rd() == 0u, "before kbd_input_init wire_rd is 0 (it is %u)", kbd_input_wire_rd());
    CHECK(kbd_input_bridge()->packets == 0u && !kbd_input_bridge()->present, "before kbd_input_init the bridge counted no packet (packets %u present %d)",
          kbd_input_bridge()->packets, (int)kbd_input_bridge()->present);
    core3_report(down); core3_report(up);                     /* typed during the boot, still before init: MAKE $20, BREAK $20 */
    for (k = 0; k < 20; k++) kbd_input_poll();
    CHECK(g_usb_cells.kbw.wr == 15u && g_usb_cells.kbr.rd == 0u && kbd_input_wire_rd() == 0u, "15 bytes wait in the ring, nothing read (wr %u rd %u wire_rd %u)",
          g_usb_cells.kbw.wr, g_usb_cells.kbr.rd, kbd_input_wire_rd());
    core0_start();                                            /* ks_on_start: am_kbd_model_init, bind, kbd_input_init */
    CHECK(g_usb_cells.kbr.rd == 0u && kbd_input_wire_rd() == 0u, "kbd_input_init itself reads nothing");
    drain_all();
    boundary();
    br = kbd_input_bridge();
    CHECK(br->present, "after init the delivered attach frame makes kbd_present true");
    CHECK(br->packets == 3u, "all three packets counted after init (packets %u)", br->packets);
    CHECK(kbd_input_wire_rd() == 15u && kbd_input_wire_rd() - 5u * br->packets == 0u, "I3: wire_rd %u - 5 * packets %u == 0", kbd_input_wire_rd(), br->packets);
    CHECK(kbd_input_wire_rd() == g_usb_cells.kbr.rd, "I3: wire_rd == rd (%u, %u)", kbd_input_wire_rd(), g_usb_cells.kbr.rd);
    CHECK(br->bad_frame == 0u && br->bad_sync == 0u && br->seq_gaps == 0u, "no bad frame, no bad sync, no gap");
    CHECK(g_gev_n == 3u && g_gev[0].fam == 1u && g_gev[0].kind == AM_KBD_EV_STATUS && g_gev[0].arg == 1u
          && g_gev[1].kind == AM_KBD_EV_MAKE && g_gev[1].arg == 0x20u && g_gev[2].kind == AM_KBD_EV_BREAK && g_gev[2].arg == 0x20u,
          "the guest sees STATUS attached, MAKE $20, BREAK $20 (%u events)", g_gev_n);
    /* and the live path after init is as before: one more press and release arrive at once */
    core3_report(down); core3_report(up);
    drain_all();
    boundary();
    CHECK(br->packets == 5u && kbd_input_wire_rd() == 25u && g_gev_n == 5u, "after init a press and a release arrive as ever (packets %u wire_rd %u events %u)", br->packets, kbd_input_wire_rd(), g_gev_n);
}

static void scenario_b(void)
{
    uint8_t held[8] = { 0, 0, H_A, 0, 0, 0, 0, 0 };
    const am_input_bridge_t *br;
    uint32_t i, drops = 0u;

    usbk_guest_clear();
    core3_boot();
    usbh_kbd_mount(0u, 0u);
    kbd_input_poll();
    core3_report(held);
    for (i = 0u; i < 400u; i++) {                             /* left shift toggled with 'a' held: one frame a report; the consumer polls (reads nothing) until the ring fills and a group is dropped */
        uint8_t r[8] = { (uint8_t)((i & 1u) ? 0x02u : 0x00u), 0, H_A, 0, 0, 0, 0, 0 };
        uint32_t d0 = K.kb[KB_DROP];
        core3_report(r);
        kbd_input_poll();
        CHECK(g_usb_cells.kbw.wr - g_usb_cells.kbr.rd <= 512u, "the ring never holds more than 512 bytes (%u)", g_usb_cells.kbw.wr - g_usb_cells.kbr.rd);
        if (K.kb[KB_DROP] != d0) { drops++; if (drops >= 2u) break; }
    }
    CHECK(drops >= 1u, "core 3's back-pressure engaged: a group was dropped with the ring full and nothing consumed (kb_drop %u)", K.kb[KB_DROP]);
    CHECK(g_usb_cells.kbr.rd == 0u && kbd_input_wire_rd() == 0u, "nothing was consumed before init (rd %u wire_rd %u)", g_usb_cells.kbr.rd, kbd_input_wire_rd());
    core0_start();
    drain_all();
    core3_report(held); drain_all();                          /* the keyboard's next report, 'a' still held: the bridge sees the gap at the NEXT packet (KB-6.6) */
    boundary();
    br = kbd_input_bridge();
    CHECK(br->present, "the keyboard is present after the whole ring was delivered");
    CHECK(br->bad_frame == 0u && br->bad_sync == 0u, "whole frames only: bad_frame %u bad_sync %u", br->bad_frame, br->bad_sync);
    CHECK(br->seq_gaps >= 1u, "what core 3 dropped is a SEQ gap for the bridge (seq_gaps %u)", br->seq_gaps);
    CHECK(kbd_input_wire_rd() - 5u * br->packets == 0u && kbd_input_wire_rd() == g_usb_cells.kbr.rd && g_usb_cells.kbr.rd == g_usb_cells.kbw.wr,
          "I3 after the drain: wire_rd %u - 5 * packets %u == 0, rd == wr (%u, %u)", kbd_input_wire_rd(), br->packets, g_usb_cells.kbr.rd, g_usb_cells.kbw.wr);
}

int main(int argc, char **argv)
{
    const char *which = argc > 1 ? argv[1] : "";
    printf("=== R0573 T-PREINIT: the wire before kbd_input_init, scenario '%s' ===\n", which);
    if (which[0] == 'a' && which[1] == 0) scenario_a();
    else if (which[0] == 'b' && which[1] == 0) scenario_b();
    else { printf("  [FAIL] usage: test_usbk_preinit a|b\n"); return 2; }
    printf("%s: %d passed, %d failed\n", fails ? "FAIL" : "PASS", passes, fails);
    return fails ? 1 : 0;
}
