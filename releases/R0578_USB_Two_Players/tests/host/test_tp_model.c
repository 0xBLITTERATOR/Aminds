/*
 * test_tp_model.c - R0578 Gate 3 (ADR-0034 Amendment A3, ADR-0068 Amendment A3, ADR-0086 Amendment A7, ADR-0069 Amendment A2, RATIFIED by Francesco 2026-12-03, "a: ratifico
 * (Recommended)"; releases/R0578_USB_Two_Players/specs/usb_two_players.txt revision 4, section 10): the machine-side consumers of the second player, built ONLY against this release's
 * host variants (TP-3.7: aminds_tp_machine and aminds_tp_hal, compiled with AM_CORES_USB_PAD2) and a REAL chipset (am_machine_init, R0471's test_pointing_model.c technique).
 *   test_tp_model model      T-MODEL     both ports owned in every combination, each direction and button of each player read back through am_chipset_custom_read(JOY0DAT/JOY1DAT)
 *                                        decoded by the AHRM's Table 8-3, CIA-A PRA bits 6/7 and the pot pins (POTGOR); the release field; the mouse's attach EDGE (TP-5.4) in every
 *                                        order; the closures OR (TP-5.6); every ARG of both types; G2-1, G2-6, G2-7 and R2-1's sentences as written in section 10
 *   test_tp_model wirebits   T-WIREBITS  the bridge (macro on): frames in, events out for the new ARGs; a SEQ gap emits BTN 0, SW 0, SW 0x40 in that order
 *   test_tp_model port       T-PORT      dev_pending[3], the class function, the recovery's order, a refusal during the recovery re-arms it, G2-8, G2-6 (iii), row 25b's model side
 *   test_tp_model menu       T-MENU      sw2_wire and the leak family G2-6 (ii)
 *   test_tp_model rec        T-REC       a run recorded through the port's record sink with player-2 events, replayed through the TP library: same final hash, same text; the validator
 *   test_tp_model hashdiff   T-HASH (b)  with a second player, two runs differing only in player 2's state hash differently (part (a), the equality with the default library, is test_tp_hash.c)
 * Expected values are written from the specification's clauses (cited at each check), never read back from the implementation.
 */
#include "aminds/am_machine.h"
#include "aminds/am_chipset.h"
#include "aminds/am_pointing_model.h"
#include "aminds/am_input_port.h"
#include "aminds/am_input_bridge.h"
#include "aminds/am_input_record.h"
#include "aminds/am_packet.h"
#include "am_disk_menu.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdarg.h>

#ifndef AM_CORES_USB_PAD2
#error "test_tp_model is built against the TP variants (AM_CORES_USB_PAD2)"
#endif

static int g_checks, g_bad;
static const char *g_grp = "";
static void chk(int ok, const char *fmt, ...)
{
    va_list ap;
    g_checks++;
    if (ok) return;
    g_bad++;
    printf("  [FAIL] %s: ", g_grp);
    va_start(ap, fmt); vprintf(fmt, ap); va_end(ap);
    printf("\n");
}
#define CHK(c, ...) chk((c) ? 1 : 0, __VA_ARGS__)

static am_machine_t        g_m;
static am_pointing_model_t g_p;

static am_chipset_t *fresh(void)
{
    memset(&g_m, 0, sizeof g_m);
    (void)am_machine_init(&g_m);
    am_pointing_model_init(&g_p);
    am_pointing_bind(&g_p, &g_m.chipset, AM_PTR_PORT, AM_SW_PORT);
    return &g_m.chipset;
}
static void post(am_pointing_ev_kind_t k, uint8_t a) { am_pointing_event_t e; e.kind = k; e.arg = a; (void)am_pointing_post(&g_p, e); }
static void SW(uint8_t a) { post(AM_PTR_EV_SW, a); }
static void DEV(uint8_t a) { post(AM_PTR_EV_DEV_STATUS, a); }
static void field(void) { am_pointing_model_field(&g_p); }

/* the guest's reading: JOYxDAT by the AHRM's Table 8-3 (right = bit 1, left = bit 9, back = bit 1 XOR bit 0, forward = bit 9 XOR bit 8), in the wire's bit order
 * (bit 0 forward, 1 back, 2 left, 3 right); the fire button on CIA-A PRA bit 6 + port (0 = pressed); button 2 on the port's pot pin Y (POTGOR's DATLY/DATRY: 0 = pressed) */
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
    CHK(pin == (((v >> (10u + 4u * port)) & 1u) == 0u), "port %u: the pot pin and POTGOR's DAT%cY disagree (pot_pin 0x%x POTGOR 0x%04x)", port, port ? 'R' : 'L', g_m.chipset.pot_pin, v);
    return pin;
}
/* the whole guest view of one port as a six-bit switch word (directions, fire bit 4, button 2 bit 5) */
static uint8_t view(unsigned port) { return (uint8_t)(dirs(port) | (fire(port) ? 0x10u : 0u) | (btn2(port) ? 0x20u : 0u)); }

/* ================================================================== T-MODEL ================================================================== */
static void model_combos(void)
{
    /* TP-1.3, TP-5.5, TP-5.6: port 0 owned by the mouse, by player 2 or by nothing; port 1 by player 1 or by nothing; each bit of each player alone, and both players at once with
     * different words, read through the guest's registers */
    static const char *o0n[3] = { "mouse", "player 2", "none" }, *o1n[2] = { "player 1", "none" };
    int o0, o1, b;
    for (o0 = 0; o0 < 3; o0++) for (o1 = 0; o1 < 2; o1++) for (b = 0; b < 7; b++) {
        uint8_t w1 = b < 6 ? (uint8_t)(1u << b) : 0x15u, w2 = b < 6 ? (uint8_t)(1u << ((b + 3) % 6)) : 0x2Au, e0, e1;
        fresh();
        if (o0 == 0) DEV(0x01u);
        if (o0 == 1) DEV(0x0Bu);
        if (o1 == 0) DEV(0x03u);
        if (o1 == 0) SW(w1);
        if (o0 == 1) SW((uint8_t)(0x40u | w2));
        if (o0 == 0) post(AM_PTR_EV_BTN, 0x00u);
        field(); field();
        e1 = o1 == 0 ? w1 : 0u;
        e0 = o0 == 1 ? w2 : 0u;
        CHK(view(1u) == e1, "port 1 owned by %s, port 0 by %s, bit %d: port 1 reads 0x%02x, want 0x%02x", o1n[o1], o0n[o0], b, view(1u), e1);
        CHK(view(0u) == e0, "port 0 owned by %s, port 1 by %s, bit %d: port 0 reads 0x%02x, want 0x%02x", o0n[o0], o1n[o1], b, view(0u), e0);
        CHK(g_p.sw == (o1 == 0 ? w1 : 0u) && g_p.sw2 == (o0 == 1 ? w2 : 0u), "the words: sw 0x%02x sw2 0x%02x", g_p.sw, g_p.sw2);
        CHK(g_p.p2 == (o0 == 1 ? AM_PTR_P2_OWNED : AM_PTR_P2_NONE), "the owner %u", g_p.p2);
    }
}

