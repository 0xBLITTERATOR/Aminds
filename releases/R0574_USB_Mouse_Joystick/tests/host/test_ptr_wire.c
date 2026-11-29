/*
 * test_ptr_wire.c - R0574 Gate 3 (tests first), T-WIRE-P (spec revision 3, MJ-13.1 T-WIRE-P, MJ-6.5, MJ-6.8, MJ-7.7, MJ-7.10, MJ-8.3-8.4, MJ-8.7, MJ-10.3; N-3):
 * THE WIRE AGAINST THE UART PATH, for the mouse and the pad, the form of R0573's test_usbk_wire.c (which this file INCLUDES with `main` renamed: its worlds, its helpers and its comparison are reused, not copied).
 *
 *   REFERENCE  the RP2040's order of calls on the portable units: am_mouse_report_feed / _floor into the ONE packetizer (U.pk, shared with the keyboard's units), am_pad_report_to_sw with
 *              the map of the stored descriptor and a SW_STATE frame ON CHANGE, DEV_STATUS at the mounts (mouse 0x01 / 0x00, pad 0x03 / 0x02, no SW_STATE(0) at the pad's unmount), the floor and the repeat
 *              from the tick's rule (MJ-6.5: the first call after a mount sets the deadlines one period on and emits nothing; then the floor every 8 ms and the repeat every second, the floor first), bytes handed to
 *              am_input_bridge_byte DIRECTLY, behind the sinks kbd_input.c wires (R0564's filter, the port).
 *   WIRE       the real glue (usbh_ptr_* with usb_kbd.c's shared stage and publisher), the real ring and the real kbd_input_poll, the real bridge, sinks, menu and port.
 * Compared (R0573's world_compare): the byte stream, the guest's events in order, every bridge counter, the port's and the menu's counters, the [BI] records one by one and their fold.
 * Scripted: typed GOLDEN frames (a hand-computed stream of a mount, floors, a report, a pad's change and its unmount; the checksum is the xor of the first four bytes); the three families in ONE stream
 * with ONE SEQ sequence; the repeat at one second; a lost SEQ; pointing events during the F12 menu (the menu withholds them in both worlds: R0573's T-FILTER cases re-run IN SPIRIT on a scripted menu;
 * R0564's full P1-P4 sessions through the wire remain R0573's test_usbk_filter, re-run unchanged on the candidate by the build); a drop (the ring held full, the third edge group dropped: the N-3 bound),
 * the bytes the consumer got fed straight to the bridge give the same events; 150 random sequences with random poll timing.
 * Built -DUSBH_HOST_FAKE -DAMINDS_DISK_MENU -DAM_CORES_USB_KBD -DAM_CORES_USB_PTR. NOT YET COMPILED: the interface is INTERFACE_NOTES_A.txt.
 */
#define main r0573_wire_main
#include "test_usbk_wire.c"
#undef main
#include "am_mouse_report.h"
#include "am_pad_report.h"
#include "am_hid_descriptor.h"
#include "am_pad_quirk.h"

#include "ptr_common.inc"

