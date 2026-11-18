/*
 * test_dm_filter.c - R0564 T-FILTER (ADR-0086 Acceptance 5, D2; spec 5.2, 5.3, 10.2): Gate 0's filter prototype
 * (docs/gate0/filter_proto.c) REBUILT ON THE IMPLEMENTED UNITS: src/hal/rpi4/am_disk_menu.c (the filter, the host step) and
 * src/hal/am_input_port.c (the port, its refusals and its recovery), wired exactly as kbd_input.c wires them (sink_event, sink_reset,
 * sink_pointing, sink_host, the poll's host step). The "guest" is the port's dispatch: stubs of the model entry points record what the
 * models would receive at the boundary. The driver's part (ks_menu_step) is played by drv_field(): it writes the view each field and
 * takes a posted request, answering with a random outcome (the publication wait is T-SWAP's).
 *
 *   P1  identity with the menu never opened: the guest's event sequence equals the unfiltered path's (200 seeds, SEQ gaps included)
 *   P2  the menu used, no gaps: no orphan BREAK, no stuck key, Caps Lock equal to the RP2040's, buttons released at quiescence
 *       (1,000 seeds x 20,000 steps)
 *   P3  the same with SEQ gaps: no stuck key, buttons released (1,000 seeds)
 *   P4  no MAKE reaches the queue while the menu is open (1,000 seeds)
 *   C5  deterministic cases: a full queue (4,096 events) and refusals at open, at close and while open; RESET while open (the close's
 *       pushes before the RESET's); keyboard ATTACHED and DETACHED while open; DEV_STATUS attach and detach per class while open, and
 *       a detach while CLOSED (C-6)
 * The mutants are run by mutate_dm_filter.sh (each must make this test FAIL).
 */
#include <stdlib.h>
#include "aminds/am_input_port.h"
#include "aminds/am_packet.h"
#include "am_disk_menu.h"
#include "dm_test.h"

#define CAPS AM_DM_KEY_CAPS

/* ---------------- the guest: stubs of the model entry points ------------------------------------------------------------------- */
static uint8_t g_guest_down[128];
static unsigned g_guest_btn, g_guest_sw;
static unsigned long g_orphan_break, g_make_while_held, g_events, g_resets;
static int g_log_on;
static uint8_t g_log[200000][2];
static unsigned long g_log_n;
static int g_seq_log_on;                 /* the dispatch order, for C5's ordering cases */
static unsigned g_seq[64], g_seq_n;      /* (family<<16)|(kind<<8)|arg */

bool am_kbd_post_event(am_kbd_model_t *m, am_kbd_event_t ev)
{
    (void)m;
    g_events++;
    if (g_log_on && g_log_n < 200000u) { g_log[g_log_n][0] = (uint8_t)ev.kind; g_log[g_log_n][1] = ev.code; g_log_n++; }
    if (g_seq_log_on && g_seq_n < 64u) g_seq[g_seq_n++] = (1u << 16) | ((unsigned)ev.kind << 8) | ev.code;
    if (ev.kind == AM_KBD_EV_MAKE) {
        if (ev.code != CAPS && g_guest_down[ev.code & 0x7Fu]) g_make_while_held++;
        g_guest_down[ev.code & 0x7Fu] = 1u;
    } else if (ev.kind == AM_KBD_EV_BREAK) {
        if (ev.code != CAPS && !g_guest_down[ev.code & 0x7Fu]) g_orphan_break++;
        g_guest_down[ev.code & 0x7Fu] = 0u;
    }
    return true;
}
void am_kbd_post_reset(am_kbd_model_t *m) { (void)m; g_resets++; if (g_seq_log_on && g_seq_n < 64u) g_seq[g_seq_n++] = (2u << 16); }
void am_kbd_model_tick(am_kbd_model_t *m, uint32_t us) { (void)m; (void)us; }
bool am_kbd_reset_asserted(const am_kbd_model_t *m) { (void)m; return false; }
void am_kbd_model_reset(am_kbd_model_t *m) { (void)m; }
bool am_pointing_post(am_pointing_model_t *m, am_pointing_event_t ev)
{
    (void)m;
    if (g_seq_log_on && g_seq_n < 64u) g_seq[g_seq_n++] = (3u << 16) | ((unsigned)ev.kind << 8) | ev.arg;
    if (ev.kind == AM_PTR_EV_BTN) g_guest_btn = ev.arg;
    if (ev.kind == AM_PTR_EV_SW) g_guest_sw = ev.arg;
    if (ev.kind == AM_PTR_EV_DEV_STATUS && (ev.arg & AM_PKT_DEV_ATTACHED) == 0u) {   /* the model clears the device on a detach */
        if (ev.arg & AM_PKT_DEV_SWITCH) g_guest_sw = 0u; else g_guest_btn = 0u;
    }
    return true;
}
void am_pointing_model_field(am_pointing_model_t *m) { (void)m; }
am_status_t am_machine_reset(am_machine_t *machine) { (void)machine; return AM_OK; }