static void model_release(void)
{
    /* TP-5.7: P2_RELEASE presents the all-open word on port 0 ONCE, then the pointing device's (idle) presentation; the held direction is not kept by the idle re-presentation */
    static const uint8_t held[] = { 0x01u, 0x02u, 0x04u, 0x08u, 0x05u, 0x0Au, 0x1Fu, 0x3Fu };
    unsigned i;
    for (i = 0u; i < sizeof held; i++) {
        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | held[i])); field(); field();
        CHK(view(0u) == held[i], "held 0x%02x: port 0 reads 0x%02x before the release", held[i], view(0u));
        DEV(0x0Au);
        CHK(g_p.p2 == AM_PTR_P2_RELEASE && g_p.sw2 == 0u, "0x0A: p2 %u (want RELEASE) sw2 %u", g_p.p2, g_p.sw2);
        field();
        CHK(view(0u) == 0u && g_p.p2 == AM_PTR_P2_NONE, "held 0x%02x: after the release field port 0 reads 0x%02x (want neutral), p2 %u (want NONE)", held[i], view(0u), g_p.p2);
        field(); field();
        CHK(view(0u) == 0u, "held 0x%02x: two later idle fields read 0x%02x (want neutral: the idle re-presentation starts from the released phase)", held[i], view(0u));
        /* the same through the mouse's attach EDGE (TP-5.4): ptr_present 0, p2 OWNED */
        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | held[i])); field();
        DEV(0x01u);
        CHK(g_p.p2 == AM_PTR_P2_RELEASE && g_p.sw2 == 0u && g_p.ptr_present, "the mouse's attach edge while OWNED: p2 %u sw2 %u present %d", g_p.p2, g_p.sw2, (int)g_p.ptr_present);
        field();
        CHK(view(0u) == 0u && g_p.p2 == AM_PTR_P2_NONE, "held 0x%02x, the mouse arrives: port 0 reads 0x%02x after the release field (want neutral, M15)", held[i], view(0u));
    }
}

static void model_edge_orders(void)
{
    /* TP-5.4 in every order, keyed on the EDGE */
    fresh(); DEV(0x0Bu); DEV(0x01u);                                     /* attach after 0x0B: the edge releases */
    CHK(g_p.p2 == AM_PTR_P2_RELEASE, "0x0B then the mouse's first 0x01: p2 %u (want RELEASE)", g_p.p2);
    fresh(); DEV(0x01u); DEV(0x0Bu);                                     /* attach before 0x0B: the 0x0B is not filtered (core 3 never sends it with a mouse: TP-5.4's last sentence) */
    CHK(g_p.p2 == AM_PTR_P2_OWNED && g_p.ptr_present, "the mouse's 0x01 then 0x0B: p2 %u (want OWNED, not filtered)", g_p.p2);
    DEV(0x01u);                                                          /* a REPEAT (ptr_present already 1): nothing (M27) */
    CHK(g_p.p2 == AM_PTR_P2_OWNED, "a 0x01 REPEAT while OWNED: p2 %u (want OWNED: the rule is keyed on the edge, M27)", g_p.p2);
    fresh(); DEV(0x0Bu); DEV(0x0Au); DEV(0x01u);                         /* attach after 0x0A: p2 RELEASE, the edge changes nothing more */
    CHK(g_p.p2 == AM_PTR_P2_RELEASE, "0x0B, 0x0A, then 0x01: p2 %u (want RELEASE)", g_p.p2);
    field();
    CHK(g_p.p2 == AM_PTR_P2_NONE && view(0u) == 0u, "and the release field: p2 %u port 0 0x%02x", g_p.p2, view(0u));
    fresh(); DEV(0x01u); DEV(0x00u); DEV(0x0Bu); SW(0x48u); field(); DEV(0x01u);   /* the mouse left and came back: a NEW edge releases */
    CHK(g_p.p2 == AM_PTR_P2_RELEASE, "0x01, 0x00, 0x0B, then 0x01 again (an edge): p2 %u (want RELEASE)", g_p.p2);
    /* R2-1: "p2 OWNED, the mouse's edge releases, then a 0x0B re-owns the port with sw2 = 0, then SW2 w: JOY0DAT follows w" */
    fresh(); DEV(0x0Bu); SW(0x44u); field(); DEV(0x01u); field();
    CHK(g_p.p2 == AM_PTR_P2_NONE && view(0u) == 0u, "R2-1: the edge released (p2 %u, port 0 0x%02x)", g_p.p2, view(0u));
    DEV(0x0Bu);
    CHK(g_p.p2 == AM_PTR_P2_OWNED && g_p.sw2 == 0u, "R2-1: 0x0B re-owns with sw2 = 0 (p2 %u sw2 %u)", g_p.p2, g_p.sw2);
    field();
    CHK(view(0u) == 0u, "R2-1: owned with sw2 0: port 0 neutral (0x%02x)", view(0u));
    SW(0x49u); field();
    CHK(view(0u) == 0x09u, "R2-1: SW2 0x09: JOY0DAT follows (0x%02x)", view(0u));
}

static void model_idempotent(void)
{
    /* G2-1: "SW2 w; 0x0B; JOY0DAT, PA6 and POT Y unchanged over two fields"; "SW2 w; 0x01 repeat: unchanged" (M41, M27) */
    uint16_t j0;
    uint8_t v0;
    fresh(); DEV(0x0Bu); SW(0x40u | 0x39u); field(); field();
    j0 = joydat(0u); v0 = view(0u);
    DEV(0x0Bu);
    CHK(g_p.p2 == AM_PTR_P2_OWNED && g_p.sw2 == 0x39u, "a 0x0B while OWNED: p2 %u sw2 0x%02x (want OWNED, 0x39 kept: M41)", g_p.p2, g_p.sw2);
    field(); CHK(joydat(0u) == j0 && view(0u) == v0, "G2-1: SW2 w; 0x0B: field 1 JOY0DAT 0x%04x (was 0x%04x) view 0x%02x (was 0x%02x)", joydat(0u), j0, view(0u), v0);
    field(); CHK(joydat(0u) == j0 && view(0u) == v0, "G2-1: SW2 w; 0x0B: field 2 JOY0DAT 0x%04x (was 0x%04x)", joydat(0u), j0);
    fresh(); DEV(0x01u); DEV(0x0Bu); SW(0x40u | 0x36u); field(); field();
    j0 = joydat(0u); v0 = view(0u);
    DEV(0x01u);
    field(); CHK(joydat(0u) == j0 && view(0u) == v0, "G2-1: SW2 w; 0x01 repeat: field 1 JOY0DAT 0x%04x (was 0x%04x)", joydat(0u), j0);
    field(); CHK(joydat(0u) == j0 && view(0u) == v0 && g_p.p2 == AM_PTR_P2_OWNED, "G2-1: SW2 w; 0x01 repeat: field 2 (p2 %u)", g_p.p2);
}