/* ================= the reference world's P5 pipeline (the RP2040's order, MJ-1.5) =============================================== */
static struct { am_mouse_report_t m; int mcount; int first; uint64_t nf, ns; int pcount; uint8_t sw; am_pad_map_t map; } R5;
static void r5_send(uint8_t type, uint8_t arg) { am_kbd_out_t o; o.type = type; o.arg = arg; am_packetizer_send(&U.pk, o); }
static void r5_out(void *c, uint8_t type, uint8_t arg) { (void)c; r5_send(type, arg); }
static void r5_open(void)
{
    memset(&R5, 0, sizeof R5);
    am_mouse_report_init(&R5.m);
    (void)am_hid_descriptor_walk(am_pad_quirk_cpro_desc, AM_PAD_QUIRK_CPRO_DESC_LEN, &R5.map);
}
static void r5_mmount(void)   { if (R5.mcount++ == 0) { am_mouse_report_init(&R5.m); r5_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED); R5.first = 1; } }
static void r5_munmount(void) { if (R5.mcount > 0 && --R5.mcount == 0) { am_mouse_report_init(&R5.m); r5_send(AM_PKT_DEV_STATUS, 0x00u); } }
static void r5_mreport(const uint8_t *r, uint16_t len) { if (R5.mcount > 0) am_mouse_report_feed(&R5.m, r, len > 8u ? 8u : len, r5_out, NULL); }
static void r5_pmount(void)   { if (R5.pcount++ == 0) { R5.sw = 0u; r5_send(AM_PKT_DEV_STATUS, (uint8_t)(AM_PKT_DEV_SWITCH | AM_PKT_DEV_ATTACHED)); } }
static void r5_punmount(void) { if (R5.pcount > 0 && --R5.pcount == 0) { R5.sw = 0u; r5_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_SWITCH); } }
static void r5_preport(const uint8_t *r, uint16_t len)
{
    uint8_t sw;
    if (R5.pcount == 0 || len == 0u) return;
    sw = am_pad_report_to_sw(&R5.map, r, len > 64u ? 64u : len);
    if (sw != R5.sw) { R5.sw = sw; r5_send(AM_PKT_SW_STATE, sw); }
}
static void r5_tick(uint64_t now)
{
    if (R5.mcount <= 0) return;
    if (R5.first) { R5.first = 0; R5.nf = now + FLOOR_TICKS; R5.ns = now + STAT_TICKS; return; }
    if ((int64_t)(now - R5.nf) >= 0) { am_mouse_report_floor(&R5.m, r5_out, NULL); R5.nf = now + FLOOR_TICKS; }
    if ((int64_t)(now - R5.ns) >= 0) { r5_send(AM_PKT_DEV_STATUS, AM_PKT_DEV_ATTACHED); R5.ns = now + STAT_TICKS; }
}

/* ================= the wire world's P5 part ====================================================================================== */
/* wp_open, put_report, ring_free, g_pnow, SLOT_M, SLOT_P: ptr_common.inc */

/* ================= the scenarios =================================================================================================== */
enum { P_KMOUNT, P_KUNMOUNT, P_KREP, P_MMOUNT, P_MUNMOUNT, P_MREP, P_PMOUNT, P_PUNMOUNT, P_PREP, P_TICK, P_LOSE, P_BOUNDARY, P_END };
typedef struct { int op; uint8_t r[9]; uint8_t len; uint32_t n; } pstep_t;      /* n: for P_TICK the number of 8 ms ticks */
#define KR(m, a, b) { P_KREP, { (m), 0, (a), (b), 0, 0, 0, 0, 0 }, 8, 0 }
#define MR3(b, x, y) { P_MREP, { (b), (x), (y), 0, 0, 0, 0, 0, 0 }, 3, 0 }
#define MR4(b, x, y, w) { P_MREP, { (b), (x), (y), (w), 0, 0, 0, 0, 0 }, 4, 0 }
#define PRP(b0, b2, x, y) { P_PREP, { (b0), 0x00, (b2), (x), (y), 0x80, 0x80, 0x00, 0x00 }, 9, 0 }
#define OP(o) { (o), { 0 }, 0, 0 }
#define TK(n_) { P_TICK, { 0 }, 0, (n_) }

static const pstep_t sp_mouse[] = { OP(P_MMOUNT), TK(3), MR3(0x00, 0, 0), MR3(0x01, 5, 0xFB), TK(1), MR3(0x01, 10, 15), MR3(0x00, 0xF6, 0), TK(2), MR4(0x02, 1, 0, 0xFF), OP(P_BOUNDARY), MR3(0x00, 0, 0), OP(P_BOUNDARY), OP(P_END) };
static const pstep_t sp_repeat[] = { OP(P_MMOUNT), TK(130), MR3(0x03, 0, 0), TK(130), OP(P_MUNMOUNT), TK(3), OP(P_MMOUNT), TK(5), OP(P_END) };
static const pstep_t sp_pad[] = { OP(P_PMOUNT), PRP(0x00, 0x0F, 0x80, 0x80), PRP(0x00, 0x0F, 0x00, 0x80), PRP(0x00, 0x0F, 0x00, 0x80), PRP(0x01, 0x0F, 0x00, 0x00), PRP(0x01, 0x0F, 0x00, 0x00),
                                  PRP(0x00, 0x0F, 0x80, 0x80), OP(P_BOUNDARY), PRP(0x03, 0x02, 0xFF, 0xFF), OP(P_PUNMOUNT), PRP(0x03, 0x02, 0xFF, 0xFF), OP(P_PMOUNT), PRP(0x00, 0x0F, 0x80, 0x80), OP(P_BOUNDARY), OP(P_END) };