/* ---------------- kbd_input.c's wiring, verbatim in shape ------------------------------------------------------------------------ */
static am_input_port_t g_port;
static am_disk_menu_t g_menu;
static int g_filter;                     /* 0: kbd_input.c without the option (the reference path) */

static void sink_event(am_kbd_event_t ev)
{
    if (g_filter && !am_disk_menu_filter_key(&g_menu, &g_port, ev)) return;
    (void)am_input_port_push_key(&g_port, ev);
}
static void sink_reset(void)
{
#ifndef DM_HARNESS_MUT_RESET_FIRST       /* mutant M4 of mutate_dm_filter.sh: the RESET pushed before the close */
    if (g_filter) (void)am_disk_menu_reset(&g_menu, &g_port);
    (void)am_input_port_push_reset(&g_port);
#else
    (void)am_input_port_push_reset(&g_port);
    if (g_filter) (void)am_disk_menu_reset(&g_menu, &g_port);
#endif
}
static void sink_pointing(am_pointing_event_t ev)
{
    if (g_filter && !am_disk_menu_filter_pointing(&g_menu, &g_port, ev)) return;
    (void)am_input_port_push_pointing(&g_port, ev);
}
static void sink_host(uint8_t fn) { if (g_filter) am_disk_menu_host(&g_menu, &g_port, fn); }
static void poll_step(void) { if (g_filter) am_disk_menu_host_step(&g_menu, &g_port); }

/* ---------------- the driver's part: once a field (ks_menu_step, simplified: no publication wait) ------------------------------ */
static uint32_t rng;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static void drv_field(void)
{
    am_dm_hostview_t hv;
    am_dm_view_t v;
    if (!g_filter) return;
    am_disk_menu_drv_poll(&g_menu, &hv, 0);
    if (hv.pending) {
        static const am_dm_outcome_t outs[] = { AM_DM_OUT_ARMED, AM_DM_OUT_ARMED, AM_DM_OUT_SAME, AM_DM_OUT_REFUSED_PENDING,
                                                AM_DM_OUT_REFUSED_EJECT, AM_DM_OUT_REFUSED_KEPT, AM_DM_OUT_EMPTY_LOAD };
        am_disk_menu_drv_poll(&g_menu, &hv, 1);
        am_disk_menu_drv_outcome(&g_menu, hv.req_seq, outs[rnd() % (sizeof outs / sizeof outs[0])]);
    }
    if (hv.state != AM_DM_CLOSED) {
        v.count = 5u; v.place = 0u; v.current = 0u; v.drive = AM_DM_DRIVE_CATALOGUED; v.busy = 0u;
        am_disk_menu_drv_view(&g_menu, &v);
    }
}

/* ---------------- the hand, the RP2040 and the bridge ---------------------------------------------------------------------------- */
static uint8_t phys[128], bridge_held[128];
static int rp_caps;
static unsigned phys_btn, phys_sw;
static int caps_unreliable;              /* a detach or a gap happened: the bridge's release-all touches the lock (today's behaviour) */