static void model_closures(void)
{
    /* TP-5.6: the mouse's buttons and player 2's on the same pins are OR-ed (stated, not accidental) */
    fresh(); DEV(0x01u); DEV(0x0Bu);                                      /* the order that leaves both (no edge after the 0x0B) */
    post(AM_PTR_EV_BTN, 0x01u); SW(0x40u); field();
    CHK(fire(0u), "OR: the mouse's left button alone pulls PA6 low");
    post(AM_PTR_EV_BTN, 0x00u); SW(0x50u); field();
    CHK(fire(0u), "OR: player 2's fire alone pulls PA6 low");
    post(AM_PTR_EV_BTN, 0x01u); field();
    CHK(fire(0u), "OR: both pull PA6 low");
    post(AM_PTR_EV_BTN, 0x00u); SW(0x40u); field();
    CHK(!fire(0u) && !fire(1u), "OR: neither: PA6 high (and PA7 never touched)");
    post(AM_PTR_EV_BTN, 0x02u); field();
    CHK(btn2(0u), "OR: the mouse's right button alone pulls port 0's pin 9 low");
    post(AM_PTR_EV_BTN, 0x00u); SW(0x60u); field();
    CHK(btn2(0u) && !btn2(1u), "OR: player 2's button 2 alone pulls port 0's pin 9 low, not port 1's (M18)");
    post(AM_PTR_EV_BTN, 0x02u); field();
    CHK(btn2(0u), "OR: both");
    post(AM_PTR_EV_BTN, 0x00u); SW(0x40u); field();
    CHK(!btn2(0u) && !btn2(1u), "OR: neither");
    /* player 2's closures need OWNED: a stale sw2 with p2 NONE closes nothing */
    fresh(); SW(0x70u); field();
    CHK(g_p.sw2 == 0x30u && !fire(0u) && !btn2(0u) && view(0u) == 0u, "a player-2 word with no 0x0B: stored (sw2 0x%02x), presented nowhere", g_p.sw2);
}

/* the specification's rules for one event, as an oracle over the model's state (TP-5.2 - TP-5.4; R0471's A1 for the old classes) */
typedef struct { uint8_t sw, sw2, p2, btn; int ptr_present, sw_present; } st_t;
static st_t snap(void) { st_t s; s.sw = g_p.sw; s.sw2 = g_p.sw2; s.p2 = g_p.p2; s.btn = g_p.btn; s.ptr_present = g_p.ptr_present; s.sw_present = g_p.sw_present; return s; }
static st_t rule(st_t s, am_pointing_ev_kind_t k, uint8_t a)
{
    if (k == AM_PTR_EV_SW) {
        if (a & 0x40u) s.sw2 = (uint8_t)(a & 0x3Fu); else s.sw = (uint8_t)(a & 0x3Fu);
    } else if (k == AM_PTR_EV_DEV_STATUS) {
        int att = (a & 1u) != 0u;
        if ((a & 2u) != 0u && (a & 8u) != 0u) {                           /* class 2 */
            if (att) { if (s.p2 != AM_PTR_P2_OWNED) { s.p2 = AM_PTR_P2_OWNED; s.sw2 = 0u; } }
            else { if (s.p2 == AM_PTR_P2_OWNED) s.p2 = AM_PTR_P2_RELEASE; s.sw2 = 0u; }
        } else if ((a & 2u) != 0u) {                                     /* class 1: R0471 (a detach releases the word) */
            s.sw_present = att;
            if (!att) s.sw = 0u;
        } else {                                                         /* class 0, bit 3 ignored */
            if (att && !s.ptr_present && s.p2 == AM_PTR_P2_OWNED) { s.p2 = AM_PTR_P2_RELEASE; s.sw2 = 0u; }
            s.ptr_present = att;
            if (!att) s.btn = 0u;
        }
    }
    return s;
}
static void model_every_arg(void)
{
    /* every ARG of both types from three starting states; reserved bits ignored; DEV_STATUS 0x08/0x09 (bit 3, bit 1 clear) is the pointing class (G2-6 (iii)'s model side) */
    unsigned a, st;
    for (st = 0u; st < 4u; st++) for (a = 0u; a < 256u; a++) {
        int k;
        for (k = 0; k < 2; k++) {
            st_t want, got;
            fresh();
            if (st >= 1u) { DEV(0x03u); SW(0x2Du); }
            if (st >= 2u) { DEV(0x0Bu); SW(0x40u | 0x13u); }
            if (st == 3u) { DEV(0x01u); post(AM_PTR_EV_BTN, 0x05u); }      /* st 3: the edge released p2 */
            want = rule(snap(), k == 0 ? AM_PTR_EV_SW : AM_PTR_EV_DEV_STATUS, (uint8_t)a);
            post(k == 0 ? AM_PTR_EV_SW : AM_PTR_EV_DEV_STATUS, (uint8_t)a);
            got = snap();
            CHK(memcmp(&want, &got, sizeof want) == 0, "state %u, %s 0x%02x: sw %02x/%02x sw2 %02x/%02x p2 %u/%u btn %u/%u ptr %d/%d swp %d/%d (got/want)", st,
                k == 0 ? "SW" : "DEV", a, got.sw, want.sw, got.sw2, want.sw2, got.p2, want.p2, got.btn, want.btn, got.ptr_present, want.ptr_present, got.sw_present, want.sw_present);
        }
    }
}

