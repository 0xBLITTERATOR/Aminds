/*
 * test_tp_e2e.c - R0578 Gate 3 (ADR-0093 Amendment A3, ADR-0090 Amendment A7, ADR-0034 Amendment A3, ADR-0068 Amendment A3, ADR-0086 Amendment A7, RATIFIED by Francesco 2026-12-03,
 * "a: ratifico (Recommended)"; specs/usb_two_players.txt revision 4, section 10 T-E2E, 9.1, AT-4): THE WHOLE CHAIN ON THE PC, his D5 b's proof of player 2:
 *   fake xHCI -> usb_ptr.c (ptr_wrap.c) -> the wire's cells -> kbd_input.c's REAL drain (INCLUDED: at most 16 bytes a call, kbd_input.c:248-250) -> the real bridge, sinks, menu
 *   filter and port -> the real pointing model (aminds_tp_hal, aminds_tp_machine: AM_CORES_USB_PAD2) -> a REAL chipset (am_machine_init), the registers read as T-MODEL reads them
 *   (JOY0DAT/JOY1DAT by the AHRM's Table 8-3, CIA-A PRA bits 6/7, the pot pins cross-checked with POTGOR).
 * Core 3's scenarios are T-ASSIGN's harness (test_tp_assign.c INCLUDED, its main renamed, R0574's technique), its core 0 replaced through the five core0_alt_* pointers by this file's:
 * after every drain call the port's boundary applies the events, and a FIELD HOOK presents them (the boundary that closes a field), so the guest's view is read after every call.
 * G2-3, THE PREFIXES OF 9.1: the drain reads 16 bytes a call and a frame is 5, so where a call ends inside a group depends on how many bytes are pending before the group. The test sets
 * the ring's pending bytes at the group's entry point to a value P with P mod 16 = 16 - 5j (filler frames, then whole 16-byte drain calls: never a partial read), so that the first call
 * that reaches the group ends EXACTLY after its j-th frame; one run for each j. At every call that consumed group bytes the views are recorded and, for the single-event groups of the rows
 * listed (2-3, 5-10, 22, 22b, 25), the claim "no device's word on both ports" is asserted; at the cut 5j the stated intermediate of 9.1 is asserted.
 * The words are disjoint bit sets so that "a device's word on a port" is exact: D0 forward + fire (0x11), D1 left + button 2 (0x24), D2 back + right (0x0A).
 * Built as T-ASSIGN (-DUSBH_HOST_FAKE=1 -DAM_CORES_USB_KBD=1 -DAM_CORES_USB_PTR=1 -DAM_CORES_USB_PAD=1 -DAM_CORES_USB_PAD2=1) WITHOUT the chipset stubs, linked to aminds_tp_hal.
 * Usage: test_tp_e2e [scenario]
 */
#include "fake_x.h"
#include "usb_cells.h"
#include "smp_usb_ctx.h"
#define g_usb_cells (*fk_cells())          /* kbd_input.c's wire body reads the fake's cells (R0573's harness defines its own g_usb_cells; here the fake owns them) */
#include "kbd_input.c"
#undef g_usb_cells
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"

#define main tp_assign_main
#include "test_tp_assign.c"
#undef main

#ifndef AMINDS_DISK_MENU
#error "T-E2E runs kbd_input.c with the menu (aminds_tp_hal: AMINDS_DISK_MENU)"
#endif

static am_machine_t        g_m;
static am_pointing_model_t g_pm;

/* ---- the guest's view (T-MODEL's reading) ------------------------------------------------------------------------------------------------------- */
static uint16_t joydat(unsigned port)
{
    uint16_t v = 0u;
    (void)am_chipset_custom_read(&g_m.chipset, port == 0u ? AM_CHIPSET_CUSTOM_JOY0DAT : AM_CHIPSET_CUSTOM_JOY1DAT, &v);
    return v;
}
static uint8_t dirs(unsigned port)
{
    uint16_t v = joydat(port);
    unsigned b0 = v & 1u, b1 = (v >> 1) & 1u, b8 = (v >> 8) & 1u, b9 = (v >> 9) & 1u;
    return (uint8_t)(((b9 ^ b8) << 0) | ((b1 ^ b0) << 1) | (b9 << 2) | (b1 << 3));
}
static int fire(unsigned port) { return (g_m.chipset.cia_a.port_a_input & (1u << (6u + port))) == 0u; }
static int btn2(unsigned port)
{
    uint16_t v = 0u;
    int pin = (g_m.chipset.pot_pin & (1u << (port * 2u + 1u))) == 0u;
    (void)am_chipset_custom_read(&g_m.chipset, AM_CHIPSET_CUSTOM_POTGOR, &v);
    CHK(pin == (((v >> (10u + 4u * port)) & 1u) == 0u), "port %u: the pot pin and POTGOR disagree (pot_pin 0x%x POTGOR 0x%04x)", port, g_m.chipset.pot_pin, v);
    return pin;
}
static uint8_t view(unsigned port) { return (uint8_t)(dirs(port) | (fire(port) ? 0x10u : 0u) | (btn2(port) ? 0x20u : 0u)); }

