/*
 * test_ptr_cells.c - R0574 Gate 3 (tests first), T-CELLS-P (spec revision 3, MJ-13.1 T-CELLS-P, MJ-8.3-8.5, MJ-8.10, MJ-12.4 IP1; N-3 RATIFIED 2026-11-29):
 * the ring with THREE producers, on the real glue (usb_kbd.c included through R0573's test_usbk_wire.c with main renamed, usb_ptr.c linked).
 *   (1) THE SHARED PUBLISHER (MJ-8.3 (1)): usbh_kbd_publish() returns {published, dropped} frame counts in two words: with room the whole group is stored, wr advanced, kb_wr = wr, {frames, 0};
 *       without room NOTHING is stored and the result is {0, frames}; an empty stage is {0, 0}; the stage is empty afterwards in every case; the publisher NO LONGER touches kb_fr, kb_drop or the keyboard's unit.
 *   (2) THE KEYBOARD'S ENTRY POINTS do what the publisher used to do (MJ-8.3 (2)): kb_fr += published; on dropped != 0 kb_drop += dropped and the unit resync (am_hid_report_init): R0573's behaviour.
 *   (3) A MOUSE OR PAD DROP DOES NOT RESET THE KEYBOARD'S UNIT (MJ-8.3, FP13): no spurious MAKE of the held key; usbh_kbd_stage_guard resets the stage without the keyboard's unit (MJ-8.3 (3)); usbh_kbd_free.
 *   (4) THE THREE TENANTS' INTERLEAVINGS of whole entry points with a consumer reading at random: no half group, no torn frame, wr a multiple of 5, kb_wr the wr of the last publication by WHICHEVER tenant,
 *       IP1 exact at every step (kb_wr == 5 * the published frames of all tenants), every frame valid, the SEQ stream consecutive when nothing dropped.
 *   (5) THE N-3 BOUNDARY (ratified 2026-11-29): the floor and the repeat each need free >= 15 and each READS free itself: free 22 both emit; 17 the floor emits and the repeat (reading 12) defers; 15 emits,
 *       14 defers; 12, 7, 2 both defer; a deferred duty keeps its deadline and is emitted, once, when room returns; the mouse report's room test is 15 (a report at 14 is PARKED), the pad's is 5 (a report at 4 is lost).
 * Built -DUSBH_HOST_FAKE -DAMINDS_DISK_MENU -DAM_CORES_USB_KBD -DAM_CORES_USB_PTR. NOT YET COMPILED: INTERFACE_NOTES_A.txt.
 */
#define main r0573_wire_main
#include "test_usbk_wire.c"
#undef main
#include "am_mouse_report.h"
#include "am_pad_report.h"
#include "ptr_common.inc"

/* the producer's view of the ring: set the free bytes by hand (the consumer is not run in these cases) */
static void set_free(uint32_t f)
{
    uint32_t wr = USB_KBW_N - f;
    g_usb_cells.kbw.wr = wr;
    g_usb_cells.kbr.rd = 0u;
    K.kb[KB_WR] = wr;
}
static uint32_t PT(unsigned i) { return usbh_state.ptr.pt[i]; }
static void stage_frames(unsigned n)
{
    unsigned i;
    for (i = 0u; i < n; i++) { am_kbd_out_t o; o.type = AM_PKT_PTR_BTN; o.arg = (uint8_t)i; am_packetizer_send(&K.pk, o); }
}