static void model_leaks(void)
{
    /* G2-6, each asserted on BOTH words and both presence flags (M30, M31, M32) */
    fresh(); DEV(0x01u); DEV(0x03u); SW(0x25u); post(AM_PTR_EV_BTN, 0x03u); post(AM_PTR_EV_DX, 7u); DEV(0x0Bu); SW(0x40u | 0x1Au);
    DEV(0x0Au);
    CHK(g_p.sw == 0x25u && g_p.sw_present && g_p.ptr_present && g_p.btn == 0x03u && g_p.pend[0] == 7, "0x0A leaves sw 0x%02x (0x25) sw_present %d ptr_present %d btn %u pend %d (M30)",
        g_p.sw, (int)g_p.sw_present, (int)g_p.ptr_present, g_p.btn, g_p.pend[0]);
    fresh(); DEV(0x0Bu);
    CHK(!g_p.sw_present && !g_p.ptr_present, "0x0B sets neither presence flag (sw_present %d: M31)", (int)g_p.sw_present);
    fresh(); DEV(0x0Bu); SW(0x40u | 0x11u); DEV(0x03u); SW(0x02u); DEV(0x02u);
    CHK(g_p.sw2 == 0x11u && g_p.p2 == AM_PTR_P2_OWNED && g_p.sw == 0u && !g_p.sw_present, "0x02 changes neither sw2 (0x%02x) nor p2 (%u) (M32)", g_p.sw2, g_p.p2);
    fresh(); SW(0x2Au); SW(0x40u | 0x15u);
    CHK(g_p.sw == 0x2Au && g_p.sw2 == 0x15u, "a bit-6 SW leaves sw (0x%02x)", g_p.sw);
    SW(0x01u);
    CHK(g_p.sw2 == 0x15u && g_p.sw == 0x01u, "a bit-6-clear SW leaves sw2 (0x%02x)", g_p.sw2);
}

static uint8_t xcount(unsigned port) { return g_m.chipset.joy_cnt[port * 2u]; }
static void model_motion(void)
{
    /* G2-7 (TP-5.5, M39, M40). The reference: from the same owned state, the release field alone, then a DX field: the counter reached is the neutral phase + n */
    static const uint8_t held[] = { 0x08u, 0x02u, 0x0Au, 0x0Fu };
    unsigned i;
    for (i = 0u; i < sizeof held; i++) {
        uint8_t ref, got, before;
        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | held[i])); field(); field();
        DEV(0x0Au); field();
        ref = (uint8_t)(xcount(0u) + 5u);
        /* "attach and DX in one drain, read JOY0DAT": the edge's release and a DX of 5 before one field */
        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | held[i])); field(); field();
        DEV(0x01u); post(AM_PTR_EV_DX, 5u); field();
        got = xcount(0u);
        CHK(got == ref, "held 0x%02x, attach + DX 5 in one drain: JOY0 X count %u, want %u (the neutral phase + 5: no spurious count; M39)", held[i], got, ref);
        /* "DX while OWNED then release: held, then stepped from the neutral phase" */
        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | held[i])); field(); field();
        before = xcount(0u);
        post(AM_PTR_EV_DX, 7u); post(AM_PTR_EV_DY, 3u); field(); field();
        CHK(xcount(0u) == before && g_p.pend[0] == 7 && g_p.pend[1] == 3, "held 0x%02x: DX while OWNED: count %u (was %u), pend %d/%d (want held 7/3; M40)", held[i], xcount(0u),
            before, g_p.pend[0], g_p.pend[1]);
        DEV(0x0Au);
        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | held[i])); field(); field(); DEV(0x0Au); field();
        ref = (uint8_t)(xcount(0u) + 7u);
        fresh(); DEV(0x0Bu); SW((uint8_t)(0x40u | held[i])); field(); field(); post(AM_PTR_EV_DX, 7u); field(); DEV(0x0Au); field();
        CHK(xcount(0u) == ref && g_p.pend[0] == 0, "held 0x%02x: the release field with pend 7: count %u, want %u (stepped from the neutral phase)", held[i], xcount(0u), ref);
    }
}

static void model_reset(void)
{
    /* row 21 (A1.2(9), am_pointing_model.c:116-127): a guest reset (/KBRST: am_machine_reset) with both pads held: the model's presentation re-asserts every field, so each held word
     * is read back on its own port after the reset as before it (R0471's one count at p = 3 is invisible to Table 8-3, for port 0 as for port 1) */
    static const uint8_t w1s[] = { 0x01u, 0x02u, 0x04u, 0x08u, 0x11u, 0x2Au }, w2s[] = { 0x08u, 0x04u, 0x02u, 0x01u, 0x24u, 0x15u };
    unsigned i;
    for (i = 0u; i < sizeof w1s; i++) {
        fresh(); DEV(0x03u); SW(w1s[i]); DEV(0x0Bu); SW((uint8_t)(0x40u | w2s[i])); field(); field();
        CHK(view(1u) == w1s[i] && view(0u) == w2s[i], "row 21: before the reset port 1 0x%02x port 0 0x%02x (want 0x%02x 0x%02x)", view(1u), view(0u), w1s[i], w2s[i]);
        CHK(am_machine_reset(&g_m) == AM_OK, "row 21: am_machine_reset");
        field(); field();
        CHK(view(1u) == w1s[i] && view(0u) == w2s[i], "row 21: after the guest reset port 1 0x%02x port 0 0x%02x (want 0x%02x 0x%02x: both held words survive)", view(1u), view(0u),
            w1s[i], w2s[i]);
        CHK(g_p.p2 == AM_PTR_P2_OWNED && g_p.sw2 == w2s[i], "row 21: the owner and player 2's word survive the reset (p2 %u sw2 0x%02x)", g_p.p2, g_p.sw2);
    }
}