static void wire_key(am_kbd_ev_kind_t k, uint8_t c)
{
    am_kbd_event_t e; e.kind = k; e.code = c;
    if (k == AM_KBD_EV_MAKE) bridge_held[c] = 1u; else if (k == AM_KBD_EV_BREAK) bridge_held[c] = 0u;
    sink_event(e);
    poll_step();
}
static void wire_ptr(am_pointing_ev_kind_t k, uint8_t a) { am_pointing_event_t e; e.kind = k; e.arg = a; sink_pointing(e); poll_step(); }
static void wire_host(void) { sink_host(AM_PKT_HOST_MENU); poll_step(); }
static void wire_reset(void) { sink_reset(); poll_step(); }
static void gap(void)                    /* am_input_bridge.c's release_all, then clear_pointing */
{
    unsigned c;
    for (c = 0u; c < 128u; c++) if (bridge_held[c]) { bridge_held[c] = 0u; wire_key(AM_KBD_EV_BREAK, (uint8_t)c); }
    wire_ptr(AM_PTR_EV_BTN, 0u); wire_ptr(AM_PTR_EV_SW, 0u);
    caps_unreliable = 1;
}
static void boundary(void) { (void)am_input_port_boundary(&g_port, NULL, 1, 20000u); drv_field(); poll_step(); }

static void reset_all(int filter, uint32_t seed)
{
    static am_kbd_model_t *fake_kbd = (am_kbd_model_t *)0x1;       /* never dereferenced: the stubs ignore it */
    static am_pointing_model_t *fake_ptr = (am_pointing_model_t *)0x1;
    g_filter = filter;
    am_disk_menu_init(&g_menu);
    memset(phys, 0, sizeof phys); memset(bridge_held, 0, sizeof bridge_held);
    memset(g_guest_down, 0, sizeof g_guest_down);
    g_guest_btn = g_guest_sw = 0u; rp_caps = 0; phys_btn = phys_sw = 0u; caps_unreliable = 0;
    g_orphan_break = g_make_while_held = g_events = g_resets = 0u; g_log_n = 0u; g_seq_n = 0u;
    am_input_port_init(&g_port, fake_kbd, fake_ptr);
    rng = seed ? seed : 1u;
}

