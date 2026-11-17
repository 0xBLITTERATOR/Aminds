/*
 * R0564 Gate 0, item 2 - a SCRATCH PROTOTYPE of the input filter's rules,
 * run against the REAL input port (src/hal/am_input_port.c, unmodified).
 * Not a design of the code Gate 3 writes: it exists to show that the rules
 * proposed in gate0_findings.txt section 2 hold the properties the milestone's
 * acceptance names ("the guest receives no key it did not see pressed") and
 * that, with the menu never opened, the filter is the identity.
 *
 * The filter sits where kbd_input.c's three sinks sit (sink_event,
 * sink_pointing): BEFORE am_input_port_push_*, in the host-facing half. The
 * "guest" is the port's dispatch: stubs of am_kbd_post_event and
 * am_pointing_post record what the models would receive at the boundary.
 *
 * Build (host): cc -std=c11 -O1 -Wall -Wextra -I include
 *   releases/R0564_Disk_Menu/docs/gate0/filter_proto.c src/hal/am_input_port.c
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "aminds/am_input_port.h"

#define CAPS 0x62u
#define ESC  0x45u
#define RET  0x44u

/* ---------------- the guest: stubs of the model entry points ------------- */
static uint8_t g_guest_down[128];
static unsigned g_guest_btn, g_guest_sw;
static unsigned long g_orphan_break, g_make_while_held, g_events;
static int g_log_on;
static uint8_t g_log[200000][2];
static unsigned long g_log_n;

bool am_kbd_post_event(am_kbd_model_t *m, am_kbd_event_t ev)
{
    (void)m;
    g_events++;
    if (g_log_on && g_log_n < 200000u) { g_log[g_log_n][0] = (uint8_t)ev.kind; g_log[g_log_n][1] = ev.code; g_log_n++; }
    if (ev.kind == AM_KBD_EV_MAKE) {
        if (g_guest_down[ev.code & 0x7Fu]) g_make_while_held++;
        g_guest_down[ev.code & 0x7Fu] = 1u;
    } else if (ev.kind == AM_KBD_EV_BREAK) {
        if (!g_guest_down[ev.code & 0x7Fu]) g_orphan_break++;
        g_guest_down[ev.code & 0x7Fu] = 0u;
    }
    return true;
}
void am_kbd_post_reset(am_kbd_model_t *m) { (void)m; }
void am_kbd_model_tick(am_kbd_model_t *m, uint32_t us) { (void)m; (void)us; }
bool am_kbd_reset_asserted(const am_kbd_model_t *m) { (void)m; return false; }
void am_kbd_model_reset(am_kbd_model_t *m) { (void)m; }
bool am_pointing_post(am_pointing_model_t *m, am_pointing_event_t ev)
{
    (void)m;
    if (ev.kind == AM_PTR_EV_BTN) g_guest_btn = ev.arg;
    if (ev.kind == AM_PTR_EV_SW) g_guest_sw = ev.arg;
    return true;
}
void am_pointing_model_field(am_pointing_model_t *m) { (void)m; }
am_status_t am_machine_reset(am_machine_t *machine) { (void)machine; return AM_OK; }

/* ---------------- the filter (the proposal under test) ------------------ */
static am_input_port_t g_port;
static struct {
    int     enabled;        /* 0: no filter at all (the reference path) */
    int     open;
    uint8_t owned[128];     /* keys whose later BREAK the guest must not get */
    int     caps_pending;   /* -1 none, else AM_KBD_EV_MAKE / AM_KBD_EV_BREAK */
    uint8_t btn_wire, sw_wire;
    unsigned long withheld, released, dropped, opens;
} F;

static int port_down(uint8_t c) { return (g_port.down[(c >> 3) & 15u] >> (c & 7u)) & 1u; }

static void push_key(am_kbd_ev_kind_t k, uint8_t c)
{
    am_kbd_event_t e; e.kind = k; e.code = c;
    (void)am_input_port_push_key(&g_port, e);
}
static void push_ptr(am_pointing_ev_kind_t k, uint8_t a)
{
    am_pointing_event_t e; e.kind = k; e.arg = a;
    (void)am_input_port_push_pointing(&g_port, e);
}