/* ================================================================== T-WIREBITS ================================================================== */
static char evs[4096];
static void on_ev(void *c, am_kbd_event_t e) { (void)c; size_t l = strlen(evs); snprintf(evs + l, sizeof evs - l, "K%d:%02X ", (int)e.kind, e.code); }
static void on_rst(void *c) { (void)c; strcat(evs, "R "); }
static void on_ptr(void *c, am_pointing_event_t e)
{
    static const char *n[] = { "DX", "DY", "BTN", "SW", "DEV" };
    size_t l = strlen(evs);
    (void)c;
    snprintf(evs + l, sizeof evs - l, "%s%02X ", n[e.kind], e.arg);
}
static void on_host(void *c, uint8_t f) { (void)c; (void)f; }
static void frame(am_input_bridge_t *b, uint8_t seq, uint8_t type, uint8_t arg)
{
    uint8_t f[AM_PKT_LEN];
    unsigned i;
    am_pkt_encode(f, seq, type, arg);
    for (i = 0u; i < AM_PKT_LEN; i++) am_input_bridge_byte(b, f[i]);
}
static void wirebits(void)
{
    am_input_bridge_t b;
    unsigned a;
    am_input_bridge_init(&b, on_ev, on_rst, on_ptr, on_host, NULL);
    evs[0] = '\0';
    frame(&b, 0u, AM_PKT_SW_STATE, 0x40u | 0x15u); frame(&b, 1u, AM_PKT_DEV_STATUS, 0x0Bu); frame(&b, 2u, AM_PKT_DEV_STATUS, 0x0Au); frame(&b, 3u, AM_PKT_SW_STATE, 0x7Fu);
    frame(&b, 4u, AM_PKT_DEV_STATUS, 0x09u); frame(&b, 5u, AM_PKT_SW_STATE, 0x80u | 0x40u);
    CHK(strcmp(evs, "SW55 DEV0B DEV0A SW7F DEV09 SWC0 ") == 0, "the new ARGs forwarded verbatim: %s", evs);
    CHK(b.seq_gaps == 0u && b.bad_frame == 0u, "no gap, no bad frame");
    evs[0] = '\0';
    frame(&b, 9u, AM_PKT_SW_STATE, 0x02u);                               /* SEQ 6, 7, 8 lost: the gap rule */
    CHK(strcmp(evs, "BTN00 SW00 SW40 SW02 ") == 0, "a SEQ gap emits BTN 0, SW 0, SW 0x40 in that order, then the frame (M7): %s", evs);
    CHK(b.seq_gaps == 1u, "one gap counted");
    /* every SW and DEV ARG is forwarded verbatim (process() is not edited, TP-6.1) */
    for (a = 0u; a < 256u; a++) {
        char want[32];
        evs[0] = '\0';
        frame(&b, (uint8_t)(10u + 2u * a), AM_PKT_SW_STATE, (uint8_t)a); frame(&b, (uint8_t)(11u + 2u * a), AM_PKT_DEV_STATUS, (uint8_t)a);
        snprintf(want, sizeof want, "SW%02X DEV%02X ", a, a);
        CHK(strcmp(evs, want) == 0, "ARG 0x%02x: %s", a, evs);
    }
}