/* ---- core 0: the real drain, the boundary after each call, a field ------------------------------------------------------------------------------- */
#define FIELD_EVERY 20u                                                  /* a field every 20 drain calls of the scenario's own pace (one call a millisecond: 50 Hz) */
static uint32_t e_calls, e_fields;
static void e_field(void)
{
    (void)am_input_port_boundary(kbd_input_port(), &g_m, 1, 20000u);
    e_fields++;
}
static void e_call(void)
{
    usb_cells_t *c = fk_cells();
    uint32_t rd = c->kbr.rd, wr = __atomic_load_n(&c->kbw.wr, __ATOMIC_ACQUIRE), n = wr - rd, i;
    if (n > 16u) n = 16u;
    for (i = 0u; i < n; i++) if (wire_n < sizeof wire_buf) wire_buf[wire_n++] = c->kbw.data[(rd + i) & (USB_KBW_N - 1u)];   /* T-ASSIGN's frame list, captured before the call */
    kbd_input_poll();                                                    /* THE drain: kbd_input.c's wire body, at most 16 bytes */
    (void)am_input_port_boundary(kbd_input_port(), &g_m, 0, 0u);        /* the events reach the model at the next boundary (ADR-0068 D3) */
    e_calls++;
}
static uint32_t pending(void) { usb_cells_t *c = fk_cells(); return c->kbw.wr - c->kbr.rd; }
static void (*e_field_watch)(void);
static void e_drain(uint32_t max)
{
    (void)max;
    e_call();
    if (e_calls % FIELD_EVERY == 0u) { e_field(); if (e_field_watch != NULL) e_field_watch(); }
}
static void e_start(void)
{
    memset(&g_m, 0, sizeof g_m);
    (void)am_machine_init(&g_m);
    am_pointing_model_init(&g_pm);
    am_pointing_bind(&g_pm, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    kbd_input_init(NULL);                                                /* no keyboard device in these scenarios: the port's key model is absent */
    kbd_input_bind_pointing(&g_pm);
    e_calls = 0u; e_fields = 0u;
}
/* the ring's pending bytes made EXACTLY 512 - free_target with WHOLE drain calls only (the real drain cannot read less than min(16, pending)): f filler frames and c calls with
 * pending + 5f - 16c = target (5 is invertible mod 16: 5 x 13 = 65 = 1) */
static void e_prefill(uint32_t free_target)
{
    uint32_t target = USB_KBW_N - free_target, p = pending(), f, c;
    f = ((((target + 16u * 64u - p) % 16u) * 13u) % 16u);
    while (p + 5u * f < target) f += 16u;
    c = (p + 5u * f - target) / 16u;
    while (f != 0u || c != 0u) {
        if (f != 0u && room() >= AM_PKT_LEN) { put_filler(); f--; continue; }
        if (c != 0u && pending() >= 16u) { e_call(); c--; continue; }
        CHK(0, "e_prefill: cannot reach %u pending (f %u c %u pending %u)", target, f, c, pending());
        return;
    }
    CHK(pending() == target, "e_prefill: pending %u, want %u", pending(), target);
}

/* ---- the prefix recorder: at the target entry's exit, the drain call by call, a field after each, the views where the call consumed group bytes ---- */
typedef struct { uint32_t cut; uint8_t v0, v1; } snap_t;
static snap_t snaps[64];
static int nsnap, snap_which = -1, snap_kind, snap_hit;
static uint32_t snap_wr0, snap_len;
static void e_enter(int which, uint32_t ws, uint32_t pi)
{
    if (which == snap_which && (snap_kind == ANY || S.s[ws].p[pi].pk == (uint8_t)snap_kind)) {
        snap_which = -1; snap_hit = 1;
        snap_wr0 = fk_cells()->kbw.wr;                                   /* after any prefill of this entry (enter() prefills first): the group starts here */
    }
}
static void e_exit(int which, uint32_t ws, uint32_t pi)
{
    uint32_t start;
    (void)which; (void)ws; (void)pi;
    if (!snap_hit) return;
    snap_hit = 0;
    snap_len = fk_cells()->kbw.wr - snap_wr0;
    nsnap = 0;
    while (pending() != 0u) {
        start = fk_cells()->kbr.rd;
        e_call();
        e_field();
        if ((int32_t)(fk_cells()->kbr.rd - snap_wr0) > 0 && (int32_t)(start - (snap_wr0 + snap_len)) < 0 && nsnap < 64) {
            snaps[nsnap].cut = fk_cells()->kbr.rd - snap_wr0; snaps[nsnap].v0 = view(0u); snaps[nsnap].v1 = view(1u); nsnap++;
        }
    }
}
static void snap_arm(int which, int kind) { snap_which = which; snap_kind = kind; snap_hit = 0; nsnap = 0; snap_len = 0u; }

/* the words of the live devices, for "no device's word on both ports" */
static uint8_t live_w[3];
static void no_double(const char *where, uint8_t v0, uint8_t v1)
{
    int k;
    for (k = 0; k < 3; k++) {
        uint8_t w = live_w[k];
        if (w == 0u) continue;
        CHK(!((v0 & w) == w && (v1 & w) == w), "%s: device D%d's word 0x%02x on BOTH ports (port 0 0x%02x, port 1 0x%02x): 9.1's claim (M22, M14)", where, k, w, v0, v1);
    }
}
/* the group's prefixes: every recorded call checked for doubles; the cut at 5j present and its views as stated */
static void prefixes(const char *where, uint32_t nframes, int j, uint8_t want0, uint8_t want1, uint8_t fin0, uint8_t fin1)
{
    int i, found = 0;
    CHK(snap_len == AM_PKT_LEN * nframes, "%s: the group is %u bytes, want %u (%u frames)", where, snap_len, AM_PKT_LEN * nframes, nframes);
    for (i = 0; i < nsnap; i++) {
        no_double(where, snaps[i].v0, snaps[i].v1);
        if (snaps[i].cut == AM_PKT_LEN * (uint32_t)j) {
            found = 1;
            CHK(snaps[i].v0 == want0 && snaps[i].v1 == want1, "%s: after frame %d of %u: port 0 0x%02x (want 0x%02x), port 1 0x%02x (want 0x%02x)", where, j, nframes, snaps[i].v0, want0,
                snaps[i].v1, want1);
        }
    }
    CHK(found, "%s: no drain call ended after frame %d (the alignment did not cut the group there; %d calls recorded)", where, j, nsnap);
    CHK(nsnap > 0 && snaps[nsnap - 1].v0 == fin0 && snaps[nsnap - 1].v1 == fin1, "%s: after the whole group: port 0 0x%02x (want 0x%02x), port 1 0x%02x (want 0x%02x)", where,
        nsnap > 0 ? snaps[nsnap - 1].v0 : 0xFFu, fin0, nsnap > 0 ? snaps[nsnap - 1].v1 : 0xFFu, fin1);
}
/* the free bytes that make the first call into the group end after its j-th frame: pending = 512 - free with pending mod 16 = 16 - 5j, at least `need` free */
static uint32_t free_for(int j, uint32_t need)
{
    uint32_t f;
    for (f = need; f < USB_KBW_N; f++) if ((USB_KBW_N - f) % 16u == 16u - 5u * (uint32_t)j) return f;
    return 0u;
}

/* the end state: the drain finished, two fields presented, both ports read */
static void settle(void)
{
    finish_drain();
    e_field(); e_field();
}
static void ports(const char *where, uint8_t want0, uint8_t want1)
{
    uint8_t v0 = view(0u), v1 = view(1u);
    CHK(v0 == want0 && v1 == want1, "%s: port 0 0x%02x (want 0x%02x), port 1 0x%02x (want 0x%02x)", where, v0, want0, v1, want1);
}
static void e_healthy(void)
{
    const am_input_bridge_t *b = kbd_input_bridge();
    CHK(b->bad_frame == 0u && b->bad_sync == 0u && b->seq_gaps == 0u, "bridge bad_frame %u bad_sync %u seq_gaps %u", b->bad_frame, b->bad_sync, b->seq_gaps);
    CHK(kbd_input_port()->refused == 0u, "the port refused %u events", kbd_input_port()->refused);
    CHK(PT(PD_DROP) == 0u && PT(PT_DROP) == 0u && PT(PD_LOST) == 0u, "pd_drop %u pt_drop %u pd_lost %u", PT(PD_DROP), PT(PT_DROP), PT(PD_LOST));
    CHK(fu_violations()[0] == '\0', "violations:\n%s", fu_violations());
}

/* the pads' reports (R0576's GPD: byte 0 the hat, 8 centred; byte 1 the buttons) and the words they make */
static const uint8_t R_D0[] = { 0x00, 0x01 };    /* north + button 1: forward + fire = 0x11 */
static const uint8_t R_D1[] = { 0x06, 0x02 };    /* west + button 2: left + button 2 = 0x24 */
static const uint8_t R_D2[] = { 0x03, 0x00 };    /* south-east: back + right = 0x0A */
static const uint8_t R_E[]  = { 0x02, 0x00 };    /* east: right = 0x08 (row 25's "follows D1" word, the menu's withheld word) */
static const uint8_t R_NN[] = { 0x08, 0x00 };    /* centred, no button */
#define W0 0x11u
#define W1 0x24u
#define W2 0x0Au
static void lives(uint8_t a, uint8_t b, uint8_t c) { live_w[0] = a; live_w[1] = b; live_w[2] = c; }

static void e_init_scn(void)
{
    nsnap = 0; snap_which = -1; snap_hit = 0; e_field_watch = NULL; lives(W0, W1, W2);
}

/* ================================================================== the rows ================================================================== */
/* rows 2 and 3: the first pad on port 1; the second on port 0 AT ONCE */
static void e_row2_3(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); want_pads = 1; want_ndev = 1;
    {
        step_t s1[] = { REPB(20, 0, 1, R_D0) };
        run(&sc, s1, NSTEP(s1)); settle(); e_healthy();
        ports("row 2: the first pad is player 1 on port 1", 0u, W0);
    }
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    run(&sc, st, NSTEP(st)); settle(); e_healthy();
    ports("row 3: the second pad is player 2 on port 0", W1, W0);
}