static void menu_open(void)
{
#ifdef MUT_NO_RELEASE   /* mutant 3: open without releasing what the guest holds */
    F.open = 1; F.opens++; F.caps_pending = -1; return;
#endif
    unsigned c;
    F.open = 1; F.opens++; F.caps_pending = -1;
    for (c = 0u; c < 128u; c++) {            /* ascending, the recovery's own order */
#ifdef MUT_RELEASE_CAPS   /* mutant 2: release Caps Lock at open like any other key */
        if (port_down((uint8_t)c)) {
#else
        if (c != CAPS && port_down((uint8_t)c)) {
#endif
            push_key(AM_KBD_EV_BREAK, (uint8_t)c);
            F.owned[c] = 1u; F.released++;
        }
    }
    if (F.btn_wire) push_ptr(AM_PTR_EV_BTN, 0u);
    if (F.sw_wire)  push_ptr(AM_PTR_EV_SW, 0u);
}
static void menu_close(void)
{
    F.open = 0;
    if (F.caps_pending >= 0) {
        int guest_locked = port_down(CAPS);
        if ((F.caps_pending == AM_KBD_EV_MAKE) != guest_locked) push_key((am_kbd_ev_kind_t)F.caps_pending, CAPS);
        F.caps_pending = -1;
    }
    if (F.btn_wire) push_ptr(AM_PTR_EV_BTN, F.btn_wire);   /* states, not edges: the hand's current state */
    if (F.sw_wire)  push_ptr(AM_PTR_EV_SW, F.sw_wire);
}
static void menu_key(uint8_t c) { if (c == ESC || c == RET) menu_close(); }

static void host_menu(void) { if (!F.enabled) return; if (F.open) menu_close(); else menu_open(); }

static void filt_key(am_kbd_ev_kind_t k, uint8_t c)
{
    if (!F.enabled) { push_key(k, c); return; }
    if (k == AM_KBD_EV_STATUS) {
        if (c == 1u) memset(F.owned, 0, sizeof F.owned);
        push_key(k, c); return;
    }
    if (F.open) {
        F.withheld++;
        if (c == CAPS) { F.caps_pending = (int)k; return; }
        if (k == AM_KBD_EV_MAKE) { F.owned[c] = 1u; menu_key(c); }
        else F.owned[c] = 0u;
        return;
    }
#ifndef MUT_NO_DROP   /* mutant 1: forward the BREAK of a key the guest never saw pressed */
    if (k == AM_KBD_EV_BREAK && F.owned[c]) { F.owned[c] = 0u; F.dropped++; return; }
#endif
    if (k == AM_KBD_EV_MAKE) F.owned[c] = 0u;
    push_key(k, c);
}
static void filt_ptr(am_pointing_ev_kind_t k, uint8_t a)
{
    if (k == AM_PTR_EV_BTN) F.btn_wire = a;
    if (k == AM_PTR_EV_SW)  F.sw_wire = a;
    if (F.enabled && F.open && k != AM_PTR_EV_DEV_STATUS) { F.withheld++; return; }
    push_ptr(k, a);
}

/* ---------------- the hand, the RP2040 and the bridge ------------------- */
static uint8_t phys[128], bridge_held[128];
static int rp_caps;                      /* the RP2040's lock (am_kbd_state.c:258-263) */
static unsigned phys_btn;
static int pressed_open[128];            /* the press that made the key down happened with the menu open */
static unsigned long g_leak;             /* a guest MAKE for a press made while the menu was open */

static void wire_key(am_kbd_ev_kind_t k, uint8_t c)
{
    if (k == AM_KBD_EV_MAKE) bridge_held[c] = 1u; else bridge_held[c] = 0u;
    filt_key(k, c);
}
static void gap(void)                    /* am_input_bridge.c:65-75 then clear_pointing */
{
    unsigned c;
    for (c = 0u; c < 128u; c++) if (bridge_held[c]) { bridge_held[c] = 0u; filt_key(AM_KBD_EV_BREAK, (uint8_t)c); }
    filt_ptr(AM_PTR_EV_BTN, 0u); filt_ptr(AM_PTR_EV_SW, 0u);
}
static void boundary(void)
{
    unsigned long before = g_events;
    (void)am_input_port_boundary(&g_port, NULL, 0, 0u);
    (void)before;
}

static uint32_t rng;
static uint32_t rnd(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }

/* the guest-MAKE leak check needs to know, at dispatch, which press it is: done by
 * the push-time assertion instead - a MAKE pushed while open is a leak */
static void check_push_leak(void) { }

static void reset_all(int enabled, uint32_t seed)
{
    static am_kbd_model_t *fake_kbd = (am_kbd_model_t *)0x1;   /* never dereferenced: the stubs ignore it */
    static am_pointing_model_t *fake_ptr = (am_pointing_model_t *)0x1;
    memset(&F, 0, sizeof F); F.enabled = enabled; F.caps_pending = -1;
    memset(phys, 0, sizeof phys); memset(bridge_held, 0, sizeof bridge_held); memset(pressed_open, 0, sizeof pressed_open);
    memset(g_guest_down, 0, sizeof g_guest_down);
    g_guest_btn = g_guest_sw = 0u; rp_caps = 0; phys_btn = 0u;
    g_orphan_break = g_make_while_held = g_events = 0u; g_log_n = 0u; g_leak = 0u;
    am_input_port_init(&g_port, fake_kbd, fake_ptr);
    rng = seed ? seed : 1u;
}

/* One random session. menu: allow F12. gaps: allow SEQ gaps. Returns nonzero on a violation. */
static int session(int enabled, int menu, int gaps, uint32_t seed, unsigned steps, int quiet)
{
    unsigned i;
    reset_all(enabled, seed);
    for (i = 0u; i < steps; i++) {
        uint32_t r = rnd() % 100u;
        uint8_t c = (uint8_t)(rnd() % 0x68u);
        if (c == CAPS) c = 0x20u;
        if (r < 30u) {                        /* press */
            if (!phys[c]) {
                phys[c] = 1u; pressed_open[c] = F.open;
                if (F.enabled && !F.open) { /* a guest-bound press */ }
                wire_key(AM_KBD_EV_MAKE, c);
            }
        } else if (r < 60u) {                 /* release a held key */
            unsigned k, n = 0u; uint8_t pick = 0u;
            for (k = 0u; k < 128u; k++) if (phys[k] && (rnd() % (++n)) == 0u) pick = (uint8_t)k;
            if (n) { phys[pick] = 0u; wire_key(AM_KBD_EV_BREAK, pick); }
        } else if (r < 64u) {                 /* Caps Lock press: the RP2040 toggles and sends one edge */
            rp_caps = !rp_caps; wire_key(rp_caps ? AM_KBD_EV_MAKE : AM_KBD_EV_BREAK, CAPS);
        } else if (r < 68u && menu) {         /* F12: a HOST packet, never a key */
            host_menu();
        } else if (r < 72u) {                 /* the mouse's left button changes */
            phys_btn ^= 1u; filt_ptr(AM_PTR_EV_BTN, (uint8_t)phys_btn);
        } else if (r < 73u && gaps) {
            gap();
        } else {
            boundary();
        }
    }
    /* quiesce: the hand lets go of everything, the menu is closed, a boundary runs */
    {
        unsigned k;
        for (k = 0u; k < 128u; k++) if (phys[k]) { phys[k] = 0u; wire_key(AM_KBD_EV_BREAK, (uint8_t)k); }
        if (phys_btn) { phys_btn = 0u; filt_ptr(AM_PTR_EV_BTN, 0u); }
        if (F.enabled && F.open) menu_close();
        boundary();
    }
    {
        unsigned k, stuck = 0u;
        int caps_ok = gaps ? 1 : ((int)g_guest_down[CAPS] == rp_caps);
        for (k = 0u; k < 128u; k++) if (k != CAPS && g_guest_down[k]) stuck++;
        int bad = (!gaps && g_orphan_break) || stuck || !caps_ok || g_guest_btn != 0u || g_make_while_held;
        if (!quiet || bad)
            printf("  seed %-6u filter=%d menu=%d gaps=%d: events %lu, opens %lu, withheld %lu, released-at-open %lu, dropped %lu, "
                   "orphan BREAKs %lu, MAKE of a held key %lu, stuck %u, caps %s%s\n",
                   seed, enabled, menu, gaps, g_events, F.opens, F.withheld, F.released, F.dropped, g_orphan_break,
                   g_make_while_held, stuck, caps_ok ? "agrees" : "DIFFERS", bad ? "  <-- VIOLATION" : "");
        return bad;
    }
}

/* the leak property, checked at the only place a MAKE can reach the port */
static unsigned long g_open_make_pushes;
static int leak_session(uint32_t seed, unsigned steps)
{
    /* re-run with a check: count port MAKE pushes made while F.open (there must be none) */
    unsigned long before;
    g_open_make_pushes = 0u;
    (void)before;
    reset_all(1, seed);
    {
        unsigned i;
        for (i = 0u; i < steps; i++) {
            uint32_t r = rnd() % 100u;
            uint8_t c = (uint8_t)(rnd() % 0x68u);
            uint32_t tail_before = g_port.tail;
            int was_open = F.open;
            if (c == CAPS) c = 0x20u;
            if (r < 40u) { if (!phys[c]) { phys[c] = 1u; wire_key(AM_KBD_EV_MAKE, c); } }
            else if (r < 70u) { unsigned k; for (k = 0u; k < 128u; k++) if (phys[k]) { phys[k] = 0u; wire_key(AM_KBD_EV_BREAK, (uint8_t)k); break; } }
            else if (r < 76u) { rp_caps = !rp_caps; wire_key(rp_caps ? AM_KBD_EV_MAKE : AM_KBD_EV_BREAK, CAPS); }
            else if (r < 82u) { host_menu(); continue; }
            else { boundary(); continue; }
            if (was_open && F.open) {
                uint32_t t;
                for (t = tail_before; t != g_port.tail; t = (t + 1u) % AM_INPUT_PORT_CAP)
                    if (g_port.q[t].kind == AM_INPUT_EV_KEY && g_port.q[t].u.key.kind == AM_KBD_EV_MAKE) g_open_make_pushes++;
            }
        }
    }
    return g_open_make_pushes != 0u;
}

int main(void)
{
    unsigned s, fails = 0u, identical = 0u;
    printf("R0564 Gate 0 filter prototype over the real am_input_port.c\n\n");

    printf("P1 identity: the menu never opened -> the guest's event sequence equals the unfiltered path's (gaps included)\n");
    for (s = 1u; s <= 200u; s++) {
        static uint8_t ref[200000][2]; unsigned long nref;
        g_log_on = 1;
        (void)session(0, 0, 1, s, 20000u, 1);
        nref = g_log_n; memcpy(ref, g_log, nref * 2u);
        (void)session(1, 0, 1, s, 20000u, 1);
        if (nref == g_log_n && memcmp(ref, g_log, nref * 2u) == 0) identical++; else { fails++; printf("  seed %u differs\n", s); }
        g_log_on = 0;
    }
    printf("  %u of 200 seeds identical\n\n", identical);

    printf("P2 no orphan BREAK, no stuck key, Caps agrees, buttons released (menu used, no SEQ gaps), 1000 seeds x 20000 steps\n");
    {
        unsigned bad = 0u;
        for (s = 1u; s <= 1000u; s++) bad += (unsigned)session(1, 1, 0, s, 20000u, 1);
        printf("  violations: %u\n", bad); fails += bad;
        (void)session(1, 1, 0, 7u, 20000u, 0);
    }
    printf("\nP3 with SEQ gaps as well: no stuck key, buttons released (orphans are today's gap behaviour, not counted), 1000 seeds\n");
    {
        unsigned bad = 0u;
        for (s = 1u; s <= 1000u; s++) bad += (unsigned)session(1, 1, 1, s, 20000u, 1);
        printf("  violations: %u\n", bad); fails += bad;
        (void)session(1, 1, 1, 7u, 20000u, 0);
        printf("  the same seed with no filter (today's path, no menu), for the orphan count gaps already cause:\n");
        (void)session(0, 0, 1, 7u, 20000u, 0);
    }
    printf("\nP4 nothing pressed while the menu is open reaches the port as a MAKE, 1000 seeds\n");
    {
        unsigned bad = 0u;
        for (s = 1u; s <= 1000u; s++) bad += (unsigned)leak_session(s, 20000u);
        printf("  sessions with a MAKE pushed while open: %u\n", bad); fails += bad;
    }
    printf("\nresult: %s (%u failures)\n", fails ? "FAIL" : "PASS", fails);
    (void)check_push_leak;
    return fails ? 1 : 0;
}