/* One random session. menu: allow F12. gaps: allow SEQ gaps. extra: also RESET, keyboard and device detach/attach. */
static int session(int filter, int menu, int gaps, int extra, uint32_t seed, unsigned steps, int quiet)
{
    unsigned i;
    reset_all(filter, seed);
    for (i = 0u; i < steps; i++) {
        uint32_t r = rnd() % 100u;
        uint8_t c = (uint8_t)(rnd() % 0x68u);
        if (c == CAPS) c = 0x20u;
        if (r < 30u) {
            if (!phys[c]) { phys[c] = 1u; wire_key(AM_KBD_EV_MAKE, c); }
        } else if (r < 58u) {
            unsigned k, n = 0u; uint8_t pick = 0u;
            for (k = 0u; k < 128u; k++) if (phys[k] && (rnd() % (++n)) == 0u) pick = (uint8_t)k;
            if (n) { phys[pick] = 0u; wire_key(AM_KBD_EV_BREAK, pick); }
        } else if (r < 62u) {
            rp_caps = !rp_caps; wire_key(rp_caps ? AM_KBD_EV_MAKE : AM_KBD_EV_BREAK, CAPS);
        } else if (r < 66u && menu) {
            wire_host();
        } else if (r < 70u) {
            phys_btn ^= 1u; wire_ptr(AM_PTR_EV_BTN, (uint8_t)phys_btn);
        } else if (r < 71u) {
            phys_sw ^= 0x10u; wire_ptr(AM_PTR_EV_SW, (uint8_t)phys_sw);
        } else if (r < 72u && gaps) {
            gap();
        } else if (r < 73u && extra) {
            uint32_t w = rnd() % 4u;
            if (w == 0u) { wire_reset(); }
            else if (w == 1u) {                       /* the mouse unplugged (its button let go with it) and plugged back */
                phys_btn = 0u; wire_ptr(AM_PTR_EV_DEV_STATUS, 0x00u); wire_ptr(AM_PTR_EV_DEV_STATUS, AM_PKT_DEV_ATTACHED);
            } else if (w == 2u) {                     /* the joystick unplugged and plugged back */
                phys_sw = 0u; wire_ptr(AM_PTR_EV_DEV_STATUS, AM_PKT_DEV_SWITCH); wire_ptr(AM_PTR_EV_DEV_STATUS, AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED);
            } else {                                  /* the keyboard unplugged (the bridge's release-all, STATUS 0) and plugged back */
                unsigned k;
                for (k = 0u; k < 128u; k++) { if (bridge_held[k]) { bridge_held[k] = 0u; wire_key(AM_KBD_EV_BREAK, (uint8_t)k); } phys[k] = 0u; }
                wire_key(AM_KBD_EV_STATUS, AM_PKT_STATUS_DETACHED);
                wire_key(AM_KBD_EV_STATUS, AM_PKT_STATUS_ATTACHED);
                caps_unreliable = 1;
            }
        } else {
            boundary();
        }
    }
    {   /* quiesce: the hand lets go, the menu is closed by F12 (or its request answered), boundaries run */
        unsigned k, n;
        for (k = 0u; k < 128u; k++) if (phys[k]) { phys[k] = 0u; wire_key(AM_KBD_EV_BREAK, (uint8_t)k); }
        if (phys_btn) { phys_btn = 0u; wire_ptr(AM_PTR_EV_BTN, 0u); }
        if (phys_sw) { phys_sw = 0u; wire_ptr(AM_PTR_EV_SW, 0u); }
        for (n = 0u; n < 4u && g_filter && g_menu.state != AM_DM_CLOSED; n++) {
            boundary();
            if (g_menu.state == AM_DM_OPEN) wire_host();
        }
        boundary(); boundary();
    }
    {
        unsigned k, stuck = 0u;
        int caps_ok = (gaps || caps_unreliable) ? 1 : ((int)g_guest_down[CAPS] == rp_caps);
        int bad;
        for (k = 0u; k < 128u; k++) if (k != CAPS && g_guest_down[k]) stuck++;
        bad = (!gaps && !caps_unreliable && g_orphan_break) || stuck || !caps_ok || g_guest_btn != 0u || g_guest_sw != 0u || g_make_while_held
              || (g_filter && g_menu.state != AM_DM_CLOSED);
        if (!quiet || bad)
            printf("  seed %-6u filter=%d menu=%d gaps=%d extra=%d: events %lu, opens %u, withheld %u, released %u, dropped %u, orphan %u, "
                   "guest orphan BREAKs %lu, MAKE of a held key %lu, stuck %u, btn %u, sw %u, caps %s, menu %s%s\n",
                   seed, filter, menu, gaps, extra, g_events, g_menu.opens, g_menu.withheld, g_menu.released, g_menu.dropped, g_menu.orphan,
                   g_orphan_break, g_make_while_held, stuck, g_guest_btn, g_guest_sw, caps_ok ? "agrees" : "DIFFERS",
                   g_menu.state == AM_DM_CLOSED ? "closed" : "NOT CLOSED", bad ? "  <-- VIOLATION" : "");
        return bad;
    }
}

static int leak_session(uint32_t seed, unsigned steps)
{
    unsigned long leaks = 0u;
    unsigned i;
    reset_all(1, seed);
    for (i = 0u; i < steps; i++) {
        uint32_t r = rnd() % 100u;
        uint8_t c = (uint8_t)(rnd() % 0x68u);
        uint32_t tail_before = g_port.tail;
        int was_open = g_menu.state != AM_DM_CLOSED;
        if (c == CAPS) c = 0x20u;
        if (r < 40u) { if (!phys[c]) { phys[c] = 1u; wire_key(AM_KBD_EV_MAKE, c); } }
        else if (r < 70u) { unsigned k; for (k = 0u; k < 128u; k++) if (phys[k]) { phys[k] = 0u; wire_key(AM_KBD_EV_BREAK, (uint8_t)k); break; } }
        else if (r < 76u) { rp_caps = !rp_caps; wire_key(rp_caps ? AM_KBD_EV_MAKE : AM_KBD_EV_BREAK, CAPS); }
        else if (r < 82u) { wire_host(); continue; }
        else { boundary(); continue; }
        if (was_open && g_menu.state != AM_DM_CLOSED) {
            uint32_t t;
            for (t = tail_before; t != g_port.tail; t = (t + 1u) % AM_INPUT_PORT_CAP)
                if (g_port.q[t].kind == AM_INPUT_EV_KEY && g_port.q[t].u.key.kind == AM_KBD_EV_MAKE) leaks++;
        }
    }
    return leaks != 0u;
}