/* rows 5 and 6: player 1 leaves; CASE X [0x0A, SW1 = W(D1)] with two pads, CASE Y [SW2 = W(D2), SW1 = W(D1)] with three: the prefix after the first frame */
static void e_row5_6(int three)
{
    fu_scenario_t sc;
    step_t st2[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), UNPLUG(200, 0) };
    step_t st3[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), REPB(60, 2, 1, R_D2), UNPLUG(200, 0) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); if (three) pad(&sc, 2, 2700, 3u); want_pads = three ? 3 : 2; want_ndev = want_pads;
    arm(TPW_UNMOUNT, PAD, free_for(1, 10u));
    snap_arm(TPW_UNMOUNT, PAD);
    if (three) run(&sc, st3, NSTEP(st3)); else run(&sc, st2, NSTEP(st2));
    lives(0u, W1, three ? W2 : 0u);                                      /* D0 left: its departed word may stay on port 1 for a field; it is no device's now */
    if (three) prefixes("row 6, CASE Y", 2u, 1, W2, W0, W2, W1);
    else prefixes("row 5, CASE X", 2u, 1, 0u, W0, 0u, W1);
    settle(); e_healthy();
    if (three) ports("row 6 at the end: D1 player 1, D2 player 2", W2, W1); else ports("row 5 at the end: D1 player 1, port 0 neutral", 0u, W1);
}
static void e_row5(void) { e_row5_6(0); }
static void e_row6(void) { e_row5_6(1); }