static const pstep_t sp_three[] = { OP(P_KMOUNT), OP(P_MMOUNT), OP(P_PMOUNT), KR(0, 0x04, 0), TK(2), MR3(0x01, 7, 7), PRP(0x10, 0x0F, 0x00, 0x80), KR(0, 0, 0), TK(1), MR3(0x00, 0, 0), PRP(0x00, 0x0F, 0x80, 0x80),
                                    OP(P_BOUNDARY), KR(0, 0x05, 0x06), PRP(0x02, 0x00, 0x80, 0x80), MR3(0x02, 0xFB, 0xFB), TK(1), KR(0, 0, 0), OP(P_BOUNDARY), OP(P_PUNMOUNT), OP(P_MUNMOUNT), OP(P_KUNMOUNT), OP(P_BOUNDARY), OP(P_END) };
static const pstep_t sp_lose[] = { OP(P_MMOUNT), OP(P_PMOUNT), TK(1), MR3(0x01, 1, 1), OP(P_BOUNDARY), OP(P_LOSE), PRP(0x01, 0x0F, 0x80, 0x80), TK(1), MR3(0x00, 0, 0), OP(P_BOUNDARY), OP(P_END) };
/* the menu: F12 (HID usage 0x45) opens it; pointing events while it is open are withheld by the same filter in both worlds; F12 again closes it */
static const pstep_t sp_menu[] = { OP(P_KMOUNT), OP(P_MMOUNT), OP(P_PMOUNT), MR3(0x01, 3, 3), OP(P_BOUNDARY), KR(0, 0x45, 0), OP(P_BOUNDARY), MR3(0x03, 9, 9), PRP(0x01, 0x04, 0x00, 0x00), TK(2), OP(P_BOUNDARY),
                                   MR3(0x00, 0, 0), PRP(0x00, 0x0F, 0x80, 0x80), KR(0, 0, 0), KR(0, 0x45, 0), KR(0, 0, 0), OP(P_BOUNDARY), MR3(0x01, 1, 1), PRP(0x10, 0x0F, 0x80, 0x80), OP(P_BOUNDARY), OP(P_END) };
typedef struct { const char *name; const pstep_t *s; } pscen_t;
static const pscen_t PSC[] = { { "mouse", sp_mouse }, { "repeat_1s", sp_repeat }, { "pad_on_change", sp_pad }, { "three_families", sp_three }, { "lost_seq", sp_lose }, { "menu_with_pointing", sp_menu } };