/* ---- (1) the publisher ---------------------------------------------------------------------------------------------------- */
static void publisher(void)
{
    usbh_pub_t p;
    uint32_t wr0, fr0, drop0, seq0;

    wp_open();
    K.rep.have_previous = true;                                     /* the keyboard's unit holds a previous report: the publisher must not forget it */
    K.kb[KB_FR] = 7u; K.kb[KB_DROP] = 3u;
    p = usbh_kbd_publish();
    CHECK(p.published == 0u && p.dropped == 0u, "an empty stage: {0, 0}");
    stage_frames(3u);
    wr0 = g_usb_cells.kbw.wr; fr0 = K.kb[KB_FR]; drop0 = K.kb[KB_DROP];
    CHECK(K.stage_n == 15u && K.stage_fr == 3u, "three frames staged: 15 bytes");
    p = usbh_kbd_publish();
    CHECK(p.published == 3u && p.dropped == 0u, "with room: {3, 0}");
    CHECK(g_usb_cells.kbw.wr == wr0 + 15u && K.kb[KB_WR] == wr0 + 15u, "wr advanced by 15 and kb_wr is that wr (the ring's copy stays in the publisher)");
    CHECK(K.kb[KB_FR] == fr0 && K.kb[KB_DROP] == drop0, "the publisher no longer counts: kb_fr and kb_drop unchanged (the entry points do)");
    CHECK(K.rep.have_previous == true, "the publisher no longer resyncs the keyboard's unit");
    CHECK(K.stage_n == 0u && K.stage_fr == 0u, "the stage is empty afterwards");
    CHECK(g_usb_cells.kbw.data[0] == 0xA1u && g_usb_cells.kbw.data[2] == AM_PKT_PTR_BTN, "the bytes are the staged frames, in order (frame 0 type BTN)");
    /* no room: nothing stored */
    set_free(10u);
    stage_frames(3u);
    seq0 = K.pk.seq;
    wr0 = g_usb_cells.kbw.wr;
    p = usbh_kbd_publish();
    CHECK(p.published == 0u && p.dropped == 3u, "without room (free 10, 15 bytes): {0, 3}");
    CHECK(g_usb_cells.kbw.wr == wr0 && K.kb[KB_WR] == wr0, "a dropped group stores nothing and leaves wr (and kb_wr) alone");
    CHECK(K.kb[KB_FR] == fr0 && K.kb[KB_DROP] == drop0 && K.rep.have_previous == true, "a dropped group: still no counting and no unit resync by the publisher");
    CHECK(K.stage_n == 0u && K.stage_fr == 0u && seq0 == K.pk.seq, "the stage is emptied; the SEQ values stay spent (they were spent when the frames were staged)");
    /* the exact fit and the byte over */
    set_free(15u); stage_frames(3u); p = usbh_kbd_publish();
    CHECK(p.published == 3u && p.dropped == 0u && ring_free() == 0u, "free 15 and 15 bytes: stored, the ring is exactly full");
    set_free(14u); stage_frames(3u); p = usbh_kbd_publish();
    CHECK(p.published == 0u && p.dropped == 3u, "free 14 and 15 bytes: dropped whole");
    /* usbh_kbd_free */
    set_free(123u);
    CHECK(usbh_kbd_free() == 123u, "usbh_kbd_free reads 512 - (wr - rd)");
    g_usb_cells.kbr.rd = 100u; g_usb_cells.kbw.wr = 100u + 512u - 40u; K.kb[KB_WR] = g_usb_cells.kbw.wr;
    CHECK(usbh_kbd_free() == 40u, "usbh_kbd_free with rd advanced (free-running counters): 40");
    /* the stage guard of MJ-8.3 (3) */
    wp_open();
    K.rep.have_previous = true;
    CHECK(usbh_kbd_stage_guard() == 0u, "no overrun: the guard returns 0");
    K.stage_n = 128u; K.stage_fr = 25u; K.stage_over = 1u;
    CHECK(usbh_kbd_stage_guard() == 128u, "an overrun: the guard returns the stage_n reached (128)");
    CHECK(K.stage_n == 0u && K.stage_fr == 0u && K.stage_over == 0u, "the guard reset the stage");
    CHECK(K.rep.have_previous == true, "the guard did NOT reset the keyboard's unit (NEW-3 through another door)");
}