/* rows 7 and 8: player 2 leaves: 0x0A (two pads) or SW2 = W(D2) (three pads), one frame */
static void e_row7_8(int three)
{
    fu_scenario_t sc;
    step_t st2[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), UNPLUG(200, 1) };
    step_t st3[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), REPB(60, 2, 1, R_D2), UNPLUG(200, 1) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); if (three) pad(&sc, 2, 2700, 3u); want_pads = three ? 3 : 2; want_ndev = want_pads;
    snap_arm(TPW_UNMOUNT, PAD);
    if (three) run(&sc, st3, NSTEP(st3)); else run(&sc, st2, NSTEP(st2));
    lives(W0, 0u, three ? W2 : 0u);
    prefixes(three ? "row 8" : "row 7", 1u, 1, three ? W2 : 0u, W0, three ? W2 : 0u, W0);
    settle(); e_healthy();
    ports(three ? "row 8 at the end: D2 player 2 at once" : "row 7 at the end: port 0 released", three ? W2 : 0u, W0);
}
static void e_row7(void) { e_row7_8(0); }
static void e_row8(void) { e_row7_8(1); }

/* rows 9 and 10: the mouse mounts [0x01, 0x0A, SW1 = ALL] (cuts after frames 1 and 2) and unmounts [0x00, SW1 = W(D0), 0x0B, SW2 = W(D1)] (cuts after 1, 2, 3) */
static void e_row9(int j)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), WAIT(mouse_up) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2;
    arm(TPW_MOUNT, MOUSE, free_for(j, 15u));
    snap_arm(TPW_MOUNT, MOUSE);
    run(&sc, st, NSTEP(st));
    /* after the 0x01 (and after the 0x0A): p2 released, neutral on port 0, then the mouse's (idle); port 1 = W(D0) alone, D1's word on no port */
    prefixes(j == 1 ? "row 9, after the 0x01" : "row 9, after the 0x0A", 3u, j, 0u, W0, 0u, W0 | W1);
    settle(); e_healthy();
    ports("row 9 at the end: both pads summed on port 1, the mouse on port 0", 0u, W0 | W1);
}
static void e_row9a(void) { e_row9(1); }
static void e_row9b(void) { e_row9(2); }
static int row10_j;
static void arm10(int which, uint32_t ws, uint32_t pi)
{
    (void)pi;
    if (which == TPW_MOUNT && S.s[ws].p[pi].pk == 1u) { arm(TPW_UNMOUNT, MOUSE, free_for(row10_j, 20u)); snap_arm(TPW_UNMOUNT, MOUSE); }
}
static void e_row10(int j)
{
    fu_scenario_t sc;
    static const uint8_t want0[4] = { 0u, 0u, 0u, W1 }, want1[4] = { W0 | W1, W0, W0, W0 };
    step_t st[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), WAIT(mouse_up), UNPLUG(200, 2), WAIT(mouse_gone) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2;
    row10_j = j; at_exit_fn = arm10;
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    /* after 0x00: the mouse gone, port 1 = ALL still; after SW1: port 1 = W(D0), D1 on no port; after 0x0B: OWNED with sw2 0, neutral; then SW2 = W(D1) */
    prefixes(j == 1 ? "row 10, after the 0x00" : j == 2 ? "row 10, after SW1" : "row 10, after the 0x0B", 4u, j, want0[j - 1], want1[j - 1], W1, W0);
    settle(); e_healthy();
    ports("row 10 at the end: D1 player 2 on port 0 at once", W1, W0);
}
static void e_row10a(void) { e_row10(1); }
static void e_row10b(void) { e_row10(2); }
static void e_row10c(void) { e_row10(3); }