/* ---------------- C5's deterministic cases ---------------------------------------------------------------------------------------- */
static void open_and_view(void) { wire_host(); boundary(); }   /* F12, then a field: the first view is read */
static void fill_queue(void)
{
    am_pointing_event_t e; e.kind = AM_PTR_EV_DX; e.arg = 1u;
    while (g_port.count < AM_INPUT_PORT_CAP) (void)am_input_port_push_pointing(&g_port, e);   /* the hand moves the mouse a lot */
}
static void c5(void)
{
    unsigned k;

    SECTION("C5: a full queue, the release at open refused: the recovery releases, the later physical BREAK is dropped");
    reset_all(1, 1u);
    wire_key(AM_KBD_EV_MAKE, 0x20u); phys[0x20] = 1u; boundary();
    CHECK(g_guest_down[0x20] == 1u, "the guest holds 0x20");
    fill_queue();
    wire_host();                                                  /* open: the BREAK of 0x20 is refused (the queue is full) */
    CHECK(g_port.recovering && am_input_port_key_down(&g_port, 0x20u), "the refusal leaves 0x20 in down for the recovery");
    CHECK(g_menu.released == 1u && (g_menu.owned[0x20 >> 3] >> (0x20 & 7)) & 1u, "the refused BREAK counted as released, 0x20 owned");
    boundary();                                                   /* the recovery: a BREAK for 0x20 */
    CHECK(g_guest_down[0x20] == 0u && g_orphan_break == 0u, "the recovery released 0x20 to the guest");
    wire_host(); boundary();                                      /* close */
    phys[0x20] = 0u; wire_key(AM_KBD_EV_BREAK, 0x20u); boundary();   /* the physical release, later */
    CHECK(g_orphan_break == 0u && g_menu.dropped == 1u, "the physical BREAK was dropped as owned (dropped %u, orphans %lu)", g_menu.dropped, g_orphan_break);

    SECTION("C5: a BREAK refused before the open, the key pressed again after the close: the fresh press is the guest's (owned cleared)");
    reset_all(1, 8u);
    wire_key(AM_KBD_EV_MAKE, 0x22u); phys[0x22] = 1u; boundary();
    fill_queue();
    phys[0x22] = 0u; wire_key(AM_KBD_EV_BREAK, 0x22u);           /* refused: 0x22 stays in down */
    CHECK(am_input_port_key_down(&g_port, 0x22u), "the refused BREAK left 0x22 in down");
    wire_host();                                                  /* open: owns 0x22 (its BREAK attempted, refused again) */
    boundary();                                                   /* the recovery releases 0x22 to the guest */
    wire_host(); boundary();                                      /* close */
    CHECK(g_guest_down[0x22] == 0u, "the guest no longer holds 0x22");
    phys[0x22] = 1u; wire_key(AM_KBD_EV_MAKE, 0x22u); boundary(); /* a fresh press, menu closed */
    CHECK(g_guest_down[0x22] == 1u, "the fresh press reached the guest");
    phys[0x22] = 0u; wire_key(AM_KBD_EV_BREAK, 0x22u); boundary();
    CHECK(g_guest_down[0x22] == 0u, "its release reached the guest too: no stuck key (a MAKE while closed clears owned)");

    SECTION("C5: a refusal at close (the Caps restore and the button refused); the recovery leaves no stuck key, no orphan");
    reset_all(1, 2u);
    phys_btn = 1u; wire_ptr(AM_PTR_EV_BTN, 1u); boundary();
    open_and_view();
    rp_caps = 1; wire_key(AM_KBD_EV_MAKE, CAPS);                  /* Caps pressed while open: recorded only */
    fill_queue();
    wire_host();                                                  /* close: the Caps edge and BTN 1 are refused */
    CHECK(g_port.recovering, "the close's pushes were refused");
    boundary(); boundary();
    phys_btn = 0u; wire_ptr(AM_PTR_EV_BTN, 0u); boundary();
    for (k = 0u, g_make_while_held = g_make_while_held; k < 128u; k++) CHECK(k == CAPS || g_guest_down[k] == 0u, "no stuck key 0x%02x", k);
    CHECK(g_orphan_break == 0u && g_guest_btn == 0u, "no orphan BREAK, the button released");

    SECTION("C5: a refusal while open (the queue full, STATUS passes and is refused): nothing pushed by the menu, the menu still works");
    reset_all(1, 3u);
    open_and_view();
    fill_queue();
    wire_key(AM_KBD_EV_STATUS, AM_PKT_STATUS_ATTACHED);           /* passes the filter, refused by the port */
    wire_key(AM_KBD_EV_MAKE, 0x30u); phys[0x30] = 1u;             /* withheld */
    boundary(); boundary();
    wire_key(AM_KBD_EV_MAKE, AM_DM_KEY_ESC); phys[AM_DM_KEY_ESC] = 1u;   /* Esc closes */
    CHECK(g_menu.state == AM_DM_CLOSED, "Esc closed the menu after the refusal's recovery");
    phys[0x30] = 0u; wire_key(AM_KBD_EV_BREAK, 0x30u); phys[AM_DM_KEY_ESC] = 0u; wire_key(AM_KBD_EV_BREAK, AM_DM_KEY_ESC); boundary();
    CHECK(g_orphan_break == 0u && g_guest_down[0x30] == 0u && g_guest_down[AM_DM_KEY_ESC] == 0u, "no orphan, nothing stuck");

    SECTION("C5: RESET while open: the close's pushes reach the guest BEFORE the RESET");
    reset_all(1, 4u);
    phys_btn = 1u; wire_ptr(AM_PTR_EV_BTN, 1u); boundary();
    open_and_view();
    rp_caps = 1; wire_key(AM_KBD_EV_MAKE, CAPS);
    g_seq_log_on = 1; g_seq_n = 0u;
    wire_reset(); boundary();
    g_seq_log_on = 0;
    CHECK(g_menu.state == AM_DM_CLOSED, "RESET closed the menu");
    CHECK(g_seq_n == 3u, "three events dispatched: the Caps MAKE, BTN 1, the RESET (got %u)", g_seq_n);
    CHECK(g_seq_n == 3u && g_seq[0] == ((1u << 16) | ((unsigned)AM_KBD_EV_MAKE << 8) | CAPS) && g_seq[1] == ((3u << 16) | ((unsigned)AM_PTR_EV_BTN << 8) | 1u)
          && g_seq[2] == (2u << 16), "in the order: Caps restore, button restore, RESET");
    CHECK(g_resets == 1u, "the RESET reached the guest");

    SECTION("C5: keyboard DETACHED and ATTACHED while open");
    reset_all(1, 5u);
    open_and_view();
    wire_key(AM_KBD_EV_MAKE, 0x31u); phys[0x31] = 1u;             /* owned while open */
    bridge_held[0x31] = 1u;
    for (k = 0u; k < 128u; k++) { if (bridge_held[k]) { bridge_held[k] = 0u; wire_key(AM_KBD_EV_BREAK, (uint8_t)k); } phys[k] = 0u; }
    wire_key(AM_KBD_EV_STATUS, AM_PKT_STATUS_DETACHED);
    wire_key(AM_KBD_EV_STATUS, AM_PKT_STATUS_ATTACHED);
    for (k = 0u; k < 16u; k++) CHECK(g_menu.owned[k] == 0u, "ATTACHED cleared owned[%u]", k);
    wire_host(); boundary();
    wire_key(AM_KBD_EV_MAKE, 0x31u); phys[0x31] = 1u; boundary();   /* a fresh press after the close is the guest's */
    CHECK(g_guest_down[0x31] == 1u, "a fresh press after the re-attach reaches the guest");
    wire_key(AM_KBD_EV_BREAK, 0x31u); phys[0x31] = 0u; boundary();
    CHECK(g_guest_down[0x31] == 0u && g_orphan_break == 0u, "and its release too, no orphan");

    SECTION("C5: DEV_STATUS detach while open, per class: the close pushes no button of a detached class");
    reset_all(1, 6u);
    phys_btn = 1u; wire_ptr(AM_PTR_EV_BTN, 1u);
    phys_sw = 0x10u; wire_ptr(AM_PTR_EV_SW, 0x10u); boundary();
    open_and_view();
    CHECK(g_guest_btn == 0u && g_guest_sw == 0u, "the open released both");
    phys_btn = 0u; wire_ptr(AM_PTR_EV_DEV_STATUS, 0x00u);         /* the mouse detached */
    wire_host(); boundary();                                      /* close */
    CHECK(g_guest_btn == 0u, "the detached mouse's button is not re-pressed (btn %u)", g_guest_btn);
    CHECK(g_guest_sw == 0x10u, "the joystick, still attached and held, is restored (sw 0x%02x)", g_guest_sw);
    open_and_view();
    phys_sw = 0u; wire_ptr(AM_PTR_EV_DEV_STATUS, AM_PKT_DEV_SWITCH);   /* the joystick detached while open */
    wire_host(); boundary();
    CHECK(g_guest_sw == 0u, "the detached joystick is not re-pressed (sw 0x%02x)", g_guest_sw);
    wire_ptr(AM_PTR_EV_DEV_STATUS, AM_PKT_DEV_ATTACHED); wire_ptr(AM_PTR_EV_DEV_STATUS, AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED); boundary();
    CHECK(g_guest_btn == 0u && g_guest_sw == 0u, "the re-attaches press nothing");

    SECTION("C5 (C-6): a mouse detached with its button held while the menu is CLOSED is not re-pressed by the next open-then-close");
    reset_all(1, 7u);
    phys_btn = 1u; wire_ptr(AM_PTR_EV_BTN, 1u); boundary();
    phys_btn = 0u; wire_ptr(AM_PTR_EV_DEV_STATUS, 0x00u); boundary();   /* detached while closed: the model clears it */
    CHECK(g_guest_btn == 0u, "the model cleared the button at the detach");
    open_and_view(); wire_host(); boundary();
    CHECK(g_guest_btn == 0u, "the open-then-close pressed nothing (btn %u)", g_guest_btn);
}