/* ---- (2) the keyboard's entry points count and resync ----------------------------------------------------------------------- */
static void keyboard_entry_points(void)
{
    uint8_t ra[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 };
    uint8_t rbc[8] = { 0, 0, 0x04, 0x05, 0x06, 0, 0, 0 };
    uint32_t seq0, wr0;

    wp_open();
    set_free(300u);
    g_usb_cells.kbw.wr = 0u; g_usb_cells.kbr.rd = 0u; K.kb[KB_WR] = 0u;
    usbh_kbd_mount(0u, 0u);
    CHECK(K.kb[KB_FR] == 1u && K.kb[KB_MOUNT] == 1u && K.kb[KB_WR] == 5u, "mount: the attach frame counted by the entry point (kb_fr 1, kb_wr 5)");
    w_report(ra);
    CHECK(K.kb[KB_FR] == 2u && K.kb[KB_DROP] == 0u && K.rep.have_previous == true, "a report with room: kb_fr 2, no drop, the unit holds the report");
    /* two new keys, free 7: a two-frame group (10 bytes) does not fit: dropped whole, counted, the unit resyncs */
    set_free(7u);
    K.kb[KB_WR] = g_usb_cells.kbw.wr;
    seq0 = K.pk.seq; wr0 = g_usb_cells.kbw.wr;
    w_report(rbc);
    CHECK(K.kb[KB_DROP] == 2u && K.kb[KB_FR] == 2u, "a dropped keyboard group: kb_drop += 2 by the entry point, kb_fr unchanged");
    CHECK(K.rep.have_previous == false, "the keyboard's unit was resynced (am_hid_report_init) by the entry point");
    CHECK(g_usb_cells.kbw.wr == wr0 && (uint8_t)(K.pk.seq - seq0) == 2u, "nothing stored, two SEQ values spent (the gap the bridge will see)");
}

/* ---- (3) a mouse or pad drop does not reset the keyboard's unit --------------------------------------------------------------- */
static void foreign_drop_leaves_keyboard(void)
{
    uint8_t ra[8] = { 0, 0, 0x04, 0, 0, 0, 0, 0 };
    uint32_t wr0;

    wp_open();
    set_free(300u); g_usb_cells.kbw.wr = 0u; K.kb[KB_WR] = 0u;
    usbh_kbd_mount(0u, 0u);
    usbh_ptr_mount(SLOT_M, 0u);
    usbh_ptr_mount(SLOT_P, 0u);
    w_report(ra);                                              /* 'a' held in the keyboard's unit */
    CHECK(K.rep.have_previous == true, "the keyboard's unit holds 'a'");
    set_free(2u);
    usbh_ptr_unmount(SLOT_M, 0u);                              /* a mouse edge group dropped (no room for 5 bytes) */
    CHECK(PT(PT_DROP) == 1u && PT(PT_UNMOUNT) == 0u && K.kb[KB_DROP] == 0u, "a mouse edge group dropped: pt_drop 1, and kb_drop untouched (the counters name their tenant)");
    CHECK(K.rep.have_previous == true, "the mouse drop did NOT reset the keyboard's unit (FP13)");
    usbh_ptr_unmount(SLOT_P, 0u);                              /* a pad edge group dropped */
    CHECK(PT(PD_DROP) == 1u && PT(PD_UNMOUNT) == 0u && K.kb[KB_DROP] == 0u && K.rep.have_previous == true, "a pad edge group dropped: pd_drop 1, the keyboard's unit untouched");
    set_free(100u); wr0 = g_usb_cells.kbw.wr; K.kb[KB_WR] = wr0;
    w_report(ra);                                              /* the same report, 'a' still held: NO frame (no spurious MAKE for the held key) */
    CHECK(g_usb_cells.kbw.wr == wr0, "the keyboard's next report with 'a' still held emits nothing: no spurious MAKE after a mouse or pad drop");
}