/* row 22: the deferred 0x0A of the last pad's unmount, delivered by the flush: JOY0DAT, PA6 and POT Y neutral after it */
static void e_row22(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), DRAIN(150, 0), UNPLUG(200, 0), UNPLUG(500, 1), WAIT(pads0), DRAIN(300, 1) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    arm(TPW_UNMOUNT, PAD, 7u);
    run(&sc, st, NSTEP(st));
    settle(); e_healthy();
    CHK(PX(PX_FLUSH) == 1u && P2.p2_on == 0u, "row 22: the flush delivered the 0x0A (flush %u, p2_on %u)", PX(PX_FLUSH), P2.p2_on);
    ports("row 22 after the flush: both ports neutral", 0u, 0u);
    CHK(g_pm.p2 == AM_PTR_P2_NONE, "row 22: the model's p2 %u (NONE after the release field)", g_pm.p2);
}

/* row 22b: [0x03, 0x0A] at the new first pad's mount: after the 0x03 port 0 still the departed player 2's word; after the 0x0A neutral */
static void arm22b(int which, uint32_t ws, uint32_t pi)
{
    watch22(which, ws, pi);
    if (which == TPW_UNMOUNT && am_hid_mount_count(&P2.pmnt) == 0u) { arm(TPW_MOUNT, PAD, free_for(1, 10u)); snap_arm(TPW_MOUNT, PAD); }
}
static void e_row22b(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), DRAIN(150, 0), UNPLUG(200, 0), UNPLUG(500, 1), WAIT(pads0), WAIT(pads1), DRAIN(300, 1) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); pad(&sc, 2, 5200, 3u); want_pads = 2; want_ndev = 2; sc.run_ms = 9000;
    seen22 = 0; at_exit_fn = arm22b;
    arm(TPW_UNMOUNT, PAD, 7u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    lives(0u, 0u, 0u);                                                   /* both first pads left; the new pad has no word yet */
    prefixes("row 22b, after the 0x03", 2u, 1, W1, 0u, 0u, 0u);
    settle(); e_healthy();
    ports("row 22b at the end", 0u, 0u);
}