/* ================================================================== T-PORT ================================================================== */
static am_input_port_t g_port;
static char recs[1u << 16];
static int rec_on;
static void rec_sink(void *c, const am_input_record_t *r)
{
    size_t l = strlen(recs);
    (void)c;
    if (!rec_on) return;
    if (r->kind == AM_INREC_JOY) snprintf(recs + l, sizeof recs - l, "SW%02X ", r->b);
    else if (r->kind == AM_INREC_PAD_STATUS) snprintf(recs + l, sizeof recs - l, "D%02X ", r->b);
    else if (r->kind == AM_INREC_MOUSE_BTN) snprintf(recs + l, sizeof recs - l, "BTN%02X ", r->b);
    else if (r->kind == AM_INREC_MOUSE_DX) { if (r->b != 0u) snprintf(recs + l, sizeof recs - l, "DX%02X ", r->b); }
    else if (r->kind == AM_INREC_KEY_RESET) snprintf(recs + l, sizeof recs - l, "RESET ");
    else snprintf(recs + l, sizeof recs - l, "k%u ", r->kind);
}
static int obs_fill;
static void obs(void *c, am_kbd_event_t e);
static void port_fresh(void)
{
    fresh();
    am_input_port_init(&g_port, NULL, &g_p);
    g_port.record = rec_sink;
    g_port.observer = obs;
    recs[0] = '\0'; rec_on = 1; obs_fill = 0;
}
static int pushp(am_pointing_ev_kind_t k, uint8_t a) { am_pointing_event_t e; e.kind = k; e.arg = a; return am_input_port_push_pointing(&g_port, e) ? 1 : 0; }
static void fill_queue(void) { while (g_port.count < AM_INPUT_PORT_CAP) (void)pushp(AM_PTR_EV_DX, 0u); }
static void boundary(int fc) { (void)am_input_port_boundary(&g_port, &g_m, fc, 20000u); }
static void obs(void *c, am_kbd_event_t e)
{
    (void)c;
    if (obs_fill && e.kind == AM_KBD_EV_BREAK) {                           /* a refusal DURING the recovery (the observer runs inside it) */
        obs_fill = 0;
        fill_queue();
        CHK(pushp(AM_PTR_EV_DEV_STATUS, 0x0Bu) == 0, "the push inside the recovery is refused");
    }
}
static void port_tests(void)
{
    unsigned a;
    am_kbd_event_t mk;
    /* the class function over every ARG (TP-6.2; M6, M36) */
    for (a = 0u; a < 256u; a++) {
        uint8_t want = (a & 2u) == 0u ? 0u : ((a & 8u) != 0u ? 2u : 1u);
        CHK(am_input_dev_class((uint8_t)a) == want, "dev_class(0x%02x) = %u, want %u", a, am_input_dev_class((uint8_t)a), want);
    }
    CHK(sizeof g_port.dev_pending == 3u, "dev_pending has three entries");
    /* the refusal's store per class: a refused 0x0B is not overwritten by the mouse's or player 1's frames (M6) */
    port_fresh(); fill_queue();
    CHK(pushp(AM_PTR_EV_DEV_STATUS, 0x0Bu) == 0 && pushp(AM_PTR_EV_DEV_STATUS, 0x03u) == 0 && pushp(AM_PTR_EV_DEV_STATUS, 0x01u) == 0, "three refused DEV_STATUS");
    CHK(g_port.dev_pending[2] == 0x0Cu && g_port.dev_pending[1] == 0x04u && g_port.dev_pending[0] == 0x02u, "dev_pending %u %u %u (want 2 4 12: arg + 1 per class)",
        g_port.dev_pending[0], g_port.dev_pending[1], g_port.dev_pending[2]);
    /* the recovery's order: BTN 0, SW 0, SW 0x40, DEV class 2, 1, 0, RESET (M37) */
    (void)am_input_port_push_reset(&g_port);
    recs[0] = '\0'; rec_on = 1;
    boundary(0);
    CHK(strcmp(recs, "BTN00 SW00 SW40 D0B D03 D01 ") == 0, "the recovery (records): %s (want BTN00 SW00 SW40 D0B D03 D01: the RESET is not recorded without a keyboard)", recs);
    CHK(g_p.p2 == AM_PTR_P2_RELEASE || g_p.p2 == AM_PTR_P2_OWNED, "p2 after the recovery %u", g_p.p2);
    CHK(g_p.p2 == AM_PTR_P2_RELEASE, "G2-8: the mouse's 0x01 applied LAST (an edge): p2 %u (want RELEASE: the mouse owns port 0)", g_p.p2);
    CHK(g_port.dev_pending[0] == 0u && g_port.dev_pending[1] == 0u && g_port.dev_pending[2] == 0u && !g_port.recovering, "the recovery cleared its state");
    /* G2-8 exactly as written: "0x0B refused, then the mouse's 0x01 refused: delivered 0x0B then 0x01, the mouse last" */
    port_fresh(); fill_queue();
    (void)pushp(AM_PTR_EV_DEV_STATUS, 0x0Bu); (void)pushp(AM_PTR_EV_DEV_STATUS, 0x01u);
    recs[0] = '\0';
    boundary(0);
    CHK(strcmp(recs, "BTN00 SW00 SW40 D0B D01 ") == 0, "G2-8: %s", recs);
    CHK(g_p.p2 == AM_PTR_P2_RELEASE && g_p.ptr_present, "G2-8: the mouse wins (p2 %u)", g_p.p2);
    /* G2-6 (iii): a pointing DEV_STATUS with bit 3 (0x08/0x09) is stored and delivered as class 0, never class 2 (M36) */
    port_fresh(); fill_queue();
    (void)pushp(AM_PTR_EV_DEV_STATUS, 0x0Bu); (void)pushp(AM_PTR_EV_DEV_STATUS, 0x09u);
    CHK(g_port.dev_pending[0] == 0x0Au && g_port.dev_pending[2] == 0x0Cu, "0x09 stored as class 0 (pending %u %u %u)", g_port.dev_pending[0], g_port.dev_pending[1], g_port.dev_pending[2]);
    recs[0] = '\0'; boundary(0);
    CHK(strcmp(recs, "BTN00 SW00 SW40 D0B D09 ") == 0, "0x09 delivered as class 0, after the 0x0B: %s", recs);
    port_fresh(); fill_queue();
    (void)pushp(AM_PTR_EV_DEV_STATUS, 0x0Au); (void)pushp(AM_PTR_EV_DEV_STATUS, 0x08u);
    CHK(g_port.dev_pending[0] == 0x09u && g_port.dev_pending[2] == 0x0Bu, "0x08 stored as class 0 beside a 0x0A of class 2");
    /* a refusal during the recovery re-arms it for the next boundary */
    port_fresh();
    mk.kind = AM_KBD_EV_MAKE; mk.code = 0x20u; (void)am_input_port_push_key(&g_port, mk);
    boundary(0);                                                          /* the MAKE is accepted: `down` holds 0x20 */
    fill_queue(); (void)pushp(AM_PTR_EV_SW, 0x01u);                       /* a refusal: the recovery is due */
    obs_fill = 1;
    recs[0] = '\0'; boundary(0);
    CHK(g_port.recovering != 0u, "a refusal inside the recovery re-arms it (recovering %u)", g_port.recovering);
    CHK(strcmp(recs, "BTN00 SW00 SW40 D0B ") == 0, "the recovery that took the refusal: %s (the refused 0x0B is class 2's pending entry, delivered by the same scan)", recs);
    recs[0] = '\0'; boundary(0);
    CHK(strcmp(recs, "BTN00 SW00 SW40 ") == 0 && !g_port.recovering, "the next boundary runs the re-armed recovery: %s", recs);
    /* row 25b, the model's side through the real port (T-ASSIGN asserts core 3's frames for the same row): two pads, no mouse, p2 OWNED; the model had seen a mouse's 0x00; the port
     * closes; the mouse's 0x01 refused (class 0); core 3 deferred the 0x0A (p2_on UNKNOWN); the recovery delivers the 0x01, an EDGE: RELEASE; the mouse unmounts before the flush:
     * core 3's [0x00] and the reconcile's resend [0x0B, SW2 W(D1)] (TP-7.5's CASE X from UNKNOWN): p2 owns port 0 again and JOY0DAT follows D1 */
    port_fresh();
    (void)pushp(AM_PTR_EV_DEV_STATUS, 0x01u); (void)pushp(AM_PTR_EV_DEV_STATUS, 0x00u);
    (void)pushp(AM_PTR_EV_DEV_STATUS, 0x03u); (void)pushp(AM_PTR_EV_SW, 0x01u); (void)pushp(AM_PTR_EV_DEV_STATUS, 0x0Bu); (void)pushp(AM_PTR_EV_SW, 0x40u | 0x08u);
    boundary(1); boundary(1);
    CHK(g_p.p2 == AM_PTR_P2_OWNED && view(0u) == 0x08u && view(1u) == 0x01u, "25b: the start: p2 %u port 0 0x%02x port 1 0x%02x", g_p.p2, view(0u), view(1u));
    fill_queue(); (void)pushp(AM_PTR_EV_DEV_STATUS, 0x01u);
    boundary(0);
    CHK(g_p.p2 == AM_PTR_P2_RELEASE, "25b: the recovered 0x01 is an edge: p2 %u", g_p.p2);
    boundary(1);
    CHK(view(0u) == 0u && g_p.p2 == AM_PTR_P2_NONE, "25b: the release field: port 0 0x%02x", view(0u));
    (void)pushp(AM_PTR_EV_DEV_STATUS, 0x00u); (void)pushp(AM_PTR_EV_DEV_STATUS, 0x0Bu); (void)pushp(AM_PTR_EV_SW, 0x40u | 0x08u);
    boundary(1); boundary(1);
    CHK(g_p.p2 == AM_PTR_P2_OWNED && view(0u) == 0x08u, "25b: after the mouse's unmount and the resend, player 2 owns port 0 again: p2 %u port 0 0x%02x", g_p.p2, view(0u));
    rec_on = 0;
}