/* ---- (4) the interleavings ------------------------------------------------------------------------------------------------- */
enum { C_KMOUNT, C_KUNMOUNT, C_KREP, C_MMOUNT, C_MUNMOUNT, C_MREP, C_PMOUNT, C_PUNMOUNT, C_PREP, C_TICK, C_POLL, C_N };
static int ip1_ok(void)
{
    uint32_t sum = K.kb[KB_FR] + PT(PT_FR) + PT(PT_FLOOR) + PT(PT_STAT) + PT(PT_MOUNT) + PT(PT_UNMOUNT) + PT(PD_CHG) + PT(PD_MOUNT) + PT(PD_UNMOUNT) + PT(PD_UNSUP);
    return K.kb[KB_WR] == 5u * sum;
}
static void interleavings(void)
{
    uint32_t seed, steps_total = 0u, bad_ip1 = 0u, bad_wr = 0u, bad_wrcopy = 0u, bad_frame = 0u, bad_seq = 0u, runs_nodrop = 0u, drops_runs = 0u, held_runs = 0u;

    for (seed = 1u; seed <= 120u; seed++) {
        uint32_t i, km = 0u, mm = 0u, pm = 0u, ndrop;
        g_rng = seed * 2654435761u + 13u;
        wp_open();
        for (i = 0u; i < 400u; i++) {
            uint32_t op = rnd() % 100u;
            uint8_t r[9];
            uint32_t j;
            memset(r, 0, sizeof r);
            if (op < 6u) { if (km) usbh_kbd_unmount(0u, 0u); else usbh_kbd_mount(0u, 0u); km = !km; }
            else if (op < 12u) { if (mm) usbh_ptr_unmount(SLOT_M, 0u); else usbh_ptr_mount(SLOT_M, 0u); mm = !mm; }
            else if (op < 18u) { if (pm) usbh_ptr_unmount(SLOT_P, 0u); else usbh_ptr_mount(SLOT_P, 0u); pm = !pm; }
            else if (op < 36u) {
                if (km && ring_free() >= 100u) { if (rnd() % 3u == 0u) r[2] = (uint8_t)(0x04u + rnd() % 20u); if (rnd() % 4u == 0u) r[3] = (uint8_t)(0x04u + rnd() % 20u); w_report(r); }
            } else if (op < 56u) {
                if (mm && ring_free() >= 15u) { r[0] = (uint8_t)(rnd() % 8u); r[1] = (uint8_t)rnd(); r[2] = (uint8_t)rnd(); put_report(SLOT_M, r, 3u); usbh_ptr_report(SLOT_M, 0u, 3u); }
            } else if (op < 72u) {
                if (pm && ring_free() >= 5u) { r[0] = (uint8_t)(rnd() % 4u); r[2] = (rnd() % 3u == 0u) ? (uint8_t)(rnd() % 9u) : 0x0Fu; for (j = 3u; j < 7u; j++) r[j] = (rnd() % 3u == 0u) ? (uint8_t)rnd() : 0x80u; put_report(SLOT_P, r, 9u); usbh_ptr_report(SLOT_P, 0u, 9u); }
            } else if (op < 90u) { g_pnow += FLOOR_TICKS * (1u + rnd() % 30u); usbh_ptr_tick(g_pnow); }
            else { (void)wpoll(); }          /* hold_poll is NOT called here: a held pipe would be armed through usbh_pipe_arm, which needs T-PTR's fake xHCI slots (INTERFACE_NOTES_A.txt item 8) */
            steps_total++;
            if (!ip1_ok()) bad_ip1++;
            if (g_usb_cells.kbw.wr % 5u != 0u) bad_wr++;
            if (K.kb[KB_WR] != g_usb_cells.kbw.wr) bad_wrcopy++;
            if (g_usb_cells.kbw.wr - g_usb_cells.kbr.rd > USB_KBW_N) bad_wr++;
        }
        wdrain();
        boundary(kbd_input_port());
        ndrop = K.kb[KB_DROP] + PT(PT_DROP) + PT(PD_DROP);
        if (kbd_input_bridge()->bad_frame != 0u || kbd_input_bridge()->bad_sync != 0u) bad_frame++;
        if (ndrop == 0u) {
            uint32_t k;
            runs_nodrop++;
            for (k = 0u; k + 5u <= g_fed_n; k += 5u) if (g_fed[k + 1u] != (uint8_t)(k / 5u)) { bad_seq++; break; }
            if (kbd_input_bridge()->seq_gaps != 0u) bad_seq++;
        } else drops_runs++;
        if (PT(PT_HOLD) + PT(PD_HOLD) > 0u) held_runs++;
    }
    CHECK(bad_ip1 == 0u, "IP1 holds at every step of %u: kb_wr == 5 * (the published frames of all tenants) (%u violations)", steps_total, bad_ip1);
    CHECK(bad_wr == 0u && bad_wrcopy == 0u, "wr is always a multiple of 5 and never more than 512 ahead of rd; kb_wr is the wr of the last publication by whichever tenant (%u, %u violations)", bad_wr, bad_wrcopy);
    CHECK(bad_frame == 0u, "no torn frame, no bad sync in the bridge over 120 runs (%u runs)", bad_frame);
    CHECK(bad_seq == 0u && runs_nodrop > 0u, "in the %u runs with no drop the SEQ stream is consecutive from 0 and the bridge saw no gap (%u violations); %u runs had drops (counted, allowed)", runs_nodrop, bad_seq, drops_runs);
    (void)held_runs;
}