static void ref_op(const pstep_t *s, uint64_t *now)
{
    uint32_t b0 = U.n, k;
    switch (s->op) {
    case P_KMOUNT: u_attach(); break;
    case P_KUNMOUNT: u_detach(); break;
    case P_KREP: u_report(s->r); break;
    case P_MMOUNT: r5_mmount(); break;
    case P_MUNMOUNT: r5_munmount(); break;
    case P_MREP: r5_mreport(s->r, s->len); break;
    case P_PMOUNT: r5_pmount(); break;
    case P_PUNMOUNT: r5_punmount(); break;
    case P_PREP: r5_preport(s->r, s->len); break;
    case P_TICK: for (k = 0u; k < s->n; k++) { *now += FLOOR_TICKS; r5_tick(*now); if (U.n != b0) { ref_feed(U.buf + b0, U.n - b0); b0 = U.n; } } break;
    case P_LOSE: U.pk.seq = (uint8_t)(U.pk.seq + 1u); break;
    case P_BOUNDARY: boundary(&rport); break;
    default: break;
    }
    if (U.n != b0) ref_feed(U.buf + b0, U.n - b0);
}
static void wire_op(const pstep_t *s)
{
    uint32_t k;
    switch (s->op) {
    case P_KMOUNT: usbh_kbd_mount(0u, 0u); break;
    case P_KUNMOUNT: usbh_kbd_unmount(0u, 0u); break;
    case P_KREP: while (ring_free() < 100u) (void)wpoll(); w_report(s->r); break;      /* KB-6.9: the keyboard pipe is armed only with 100 bytes of room */
    case P_MMOUNT: usbh_ptr_mount(SLOT_M, 0u); break;
    case P_MUNMOUNT: usbh_ptr_unmount(SLOT_M, 0u); break;
    case P_MREP: while (ring_free() < 15u) (void)wpoll(); put_report(SLOT_M, s->r, s->len); usbh_ptr_report(SLOT_M, 0u, s->len); break;     /* MJ-8.2: armed only with 15 */
    case P_PMOUNT: usbh_ptr_mount(SLOT_P, 0u); break;
    case P_PUNMOUNT: usbh_ptr_unmount(SLOT_P, 0u); break;
    case P_PREP: while (ring_free() < 5u) (void)wpoll(); put_report(SLOT_P, s->r, s->len); usbh_ptr_report(SLOT_P, 0u, s->len); break;
    case P_TICK: for (k = 0u; k < s->n; k++) { g_pnow += FLOOR_TICKS; usbh_ptr_tick(g_pnow); wdrain(); } break;          /* the consumer runs between ticks: the ring never stalls here (N-3 is T-CELLS-P's) */
    case P_LOSE: K.pk.seq = (uint8_t)(K.pk.seq + 1u); break;
    case P_BOUNDARY: wdrain(); boundary(kbd_input_port()); break;
    default: break;
    }
}

static void pair(const char *name, const pstep_t *s, int chunky, int check)
{
    uint32_t i;
    uint64_t rnow;
    world_open_ref();
    r5_open();
    rnow = 10u * STAT_TICKS;
    for (i = 0u; s[i].op != P_END; i++) ref_op(&s[i], &rnow);
    boundary(&rport);
    world_close(&rb, &rport, &rmenu);
    wp_open();
    for (i = 0u; s[i].op != P_END; i++) {
        wire_op(&s[i]);
        if (chunky && (rnd() & 1u)) (void)wpoll();
    }
    wdrain();
    boundary(kbd_input_port());
    world_close(kbd_input_bridge(), kbd_input_port(), kbd_input_disk_menu());
    if (check) world_compare(name, &WR, &WW);
}