/* ================================================================== T-MENU ================================================================== */
static am_disk_menu_t g_dm;
static void mpush(am_pointing_ev_kind_t k, uint8_t a)
{
    am_pointing_event_t e; e.kind = k; e.arg = a;
    if (am_disk_menu_filter_pointing(&g_dm, &g_port, e)) (void)am_input_port_push_pointing(&g_port, e);
}
static void menu_toggle(void) { am_disk_menu_host(&g_dm, &g_port, AM_PKT_HOST_MENU); }
static char *queue_text(char *out, size_t cap)
{
    uint32_t i, k = 0u;
    out[0] = '\0';
    for (i = 0u; i < g_port.count; i++) {
        const am_input_ev_t *e = &g_port.q[(g_port.head + i) % AM_INPUT_PORT_CAP];
        if (e->kind == AM_INPUT_EV_POINTING) {
            static const char *n[] = { "DX", "DY", "BTN", "SW", "D" };
            int w = snprintf(out + k, cap - k, "%s%02X ", n[e->u.ptr.kind], e->u.ptr.arg);
            if (w > 0) k += (uint32_t)w;
        }
    }
    return out;
}
static void menu_reset(void) { port_fresh(); am_disk_menu_init(&g_dm); g_port.count = 0u; g_port.head = g_port.tail = 0u; }
static void menu_tests(void)
{
    char q[512];
    /* sw2_wire set by a bit-6 SW; sw_wire untouched (M33) */
    menu_reset(); mpush(AM_PTR_EV_SW, 0x05u); mpush(AM_PTR_EV_SW, 0x40u | 0x12u);
    CHK(g_dm.sw_wire == 0x05u && g_dm.sw2_wire == 0x12u, "sw_wire 0x%02x sw2_wire 0x%02x (want 05, 12: M33)", g_dm.sw_wire, g_dm.sw2_wire);
    /* open: SW 0 then SW 0x40 pushed; while open both words withheld (remembered); close replays each as it is */
    g_port.count = 0u; g_port.head = g_port.tail = 0u;
    menu_toggle();
    CHK(strcmp(queue_text(q, sizeof q), "SW00 SW40 ") == 0, "the open pushes SW 0 then SW 0x40: %s", q);
    g_port.count = 0u; g_port.head = g_port.tail = 0u;
    mpush(AM_PTR_EV_SW, 0x40u | 0x21u); mpush(AM_PTR_EV_SW, 0x09u);
    CHK(g_port.count == 0u && g_dm.sw2_wire == 0x21u && g_dm.sw_wire == 0x09u, "while open both words are withheld and remembered (queue %u)", g_port.count);
    menu_toggle();
    CHK(strcmp(queue_text(q, sizeof q), "SW09 SW61 ") == 0, "the close replays SW then SW 0x40|sw2_wire: %s (M8)", q);
    /* a class-2 detach clears sw2_wire in every state, and only it (M8, M34, M35) */
    menu_reset(); mpush(AM_PTR_EV_SW, 0x05u); mpush(AM_PTR_EV_SW, 0x40u | 0x12u); mpush(AM_PTR_EV_BTN, 0x01u);
    mpush(AM_PTR_EV_DEV_STATUS, 0x0Au);
    CHK(g_dm.sw2_wire == 0u && g_dm.sw_wire == 0x05u && g_dm.btn_wire == 0x01u, "closed, 0x0A: sw2_wire %u sw_wire 0x%02x btn_wire %u (want 0, 05, 1: M34)", g_dm.sw2_wire, g_dm.sw_wire,
        g_dm.btn_wire);
    menu_reset(); mpush(AM_PTR_EV_SW, 0x05u); mpush(AM_PTR_EV_SW, 0x40u | 0x12u); mpush(AM_PTR_EV_BTN, 0x01u); menu_toggle();
    g_port.count = 0u; g_port.head = g_port.tail = 0u;
    mpush(AM_PTR_EV_DEV_STATUS, 0x0Au);
    CHK(g_port.count == 1u && g_dm.sw2_wire == 0u && g_dm.sw_wire == 0x05u, "open, 0x0A passes (queue %u) and clears sw2_wire only", g_port.count);
    g_port.count = 0u; g_port.head = g_port.tail = 0u;
    menu_toggle();
    CHK(strcmp(queue_text(q, sizeof q), "BTN01 SW05 ") == 0, "the close after a 0x0A replays player 1's word and the button, not player 2's: %s (player 1's held direction survives: M34)", q);
    menu_reset(); mpush(AM_PTR_EV_SW, 0x05u); mpush(AM_PTR_EV_SW, 0x40u | 0x12u); mpush(AM_PTR_EV_DEV_STATUS, 0x02u);
    CHK(g_dm.sw2_wire == 0x12u && g_dm.sw_wire == 0u, "0x02 leaves sw2_wire (0x%02x) and clears sw_wire (M35)", g_dm.sw2_wire);
    menu_reset(); mpush(AM_PTR_EV_SW, 0x05u); mpush(AM_PTR_EV_SW, 0x40u | 0x12u); mpush(AM_PTR_EV_BTN, 0x02u); mpush(AM_PTR_EV_DEV_STATUS, 0x00u);
    CHK(g_dm.sw2_wire == 0x12u && g_dm.sw_wire == 0x05u && g_dm.btn_wire == 0u, "0x00 leaves both words (sw 0x%02x sw2 0x%02x) and clears btn_wire", g_dm.sw_wire, g_dm.sw2_wire);
    menu_reset(); mpush(AM_PTR_EV_SW, 0x40u | 0x12u); mpush(AM_PTR_EV_DEV_STATUS, 0x08u);
    CHK(g_dm.sw2_wire == 0x12u, "0x08 (pointing class, bit 3) leaves sw2_wire");
    /* a mouse attach while open: passes; the close replays only what is still held */
    menu_reset(); mpush(AM_PTR_EV_SW, 0x40u | 0x12u); menu_toggle(); g_port.count = 0u; g_port.head = g_port.tail = 0u;
    mpush(AM_PTR_EV_DEV_STATUS, 0x01u);
    CHK(strcmp(queue_text(q, sizeof q), "D01 ") == 0, "a mouse attach while open passes: %s", q);
    g_port.count = 0u; g_port.head = g_port.tail = 0u; menu_toggle();
    CHK(strcmp(queue_text(q, sizeof q), "SW52 ") == 0, "the close replays player 2's word still held: %s", q);
    /* the existing sw_wire behaviour unchanged with no player 2 */
    menu_reset(); mpush(AM_PTR_EV_SW, 0x03u); menu_toggle();
    CHK(strcmp(queue_text(q, sizeof q), "SW03 SW00 ") == 0, "no player 2: the open pushes SW 0 alone (queue %s)", q);
    g_port.count = 0u; g_port.head = g_port.tail = 0u; menu_toggle();
    CHK(strcmp(queue_text(q, sizeof q), "SW03 ") == 0, "no player 2: the close replays SW alone: %s", q);
    rec_on = 0;
}