/* ---- (5) the N-3 boundary ------------------------------------------------------------------------------------------------- */
static void mouse_ready(void)                     /* mouse mounted, the first-run tick done at g_pnow; the next tick far later makes BOTH duties due */
{
    wp_open();
    set_free(300u); g_usb_cells.kbw.wr = 0u; K.kb[KB_WR] = 0u;
    usbh_ptr_mount(SLOT_M, 0u);
    usbh_ptr_tick(g_pnow);                        /* the first call after the mount: deadlines set one period on, nothing emitted */
}
static void duties_at(uint32_t free_bytes, uint32_t want_floor, uint32_t want_stat, uint32_t want_defer, const char *what)
{
    uint32_t wr_before;
    mouse_ready();
    set_free(free_bytes);
    wr_before = g_usb_cells.kbw.wr;
    g_pnow += STAT_TICKS;                         /* a second on: the floor (8 ms) and the repeat (1 s) are both due */
    usbh_ptr_tick(g_pnow);
    CHECK(PT(PT_FLOOR) == want_floor && PT(PT_STAT) == want_stat && PT(PT_DEFER) == want_defer, "free %u (%s): floor %u repeat %u defer %u expected (got %u %u %u)",
          free_bytes, what, want_floor, want_stat, want_defer, PT(PT_FLOOR), PT(PT_STAT), PT(PT_DEFER));
    CHECK(g_usb_cells.kbw.wr - wr_before == 5u * (want_floor + want_stat), "free %u: %u frames published (%u bytes)", free_bytes, want_floor + want_stat, g_usb_cells.kbw.wr - wr_before);
    CHECK(PT(PT_DROP) == 0u && K.kb[KB_DROP] == 0u, "free %u: nothing dropped (a deferral spends no SEQ value)", free_bytes);
}
static void n3_boundary(void)
{
    uint32_t seq0, wr0;
    duties_at(22u, 1u, 1u, 0u, "both emit, the ring is left at 12");
    CHECK(ring_free() == 12u, "after both duties at 22 the ring has 12 free: the reserve (two edge groups)");
    duties_at(17u, 1u, 0u, 1u, "the floor emits; the repeat READS free again, 12, and defers: the two tests read separately");
    duties_at(12u, 0u, 0u, 2u, "both defer");
    duties_at(7u, 0u, 0u, 2u, "both defer");
    duties_at(2u, 0u, 0u, 2u, "both defer");
    /* the threshold itself, with the repeat not due: 15 emits, 14 defers (a ring that is not 2 mod 5 is possible once core 0 drains) */
    mouse_ready(); set_free(15u); g_pnow += FLOOR_TICKS; usbh_ptr_tick(g_pnow);
    CHECK(PT(PT_FLOOR) == 1u && PT(PT_DEFER) == 0u, "free 15: the floor emits (the threshold is >= 15)");
    mouse_ready(); set_free(14u); g_pnow += FLOOR_TICKS; usbh_ptr_tick(g_pnow);
    CHECK(PT(PT_FLOOR) == 0u && PT(PT_DEFER) == 1u, "free 14: the floor defers");
    /* a deferred duty keeps its deadline; when room returns it is emitted ONCE (no catch-up burst), the SEQ values follow in order */
    mouse_ready(); set_free(12u);
    g_pnow += STAT_TICKS; usbh_ptr_tick(g_pnow);                                         /* both deferred */
    g_pnow += FLOOR_TICKS * 40u; usbh_ptr_tick(g_pnow); usbh_ptr_tick(g_pnow);           /* still no room: deferred again, each call */
    CHECK(PT(PT_FLOOR) == 0u && PT(PT_STAT) == 0u && PT(PT_DEFER) >= 4u, "a deferral per call while the ring has no room (pt_defer %u)", PT(PT_DEFER));
    set_free(300u); wr0 = g_usb_cells.kbw.wr; seq0 = K.pk.seq;
    usbh_ptr_tick(g_pnow);
    CHECK(PT(PT_FLOOR) == 1u && PT(PT_STAT) == 1u && g_usb_cells.kbw.wr - wr0 == 10u && (uint8_t)(K.pk.seq - seq0) == 2u,
          "room back: ONE floor frame and ONE repeat frame (no burst for the missed periods), two SEQ values");
    usbh_ptr_tick(g_pnow);
    CHECK(PT(PT_FLOOR) == 1u && PT(PT_STAT) == 1u, "the same instant again: nothing more (the deadlines advanced to now + period)");
    /* the order of the two publications: the floor (PTR_BTN) before the repeat (DEV_STATUS 1) */
    mouse_ready(); set_free(300u); g_usb_cells.kbw.wr = 0u; K.kb[KB_WR] = 0u;
    g_pnow += STAT_TICKS; usbh_ptr_tick(g_pnow);
    CHECK(g_usb_cells.kbw.wr == 10u && g_usb_cells.kbw.data[2] == AM_PKT_PTR_BTN && g_usb_cells.kbw.data[7] == AM_PKT_DEV_STATUS && g_usb_cells.kbw.data[8] == AM_PKT_DEV_ATTACHED,
          "the floor group is published before the repeat group (two publications)");
}
static void report_room(void)
{
    uint8_t m[3] = { 0x01, 5, 0xFB };
    uint8_t p[9] = { 0x00, 0x00, 0x0F, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00 };
    uint32_t wr0;

    /* the mouse report: 15 bytes (BTN, DX, DY): at free 15 it is fed, at 14 it is PARKED (MJ-8.5 (a), MJ-8.10): unchanged by N-3 */
    wp_open(); usbh_ptr_mount(SLOT_M, 0u); set_free(15u); wr0 = g_usb_cells.kbw.wr;
    put_report(SLOT_M, m, 3u); usbh_ptr_report(SLOT_M, 0u, 3u);
    CHECK(g_usb_cells.kbw.wr - wr0 == 15u && PT(PT_REP) == 1u && PT(PT_PARK) == 0u, "a mouse report at free 15 is fed: three frames");
    wp_open(); usbh_ptr_mount(SLOT_M, 0u); set_free(14u); wr0 = g_usb_cells.kbw.wr;
    put_report(SLOT_M, m, 3u); usbh_ptr_report(SLOT_M, 0u, 3u);
    CHECK(g_usb_cells.kbw.wr == wr0 && PT(PT_REP) == 0u && PT(PT_PARK) == 1u && usbh_state.ptr.pend_len == 3u && PT(PT_LOST) == 0u, "a mouse report at free 14 is PARKED whole (no frame, no SEQ), not discarded");
    /* a parked report while the ring stays at the reserve (12): never fed (12 < 15), the pipe held; the reserve is not eaten by a mouse report */
    set_free(12u);
    usbh_ptr_hold_poll();
    CHECK(usbh_state.ptr.pend_len == 3u && PT(PT_UNPARK) == 0u && g_usb_cells.kbw.wr == USB_KBW_N - 12u, "at the reserve (free 12) the parked report waits: the mouse cannot take the reserve");
    set_free(300u);
    usbh_ptr_hold_poll();
    CHECK(usbh_state.ptr.pend_len == 0u && PT(PT_UNPARK) == 1u && PT(PT_REP) == 1u, "room back: the parked report is fed once");
    /* the pad's report: 5 bytes: at free 5 it is fed, at 4 it is lost un-fed (MJ-8.5 (b)); at the reserve (12 or 7) it IS fed: the pad CAN take the reserve (N-3, section 3.3: stated) */
    wp_open(); usbh_ptr_mount(SLOT_P, 0u); set_free(5u); wr0 = g_usb_cells.kbw.wr;
    put_report(SLOT_P, p, 9u); usbh_ptr_report(SLOT_P, 0u, 9u);
    CHECK(g_usb_cells.kbw.wr - wr0 == 5u && PT(PD_CHG) == 1u && PT(PD_LOST) == 0u, "a pad report at free 5 is fed: one SW_STATE frame");
    wp_open(); usbh_ptr_mount(SLOT_P, 0u); set_free(4u); wr0 = g_usb_cells.kbw.wr;
    put_report(SLOT_P, p, 9u); usbh_ptr_report(SLOT_P, 0u, 9u);
    CHECK(g_usb_cells.kbw.wr == wr0 && PT(PD_LOST) == 1u && PT(PD_CHG) == 0u && PT(PD_DROP) == 0u, "a pad report at free 4 is discarded un-fed (pd_lost 1), no SEQ spent, nothing dropped");
    wp_open(); usbh_ptr_mount(SLOT_P, 0u); set_free(12u); wr0 = g_usb_cells.kbw.wr;
    put_report(SLOT_P, p, 9u); usbh_ptr_report(SLOT_P, 0u, 9u);
    CHECK(g_usb_cells.kbw.wr - wr0 == 5u && PT(PD_CHG) == 1u, "a pad report at the reserve (12) is fed: it CAN consume the reserve (named in N-3 section 3.3)");
}

int main(void)
{
    int f0;
    printf("=== R0574 T-CELLS-P: the ring with three producers; the shared publisher; the N-3 boundary ===\n");
    f0 = fails; publisher();
    printf("  [%s] (1) the shared publisher: {published, dropped}, no counting, no resync; usbh_kbd_free; the stage guard\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; keyboard_entry_points();
    printf("  [%s] (2) the keyboard's entry points count kb_fr and kb_drop and resync the unit\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; foreign_drop_leaves_keyboard();
    printf("  [%s] (3) a mouse or pad drop does not reset the keyboard's unit\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; interleavings();
    printf("  [%s] (4) three tenants, 120 random interleavings of whole entry points: IP1, wr, kb_wr, frames, SEQ\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; n3_boundary();
    printf("  [%s] (5) N-3: the floor and the repeat at free 22, 17, 15, 14, 12, 7, 2; deferral keeps the deadline; the order of the two groups\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; report_room();
    printf("  [%s] (5b) the report room tests: mouse 15 (parked below), pad 5 (lost below), the reserve eaten by the pad and never by the mouse\n", fails > f0 ? "FAIL" : "PASS");
    printf("T-CELLS-P: %d checks, %d PASS, %d FAIL\n[%s] T-CELLS-P\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