/* ================= typed goldens ================================================================================================= */
static void golden_p(void)
{
    /* seq 0 mouse attach DEV_STATUS(0x09) arg 1: chk = A1^00^09^01 = A9;  seq 1 the floor PTR_BTN(0x07) arg 0 after one tick: A1^01^07^00 = A7;
     * a report buttons 1, dx +5, dy -5: seq 2 BTN 1 (A1^02^07^01 = A5), seq 3 DX +1 (A1^03^05^01 = A6), seq 4 DY 0xFF (A1^04^06^FF = 5C);
     * pad mount DEV_STATUS arg 3: seq 5 A1^05^09^03 = AE;  pad left (X = 0): SW_STATE(0x08) arg 4: seq 6 A1^06^08^04 = AB;  pad unmount DEV_STATUS arg 2: seq 7 A1^07^09^02 = AD;
     * mouse unmount DEV_STATUS arg 0: seq 8 A1^08^09^00 = A0 */
    static const uint8_t want[] = { 0xA1, 0x00, 0x09, 0x01, 0xA9,
                                    0xA1, 0x01, 0x07, 0x00, 0xA7,
                                    0xA1, 0x02, 0x07, 0x01, 0xA5,
                                    0xA1, 0x03, 0x05, 0x01, 0xA6,
                                    0xA1, 0x04, 0x06, 0xFF, 0x5C,
                                    0xA1, 0x05, 0x09, 0x03, 0xAE,
                                    0xA1, 0x06, 0x08, 0x04, 0xAB,
                                    0xA1, 0x07, 0x09, 0x02, 0xAD,
                                    0xA1, 0x08, 0x09, 0x00, 0xA0 };
    static const pstep_t g[] = { OP(P_MMOUNT), TK(1) /* first run: deadlines set, nothing emitted */, TK(1) /* the floor */, MR3(0x01, 5, 0xFB), OP(P_PMOUNT), PRP(0x00, 0x0F, 0x00, 0x80),
                                 OP(P_PUNMOUNT), OP(P_MUNMOUNT), OP(P_END) };
    uint64_t rnow = 10u * STAT_TICKS;
    uint32_t i;
    world_open_ref(); r5_open();
    for (i = 0u; g[i].op != P_END; i++) ref_op(&g[i], &rnow);
    CHECK(U.n == sizeof want && memcmp(U.buf, want, sizeof want) == 0, "the units' frames for the scripted mouse+pad stream are the typed golden (%u bytes)", U.n);
    wp_open();
    for (i = 0u; g[i].op != P_END; i++) wire_op(&g[i]);
    wdrain();
    CHECK(g_fed_n == sizeof want && memcmp(g_fed, want, sizeof want) == 0, "the bytes that cross the wire for the same stream are the same golden (%u bytes)", g_fed_n);
    boundary(kbd_input_port());
    CHECK(kbd_input_bridge()->packets == 9u && kbd_input_bridge()->bad_frame == 0u && kbd_input_bridge()->seq_gaps == 0u, "bridge: 9 packets, no bad frame, no gap (%u packets)", kbd_input_bridge()->packets);
    CHECK(usbh_state.ptr.pt[PT_MOUNT] == 1u && usbh_state.ptr.pt[PT_UNMOUNT] == 1u && usbh_state.ptr.pt[PT_FLOOR] == 1u && usbh_state.ptr.pt[PT_FR] == 3u
          && usbh_state.ptr.pt[PD_MOUNT] == 1u && usbh_state.ptr.pt[PD_UNMOUNT] == 1u && usbh_state.ptr.pt[PD_CHG] == 1u && usbh_state.ptr.pt[PT_STAT] == 0u,
          "the counters count PUBLISHED frames: mount 1, unmount 1, floor 1, report frames 3, pad mount/unmount/change 1/1/1, repeat 0");
}

/* ================= a drop: the third edge group with the ring held full (N-3's bound) ============================================ */
static void drop_case_p(void)
{
    static world_t keep;
    const am_input_bridge_t *br;
    uint32_t i;

    wp_open();
    usbh_kbd_mount(0u, 0u);
    usbh_ptr_mount(SLOT_M, 0u);
    usbh_ptr_mount(SLOT_P, 0u);
    for (i = 0u; i < 400u; i++) { g_pnow += FLOOR_TICKS; usbh_ptr_tick(g_pnow); }          /* the consumer silent: the floor fills the ring, then stalls (N-3) */
    CHECK(ring_free() == 12u, "the floor stalls the ring at 12 free bytes with the consumer silent (free %u)", ring_free());
    CHECK(usbh_state.ptr.pt[PT_DEFER] > 0u && usbh_state.ptr.pt[PT_DROP] == 0u && usbh_state.ptr.pt[PD_DROP] == 0u && K.kb[KB_DROP] == 0u, "deferred, not dropped (pt_defer %u)", usbh_state.ptr.pt[PT_DEFER]);
    usbh_ptr_unmount(SLOT_P, 0u);                                                       /* edge 1: fits (free 12 -> 7) */
    usbh_kbd_unmount(0u, 0u);                                                           /* edge 2: fits (free 7 -> 2) */
    CHECK(ring_free() == 2u && usbh_state.ptr.pt[PD_UNMOUNT] == 1u && K.kb[KB_UNMOUNT] == 1u && K.kb[KB_DROP] == 0u && usbh_state.ptr.pt[PD_DROP] == 0u, "two edge groups fit in the reserve (free 2)");
    usbh_ptr_unmount(SLOT_M, 0u);                                                       /* edge 3: the DOCUMENTED LIMIT: dropped whole, counted */
    CHECK(usbh_state.ptr.pt[PT_DROP] == 1u && usbh_state.ptr.pt[PT_UNMOUNT] == 0u && ring_free() == 2u, "the THIRD edge group is dropped whole and counted (pt_drop 1, pt_unmount 0)");
    wdrain();
    usbh_ptr_mount(SLOT_M, 0u);                                                         /* a frame after the gap: the bridge sees the SEQ gap */
    wdrain();
    boundary(kbd_input_port());
    br = kbd_input_bridge();
    CHECK(br->seq_gaps >= 1u && br->bad_frame == 0u && br->bad_sync == 0u, "the dropped group is a SEQ gap for the bridge, no frame is cut (gaps %u)", br->seq_gaps);
    /* the bytes the consumer got, fed straight to the bridge, give the same events and counters */
    world_close(kbd_input_bridge(), kbd_input_port(), kbd_input_disk_menu());
    keep = WW;
    world_open_ref();
    ref_feed(g_fed, g_fed_n < sizeof g_fed ? g_fed_n : sizeof g_fed);
    boundary(&rport);
    world_close(&rb, &rport, &rmenu);
    CHECK(WR.nev == keep.nev && memcmp(WR.ev, keep.ev, keep.nev * sizeof keep.ev[0]) == 0 && WR.seq_gaps == keep.seq_gaps && WR.packets == keep.packets,
          "the drop case: the consumed bytes fed straight to am_input_bridge_byte give the same events and counters (%u packets, %u gaps)", WR.packets, WR.seq_gaps);
}