/* ================================================================== T-REC ================================================================== */
static am_input_record_t log_r[8192];
static int log_n;
static void log_sink(void *c, const am_input_record_t *r) { (void)c; if (log_n < 8192) log_r[log_n++] = *r; }
static void rec_tests(void)
{
    static const struct { uint8_t k, a; } ev[] = { { AM_PTR_EV_DEV_STATUS, 0x03u }, { AM_PTR_EV_SW, 0x01u }, { AM_PTR_EV_DEV_STATUS, 0x0Bu }, { AM_PTR_EV_SW, 0x48u },
        { AM_PTR_EV_SW, 0x5Cu }, { AM_PTR_EV_SW, 0x05u }, { AM_PTR_EV_DEV_STATUS, 0x01u }, { AM_PTR_EV_DX, 9u }, { AM_PTR_EV_DEV_STATUS, 0x00u }, { AM_PTR_EV_DEV_STATUS, 0x0Bu },
        { AM_PTR_EV_SW, 0x60u }, { AM_PTR_EV_DEV_STATUS, 0x0Au }, { AM_PTR_EV_SW, 0x40u }, { AM_PTR_EV_DEV_STATUS, 0x02u } };
    static am_input_record_t copy[8192];
    static char t1[1u << 15], t2[1u << 15];
    uint64_t h1, h2;
    int i, k, n;
    size_t l;
    /* the live run: each event through the port; each boundary that closes a field runs the field hook BEFORE the event (am_input_port.c's order) */
    port_fresh(); g_port.record = log_sink; log_n = 0;
    for (i = 0; i < (int)(sizeof ev / sizeof ev[0]); i++) { (void)pushp((am_pointing_ev_kind_t)ev[i].k, ev[i].a); boundary(1); }
    h1 = am_pointing_model_hash(&g_p, 0xcbf29ce484222325ull);
    n = log_n; memcpy(copy, log_r, sizeof copy);
    CHK(n == (int)(sizeof ev / sizeof ev[0]), "one record per event (%d)", n);
    t1[0] = '\0'; l = 0u;
    for (k = 0; k < n; k++) {
        char b[AM_INREC_LINE_MAX];
        CHK(am_inrec_in_domain(&copy[k]), "record %d (kind %u a %u b 0x%02x) is in the validator's domain (b with bit 6 or bit 3 included)", k, copy[k].kind, copy[k].a, copy[k].b);
        CHK(am_inrec_format(b, sizeof b, 1u, (uint16_t)k, &copy[k]) > 0, "record %d formats", k);
        l += (size_t)snprintf(t1 + l, sizeof t1 - l, "%s\n", b);
    }
    CHK(strstr(t1, "joy sw 72") != NULL && strstr(t1, "pad status 11") != NULL, "the text carries bit 6 and bit 3 (joy sw 72, pad status 11):\n%s", t1);
    /* the replay: the recorded calls, in order, through the TP library's entry point, a field before each as in the live run */
    fresh();
    for (k = 0; k < n; k++) {
        am_pointing_event_t e;
        field();
        e.kind = (am_pointing_ev_kind_t)copy[k].a; e.arg = (uint8_t)copy[k].b;
        CHK(am_pointing_post(&g_p, e) == (copy[k].result == 0u), "record %d: the replayed call's result equals the recorded one", k);
    }
    h2 = am_pointing_model_hash(&g_p, 0xcbf29ce484222325ull);
    CHK(h1 == h2, "the replay's final model hash %016llx == the live run's %016llx", (unsigned long long)h2, (unsigned long long)h1);
    /* the record text of the replay: the recorded events pushed again through a fresh port with the record sink, formatted, compared with the live run's text */
    port_fresh(); g_port.record = log_sink; log_n = 0;
    for (k = 0; k < n; k++) { (void)pushp((am_pointing_ev_kind_t)copy[k].a, (uint8_t)copy[k].b); boundary(1); }
    t2[0] = '\0'; l = 0u;
    for (k = 0; k < log_n; k++) {
        char b[AM_INREC_LINE_MAX];
        (void)am_inrec_format(b, sizeof b, 1u, (uint16_t)k, &log_r[k]);
        l += (size_t)snprintf(t2 + l, sizeof t2 - l, "%s\n", b);
    }
    CHK(log_n == n && strcmp(t1, t2) == 0, "the replay's record text equals the live run's");
    CHK(am_pointing_model_hash(&g_p, 0xcbf29ce484222325ull) == h1, "the port replay's hash equals the live run's");
    CHK(g_p.sw2 == 0u && g_p.p2 == AM_PTR_P2_NONE, "the run ends with player 2 released and its release field presented (sw2 %u p2 %u)", g_p.sw2, g_p.p2);
}

static void hashdiff(void)
{
    /* TP-5.10: with a second player two runs differing only in player 2's state hash differently */
    uint64_t h[6];
    int i, j;
    fresh(); h[0] = am_pointing_model_hash(&g_p, 1u);
    fresh(); DEV(0x0Bu); h[1] = am_pointing_model_hash(&g_p, 1u);
    fresh(); DEV(0x0Bu); SW(0x41u); h[2] = am_pointing_model_hash(&g_p, 1u);
    fresh(); DEV(0x0Bu); SW(0x42u); h[3] = am_pointing_model_hash(&g_p, 1u);
    fresh(); DEV(0x0Bu); DEV(0x0Au); h[4] = am_pointing_model_hash(&g_p, 1u);
    fresh(); SW(0x41u); h[5] = am_pointing_model_hash(&g_p, 1u);
    for (i = 0; i < 6; i++) for (j = i + 1; j < 6; j++) CHK(h[i] != h[j], "hash of state %d == state %d (%016llx)", i, j, (unsigned long long)h[i]);
}

typedef struct { const char *name; void (*fn)(void); } grp_t;
static const grp_t G[] = {
    { "model", model_combos }, { "model", model_release }, { "model", model_edge_orders }, { "model", model_idempotent }, { "model", model_closures }, { "model", model_every_arg },
    { "model", model_leaks }, { "model", model_motion }, { "model", model_reset }, { "wirebits", wirebits }, { "port", port_tests }, { "menu", menu_tests }, { "rec", rec_tests }, { "hashdiff", hashdiff },
    { NULL, NULL } };

int main(int argc, char **argv)
{
    const char *want = argc > 1 ? argv[1] : "all";
    int i, ran = 0;
    for (i = 0; G[i].name != NULL; i++) {
        int before = g_bad;
        if (strcmp(want, "all") != 0 && strcmp(want, G[i].name) != 0) continue;
        g_grp = G[i].name;
        G[i].fn();
        ran++;
        printf("%s %s #%d\n", g_bad == before ? "[PASS]" : "[FAIL]", G[i].name, i);
    }
    printf("R0578 %s: %d of %d checks held\n", want, g_checks - g_bad, g_checks);
    return g_bad == 0 && ran > 0 ? 0 : 1;
}