int main(void)
{
    unsigned s, identical = 0u, bad;
    printf("R0564 T-FILTER: the filter on the implemented units (am_disk_menu.c, am_input_port.c)\n");

    SECTION("P1 identity: the menu never opened -> the guest's event sequence equals the unfiltered path's (gaps and extras included)");
    for (s = 1u; s <= 200u; s++) {
        static uint8_t ref[200000][2]; unsigned long nref;
        g_log_on = 1;
        (void)session(0, 0, 1, 1, s, 20000u, 1);
        nref = g_log_n; memcpy(ref, g_log, nref * 2u);
        (void)session(1, 0, 1, 1, s, 20000u, 1);
        if (nref == g_log_n && memcmp(ref, g_log, nref * 2u) == 0) identical++;
        g_log_on = 0;
    }
    CHECK(identical == 200u, "P1: %u of 200 seeds identical", identical);
    printf("  %u of 200 seeds identical\n", identical);

    SECTION("P2 the menu used, no SEQ gaps: no orphan BREAK, no stuck key, Caps agrees, buttons released (1,000 seeds x 20,000 steps)");
    for (bad = 0u, s = 1u; s <= 1000u; s++) bad += (unsigned)session(1, 1, 0, 0, s, 20000u, 1);
    CHECK(bad == 0u, "P2: %u violations", bad);
    (void)session(1, 1, 0, 0, 7u, 20000u, 0);
    SECTION("P2' the same with RESET, keyboard and device detach/attach (1,000 seeds)");
    for (bad = 0u, s = 1u; s <= 1000u; s++) bad += (unsigned)session(1, 1, 0, 1, s, 20000u, 1);
    CHECK(bad == 0u, "P2': %u violations", bad);
    (void)session(1, 1, 0, 1, 7u, 20000u, 0);

    SECTION("P3 with SEQ gaps: no stuck key, buttons released (1,000 seeds)");
    for (bad = 0u, s = 1u; s <= 1000u; s++) bad += (unsigned)session(1, 1, 1, 1, s, 20000u, 1);
    CHECK(bad == 0u, "P3: %u violations", bad);
    (void)session(1, 1, 1, 1, 7u, 20000u, 0);

    SECTION("P4 nothing pressed while the menu is open reaches the queue as a MAKE (1,000 seeds)");
    for (bad = 0u, s = 1u; s <= 1000u; s++) bad += (unsigned)leak_session(s, 20000u);
    CHECK(bad == 0u, "P4: %u sessions with a MAKE pushed while open", bad);

    c5();
    return dm_done("T-FILTER");
}