/* row 23 (G2-1, M26): player 2 held across three stat periods with no mouse: the registers unchanged at every field */
static int r23_fields, r23_bad, r23_on;
static void watch23(void)
{
    if (!r23_on) return;
    r23_fields++;
    if (view(0u) != W1 || view(1u) != 0u) r23_bad++;
}
static void start23(void) { r23_on = 1; }
static void stop23(void) { r23_on = 0; }
static void e_row23(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 1, 1, R_D1), FN(200, start23), FN(3400, stop23) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2; sc.run_ms = 7500;
    r23_fields = 0; r23_bad = 0; r23_on = 0; e_field_watch = watch23;
    run(&sc, st, NSTEP(st));
    e_field_watch = NULL;
    settle(); e_healthy();
    CHK(r23_fields >= 150 && r23_bad == 0, "row 23: %d of %d fields over 3.2 s (three stat periods: 1 s each) read port 0 != 0x%02x or port 1 != 0", r23_bad, r23_fields, W1);
    CHK(PT(PT_STAT) == 0u, "row 23: no stat frame with no mouse (%u)", PT(PT_STAT));
}

/* row 25a: the mouse's mount at 7 free [0x01] (the rest owed, p2_on UNKNOWN); its unmount [0x00, 0x0B, SW2 = W(D1)]: the prefixes; then D1's next report on port 0 (it FOLLOWS D1) */
static int r25_j;
static void arm25(int which, uint32_t ws, uint32_t pi)
{
    watch_unknown(which, ws, pi);
    if (which == TPW_MOUNT && S.s[ws].p[pi].pk == 1u) { arm(TPW_UNMOUNT, MOUSE, free_for(r25_j, 15u)); snap_arm(TPW_UNMOUNT, MOUSE); }
}
static void e_row25(int j)
{
    fu_scenario_t sc;
    static const uint8_t want0[2] = { 0u, 0u };
    step_t st[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), DRAIN(150, 0), WAIT(mouse_up), UNPLUG(100, 2), WAIT(mouse_gone), DRAIN(300, 1), REPB(200, 1, 1, R_E) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); add(&sc, DK_MOUSE, 4, 4000); want_pads = 2; want_ndev = 2;
    seen_unknown = 0; r25_j = j; at_exit_fn = arm25;
    arm(TPW_MOUNT, MOUSE, 7u);
    run(&sc, st, NSTEP(st));
    at_exit_fn = NULL;
    CHK(seen_unknown == 1, "row 25a: the mouse's mount left p2_on UNKNOWN (seen %d)", seen_unknown);
    /* the unmount's group: after the 0x00 port 0 idle and port 1 = W(D0); after the 0x0B OWNED with sw2 0: neutral; then W(D1) on port 0 */
    prefixes(j == 1 ? "row 25a, after the 0x00" : "row 25a, after the 0x0B", 3u, j, want0[j - 1], W0, W1, W0);
    settle(); e_healthy();
    ports("row 25a at the end: port 0 FOLLOWS D1 (its next report)", 0x08u, W0);
    CHK(g_pm.p2 == AM_PTR_P2_OWNED, "row 25a: player 2 owns port 0 (p2 %u; M47 leaves it NONE)", g_pm.p2);
}
static void e_row25a(void) { e_row25(1); }
static void e_row25b(void) { e_row25(2); }