int main(void)
{
    unsigned s;
    uint32_t seed;
    int f0;

    printf("=== R0574 T-WIRE-P: the wire against the UART path, mouse and pad (reference: the units in the RP2040's order + am_input_bridge_byte direct) ===\n");
    f0 = fails; golden_p();
    printf("  [%s] the frames of a scripted mouse+pad stream are the typed golden, on the units and across the wire\n", fails > f0 ? "FAIL" : "PASS");
    for (s = 0u; s < sizeof PSC / sizeof PSC[0]; s++) {
        f0 = fails;
        pair(PSC[s].name, PSC[s].s, 0, 1);
        printf("  [%s] scenario %s: identical bytes, events, counters, records\n", fails > f0 ? "FAIL" : "PASS", PSC[s].name);
    }
    /* one SEQ sequence for three families: the stream of the three-family scenario has every SEQ consecutive (no gap) and the frames of each family in it */
    f0 = fails;
    pair("three_families", sp_three, 0, 0);
    CHECK(WW.seq_gaps == 0u && WW.bad_frame == 0u && WW.nstream % 5u == 0u, "three families, one SEQ sequence: no gap, whole frames (%u bytes)", WW.nstream);
    {
        uint32_t i, kb = 0u, mo = 0u, pa = 0u;
        for (i = 0u; i + 5u <= g_fed_n; i += 5u) {
            uint8_t t = g_fed[i + 2u];
            CHECK(g_fed[i + 1u] == (uint8_t)(i / 5u), "frame %u carries SEQ %u (one stream, consecutive)", i / 5u, (uint8_t)(i / 5u));
            if (t == AM_PKT_MAKE || t == AM_PKT_BREAK || t == AM_PKT_STATUS) kb++;
            else if (t == AM_PKT_PTR_DX || t == AM_PKT_PTR_DY || t == AM_PKT_PTR_BTN || (t == AM_PKT_DEV_STATUS && !(g_fed[i + 3u] & AM_PKT_DEV_SWITCH))) mo++;
            else if (t == AM_PKT_SW_STATE || t == AM_PKT_DEV_STATUS) pa++;
        }
        CHECK(kb > 0u && mo > 0u && pa > 0u, "the stream carries all three families (keyboard %u, mouse %u, pad %u frames)", kb, mo, pa);
    }
    printf("  [%s] three families, one SEQ stream\n", fails > f0 ? "FAIL" : "PASS");
    f0 = fails; drop_case_p();
    printf("  [%s] a drop: the third edge group with the ring held full; the bridge sees the gap; the guest resyncs\n", fails > f0 ? "FAIL" : "PASS");
    /* random reports, random poll timing */
    f0 = fails;
    {
        uint32_t bad = 0u, npk = 0u;
        for (seed = 1u; seed <= 150u; seed++) {
            static pstep_t rs[1200];
            uint32_t i, n = 0u, j;
            int km = 0, mm = 0, pm = 0;
            const world_t *wa = &WR, *wb = &WW;
            int ok;
            g_rng = seed * 2246822519u + 11u;
            for (i = 0u; i < 300u; i++) {
                uint32_t r = rnd() % 100u;
                pstep_t st; memset(&st, 0, sizeof st);
                if (r < 8u) { st.op = km ? P_KUNMOUNT : P_KMOUNT; km = !km; }
                else if (r < 16u) { st.op = mm ? P_MUNMOUNT : P_MMOUNT; mm = !mm; }
                else if (r < 24u) { st.op = pm ? P_PUNMOUNT : P_PMOUNT; pm = !pm; }
                else if (r < 44u && !km) { st.op = P_KMOUNT; km = 1; }
                else if (r < 44u) { st.op = P_KREP; st.len = 8u; if (rnd() % 3u == 0u) st.r[2] = (uint8_t)(0x04u + rnd() % 30u); if (rnd() % 40u == 0u) st.r[2] = 0x45u; }
                else if (r < 64u) { st.op = P_MREP; st.len = (uint8_t)(3u + rnd() % 3u); st.r[0] = (uint8_t)(rnd() % 8u); st.r[1] = (uint8_t)rnd(); st.r[2] = (uint8_t)rnd(); st.r[3] = (uint8_t)rnd(); st.r[4] = (uint8_t)rnd(); if (rnd() % 4u == 0u) st.len = (uint8_t)(rnd() % 3u); }
                else if (r < 82u) { st.op = P_PREP; st.len = (rnd() % 10u == 0u) ? (uint8_t)(1u + rnd() % 8u) : 9u; st.r[0] = (uint8_t)(rnd() % 4u); st.r[2] = (rnd() % 3u == 0u) ? (uint8_t)(rnd() % 9u) : 0x0Fu; for (j = 3u; j < 7u; j++) st.r[j] = (rnd() % 3u == 0u) ? (uint8_t)rnd() : 0x80u; }
                else if (r < 92u) { st.op = P_TICK; st.n = 1u + rnd() % 40u; }
                else if (r < 96u) st.op = P_BOUNDARY;
                else st.op = P_LOSE;
                rs[n++] = st;
            }
            rs[n++].op = P_END;
            pair("random", rs, 1, 0);
            ok = wa->nev == wb->nev && memcmp(wa->ev, wb->ev, wa->nev * sizeof wa->ev[0]) == 0 && wa->packets == wb->packets && wa->seq_gaps == wb->seq_gaps
                 && wa->bad_frame == wb->bad_frame && wa->bad_sync == wb->bad_sync && wa->host == wb->host && memcmp(wa->held, wb->held, 16) == 0 && wa->present == wb->present
                 && wa->nrec == wb->nrec && memcmp(wa->rec, wb->rec, wa->nrec * sizeof wa->rec[0]) == 0 && wa->fold == wb->fold
                 && wa->nstream == g_fed_n && memcmp(wa->stream, g_fed, g_fed_n) == 0
                 && wa->menu_opens == wb->menu_opens && wa->menu_withheld == wb->menu_withheld && wa->menu_state == wb->menu_state && wa->refused == wb->refused;
            if (!ok) { bad++; if (bad < 4u) printf("    seed %u differs (events %u/%u, packets %u/%u, stream %u/%u)\n", seed, wa->nev, wb->nev, wa->packets, wb->packets, wa->nstream, g_fed_n); }
            npk += wa->packets;
        }
        CHECK(bad == 0u, "150 random sequences of the three families (300 steps each, random poll timing, lost frames, mounts, F12): %u differ; %u packets in all", bad, npk);
    }
    printf("  [%s] random scripted sequences: the chunking of the stream is invisible\n", fails > f0 ? "FAIL" : "PASS");
    printf("T-WIRE-P: %d checks, %d PASS, %d FAIL\n[%s] T-WIRE-P\n", passes + fails, passes, fails, fails ? "FAIL" : "PASS");
    return fails ? 1 : 0;
}