/* AT-4's menu: F12 (a HOST frame on the wire) opens it: both ports released; player 2's change while open is withheld; the close replays both words (TP-6.5) */
static void put_frame(uint8_t type, uint8_t arg)
{
    usb_cells_t *c = fk_cells();
    uint8_t f[AM_PKT_LEN];
    uint32_t wr = KB(KB_WR), i;
    am_pkt_encode(f, S.kb.pk.seq, type, arg);
    S.kb.pk.seq = (uint8_t)(S.kb.pk.seq + 1u);
    for (i = 0u; i < AM_PKT_LEN; i++) c->kbw.data[(wr + i) & (USB_KBW_N - 1u)] = f[i];
    KB(KB_WR) = wr + AM_PKT_LEN;
    __atomic_store_n(&c->kbw.wr, wr + AM_PKT_LEN, __ATOMIC_RELEASE);
    fillers++;                                                           /* IP1's own term for frames this test writes */
}
static uint8_t m_open0, m_open1, m_held0, m_held1;
static void f12(void) { put_frame(AM_PKT_HOST, AM_PKT_HOST_MENU); }
static void read_open(void) { finish_drain(); e_field(); e_field(); m_open0 = view(0u); m_open1 = view(1u); }
static void read_held(void) { finish_drain(); e_field(); e_field(); m_held0 = view(0u); m_held1 = view(1u); }
static void e_menu(void)
{
    fu_scenario_t sc;
    step_t st[] = { REPB(20, 0, 1, R_D0), REPB(40, 1, 1, R_D1), FN(200, f12), FN(300, read_open), REPB(320, 1, 1, R_E), FN(500, read_held), FN(520, f12) };
    e_init_scn();
    base(&sc); pad(&sc, 3, 300, 1u); pad(&sc, 1, 1500, 2u); want_pads = 2; want_ndev = 2;
    run(&sc, st, NSTEP(st)); settle(); e_healthy();
    CHK(m_open0 == 0u && m_open1 == 0u, "the menu open: port 0 0x%02x port 1 0x%02x (want both released: SW 0 and SW 0x40 pushed at the open)", m_open0, m_open1);
    CHK(m_held0 == 0u && m_held1 == 0u, "player 2's change while the menu is open is withheld: port 0 0x%02x port 1 0x%02x", m_held0, m_held1);
    CHK(kbd_input_disk_menu()->sw2_wire == 0x08u, "the menu remembered player 2's word (sw2_wire 0x%02x)", kbd_input_disk_menu()->sw2_wire);
    ports("the menu closed: both words replayed (player 2's newest)", 0x08u, W0);
}

typedef struct { const char *name; void (*fn)(void); } e_scn_t;
static const e_scn_t E_SCN[] = {
    { "row2_3", e_row2_3 }, { "row5", e_row5 }, { "row6", e_row6 }, { "row7", e_row7 }, { "row8", e_row8 }, { "row9_j1", e_row9a }, { "row9_j2", e_row9b },
    { "row10_j1", e_row10a }, { "row10_j2", e_row10b }, { "row10_j3", e_row10c }, { "row22", e_row22 }, { "row22b", e_row22b }, { "row23", e_row23 },
    { "row25a_j1", e_row25a }, { "row25a_j2", e_row25b }, { "menu", e_menu },
    { NULL, NULL } };

int main(int argc, char **argv)
{
    int i, fails = 0, total = 0;
    const char *only = argc > 1 ? argv[1] : NULL;
    core0_alt_start = e_start; core0_alt_drain = e_drain; core0_alt_prefill = e_prefill; core0_alt_enter = e_enter; core0_alt_exit = e_exit;
    for (i = 0; E_SCN[i].name != NULL; i++) {
        if (only != NULL && strcmp(only, E_SCN[i].name) != 0) continue;
        g_name = E_SCN[i].name; g_scn_bad = 0; per_step = NULL; ready_ms = 0u; want_pads = 0; want_ndev = 0; at_exit_fn = NULL; arm_which = -1;
        total++;
        E_SCN[i].fn();
        if (getenv("TP_TX") != NULL) { static char fb[65536]; printf("---- %s ----\n%s\n---- frames: %s\n", E_SCN[i].name, tx, frames(fb, sizeof fb)); }
        printf("%s %s (%d calls into a group recorded, %u fields)\n", g_scn_bad == 0 ? "[PASS]" : "[FAIL]", E_SCN[i].name, nsnap, e_fields);
        if (g_scn_bad != 0) fails++;
    }
    printf("T-E2E: %d of %d scenarios passed, %d of %d checks held\n", total - fails, total, g_checks - g_bad, g_checks);
    return fails == 0 && total > 0 ? 0 : 1;
}
