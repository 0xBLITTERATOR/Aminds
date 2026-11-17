/*
 * test_rp2040_firmware.c - R0424 (R-d) host acceptance.
 *
 * The full R-d -> R-c loop through the FROZEN contract: the RP2040
 * keyboard state machine and packetizer produce bytes, and the Pi
 * decoder (src/hal/am_input_bridge.c, R-c) consumes them. If the two
 * codebases disagreed on the framing this would break; it does not,
 * because both use include/aminds/am_packet.h verbatim. No hardware.
 */
#include "am_kbd_state.h"
#include "am_packetizer.h"
#include "am_hid_report.h"
#include "am_mouse_report.h"
#include "am_hid_mount.h"
#include "am_hid_descriptor.h"
#include "am_pad_report.h"
#include "am_keymap.h"
#include "aminds/am_input_bridge.h"
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
#define CHECK(cond, msg) do { \
    if (cond) { printf("  [PASS] %s\n", msg); } \
    else { printf("  [FAIL] %s\n", msg); g_failures++; } \
} while (0)

/* --- the loop: state machine -> packetizer -> byte stream -> decoder - */
typedef struct { uint8_t kind, code; } rec_t;
typedef struct {
    am_packetizer_t   pk;
    am_input_bridge_t br;
    rec_t ev[128]; int n;
    int total;      /* unbounded event count, for long streams */
    /* R0473: the pointing family, decoded on the SAME bridge and the
     * same SEQ stream - which is the property test_shared_seq checks. */
    rec_t pev[128]; int pn;
    /* RUNNING SUMS, for streams longer than the 128-entry recorder. The
     * keyboard half already had `total` for exactly this and said so;
     * the first draft of these tests ignored it and two CPI cases failed
     * by TRUNCATION, not by arithmetic - the code was right and the
     * instrument was too small. */
    long psum_dx, psum_dy; int pcount;
    am_mouse_report_t mouse;
} loop_t;
#define REC_RESET 0xFEu

static void dec_event(void *ctx, am_kbd_event_t ev) {
    loop_t *L = (loop_t *)ctx;
    L->total++;
    if (L->n < 128) { L->ev[L->n].kind = (uint8_t)ev.kind; L->ev[L->n].code = ev.code; L->n++; }
}
static void dec_reset(void *ctx) {
    loop_t *L = (loop_t *)ctx;
    if (L->n < 128) { L->ev[L->n].kind = REC_RESET; L->ev[L->n].code = 0; L->n++; }
}
static void dec_pointing(void *ctx, am_pointing_event_t ev) {
    loop_t *L = (loop_t *)ctx;
    L->pcount++;
    if (ev.kind == AM_PTR_EV_DX) L->psum_dx += (int8_t)ev.arg;
    if (ev.kind == AM_PTR_EV_DY) L->psum_dy += (int8_t)ev.arg;
    if (L->pn < 128) { L->pev[L->pn].kind = (uint8_t)ev.kind; L->pev[L->pn].code = ev.arg; L->pn++; }
}
/* the packetizer's byte sink feeds the decoder directly */
static void tx_to_decoder(void *ctx, uint8_t byte) {
    loop_t *L = (loop_t *)ctx;
    am_input_bridge_byte(&L->br, byte);
}
/* the state machine's emit sink hands events to the packetizer */
static void st_emit(void *ctx, am_kbd_out_t out) {
    loop_t *L = (loop_t *)ctx;
    am_packetizer_send(&L->pk, out);
}

static am_kbd_mcu_t g_mcu;

static void loop_init(loop_t *L) {
    memset(L, 0, sizeof(*L));
    am_packetizer_init(&L->pk, tx_to_decoder, L);
    am_input_bridge_init(&L->br, dec_event, dec_reset, dec_pointing, (am_input_on_host_fn)0, L);
    am_kbd_mcu_init(&g_mcu, st_emit, L);
    am_mouse_report_init(&L->mouse);
}

/* R0473: the converter's out sink, framed by the SAME packetizer and so
 * sharing the SAME SEQ counter as the keyboard - which is exactly what
 * the Pi's family-independent gap rule assumes. */
static void mouse_emit(void *ctx, uint8_t type, uint8_t arg) {
    loop_t *L = (loop_t *)ctx;
    am_kbd_out_t out; out.type = type; out.arg = arg;
    am_packetizer_send(&L->pk, out);
}
static void feed_mouse(loop_t *L, const uint8_t *rep, uint16_t len) {
    am_mouse_report_feed(&L->mouse, rep, len, mouse_emit, L);
}

/* ------------------------------------------------------------------ */

static void test_key_roundtrip(void) {
    loop_t L; loop_init(&L);
    printf("a keystroke crosses R-d -> R-c intact:\n");
    am_kbd_mcu_key(&g_mcu, 0x35u, true);
    am_kbd_mcu_key(&g_mcu, 0x35u, false);
    CHECK(L.n == 2 && L.ev[0].kind == AM_KBD_EV_MAKE && L.ev[0].code == 0x35u
          && L.ev[1].kind == AM_KBD_EV_BREAK && L.ev[1].code == 0x35u,
          "MAKE 0x35 then BREAK 0x35 arrive at the Pi decoder");
}

static void test_caps_lock_locking(void) {
    loop_t L; loop_init(&L);
    printf("Caps Lock LOCKING is owned keyboard-side (node0175):\n");
    /* first physical press: lock ON -> MAKE; release: nothing */
    am_kbd_mcu_key(&g_mcu, AM_KEY_CAPS_LOCK, true);
    am_kbd_mcu_key(&g_mcu, AM_KEY_CAPS_LOCK, false);
    CHECK(L.n == 1 && L.ev[0].kind == AM_KBD_EV_MAKE && L.ev[0].code == 0x62u,
          "pressing Caps Lock ON transmits MAKE 0x62; the release transmits nothing");
    /* second physical press: lock OFF -> BREAK; release: nothing */
    am_kbd_mcu_key(&g_mcu, AM_KEY_CAPS_LOCK, true);
    am_kbd_mcu_key(&g_mcu, AM_KEY_CAPS_LOCK, false);
    CHECK(L.n == 2 && L.ev[1].kind == AM_KBD_EV_BREAK && L.ev[1].code == 0x62u,
          "pressing it again OFF transmits BREAK 0x62 - the up/down bit carries the lock");
}

static void test_reset_combo(void) {
    loop_t L; loop_init(&L);
    printf("Ctrl-Left-Amiga-Right-Amiga -> exactly one RESET (D3.6):\n");
    am_kbd_mcu_key(&g_mcu, AM_KEY_CTRL, true);
    am_kbd_mcu_key(&g_mcu, AM_KEY_LEFT_AMIGA, true);
    int before_reset = L.n;
    am_kbd_mcu_key(&g_mcu, AM_KEY_RIGHT_AMIGA, true);   /* completes the combo */
    /* find the RESET in the stream */
    int resets = 0;
    for (int i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 1, "the third qualifier completes the combo and emits one RESET");
    (void)before_reset;
    /* Non-qualifier traffic while the combo is held does not touch the
     * reset path at all (it never enters the qualifier branch). */
    am_kbd_mcu_key(&g_mcu, 0x20u, true);         /* another key, combo still held */
    am_kbd_mcu_key(&g_mcu, 0x20u, false);
    resets = 0;
    for (int i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 1, "non-qualifier traffic never enters the reset path (no re-fire)");
    /* ANTI-STORM, the case that actually exercises the one-RESET LATCH:
     * a DUPLICATE qualifier down-edge while all three are already held
     * (HID can repeat a held modifier across reports). This re-enters
     * the qualifier branch with combo_held still 0x07; only reset_sent
     * stops a second RESET. Removing the latch (reset_sent=true) storms
     * here - this is the regression guard for that mutation (Gate 2
     * R0424, Condition 2). */
    am_kbd_mcu_key(&g_mcu, AM_KEY_CTRL, true);   /* Ctrl DOWN again, still held */
    resets = 0;
    for (int i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 1, "a duplicate qualifier down-edge with all three held does NOT re-fire (latch holds)");
    /* releasing a qualifier RE-ARMS: a fresh full combo fires again */
    am_kbd_mcu_key(&g_mcu, AM_KEY_RIGHT_AMIGA, false);
    am_kbd_mcu_key(&g_mcu, AM_KEY_RIGHT_AMIGA, true);   /* re-completes */
    resets = 0;
    for (int i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 2, "releasing and re-pressing a qualifier re-arms and fires a fresh RESET");
    /* the qualifiers also transmit as ordinary keys */
    int ctrl_makes = 0;
    for (int i = 0; i < L.n; i++)
        if (L.ev[i].kind == AM_KBD_EV_MAKE && L.ev[i].code == AM_KEY_CTRL) ctrl_makes++;
    CHECK(ctrl_makes >= 1, "Ctrl still transmits as an ordinary MAKE - usable as a normal key");
}

/*
 * THE DEFECT THIS CASE EXISTS FOR (2026-09-03, on-device validation).
 *
 * test_reset_combo above injects AM_KEY_RIGHT_AMIGA straight into the
 * state machine, so it proves the LATCH but assumes an event the real
 * hardware may never produce. On Francesco's keyboard it never did: the
 * block right of the space bar is AltGr, Fn, Menu, Ctrl - there is no
 * right GUI key, HID modifier bit 7 is never set, and the reset combo
 * was physically unreachable while every host test stayed green. Ctrl
 * and Left Amiga arrived; the RESET packet never did.
 *
 * This case therefore drives the WHOLE chain from the bytes a USB
 * keyboard actually sends: HID boot report -> am_hid_report (edges) ->
 * am_keymap (HID position -> Amiga raw) -> am_kbd_state -> packetizer ->
 * the Pi decoder. Right Amiga arrives from the Application/Menu key in a
 * KEY SLOT, not from the modifier byte, which is the only way this
 * keyboard can produce it.
 */
static void feed_report(am_hid_report_t *st, const uint8_t *map,
                        am_hid_key_fn on_key, void *ctx,
                        uint8_t mods, uint8_t k0, uint8_t k1)
{
    uint8_t report[8];
    memset(report, 0, sizeof report);
    report[0] = mods;
    report[2] = k0; report[3] = k1;
    am_hid_report_feed(st, report, (uint16_t)sizeof report, map, on_key, ctx, NULL);
}

static void hid_edge(void *ctx, uint8_t amiga_code, bool down) {
    (void)ctx;
    am_kbd_mcu_key(&g_mcu, amiga_code, down);
}

static void test_reset_combo_from_a_keyboard_without_a_right_gui_key(void) {
    loop_t L; loop_init(&L);
    am_hid_report_t st;
    uint8_t map[256];
    int resets, i;
    /* HID modifier masks: Left Ctrl, Left GUI. Right GUI (0x80) is never
     * set - this keyboard has no such key. */
    const uint8_t M_LCTRL = 0x01u, M_LGUI = 0x08u;

    printf("the reset combo on a keyboard with NO right GUI key:\n");
    am_keymap_build(map, AM_KEYMAP_ISO);
    CHECK(map[HID_USAGE_APPLICATION] == AM_MOD_RAMIGA,
          "the Menu/Application key carries Right Amiga (0x67) in the keymap");

    am_hid_report_init(&st);
    feed_report(&st, map, hid_edge, &L, M_LCTRL, 0u, 0u);
    feed_report(&st, map, hid_edge, &L, (uint8_t)(M_LCTRL | M_LGUI), 0u, 0u);
    resets = 0;
    for (i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 0, "Ctrl and Left Amiga alone do not reset");

    /* Menu pressed: the third qualifier, from a key slot. */
    feed_report(&st, map, hid_edge, &L,
                (uint8_t)(M_LCTRL | M_LGUI), HID_USAGE_APPLICATION, 0u);
    resets = 0;
    for (i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 1,
          "*** Ctrl + Left Amiga + Menu completes the combo and the Pi decodes "
          "exactly one RESET - the combo this keyboard could not reach before");

    /* Everything released: no second RESET, and the qualifiers break. */
    feed_report(&st, map, hid_edge, &L, 0u, 0u, 0u);
    resets = 0;
    for (i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 1, "releasing the combo emits no further RESET");
    {
        int broke_ramiga = 0;
        for (i = 0; i < L.n; i++)
            if (L.ev[i].kind == AM_KBD_EV_BREAK && L.ev[i].code == AM_MOD_RAMIGA)
                broke_ramiga = 1;
        CHECK(broke_ramiga,
              "and Right Amiga breaks like any other key - the Menu key is an "
              "ordinary Amiga key, not a special combo trigger");
    }

    /* Re-arm: pressing Menu again with the other two still held fires once more. */
    feed_report(&st, map, hid_edge, &L, (uint8_t)(M_LCTRL | M_LGUI), 0u, 0u);
    feed_report(&st, map, hid_edge, &L,
                (uint8_t)(M_LCTRL | M_LGUI), HID_USAGE_APPLICATION, 0u);
    resets = 0;
    for (i = 0; i < L.n; i++) if (L.ev[i].kind == REC_RESET) resets++;
    CHECK(resets == 2, "re-pressing Menu with the other two held re-arms and fires again");
}

static void test_status_and_seq(void) {
    loop_t L; loop_init(&L);
    printf("STATUS bring-up, and SEQ survives a long stream + wrap:\n");
    am_kbd_mcu_attached(&g_mcu);
    CHECK(L.n == 1 && L.ev[0].kind == AM_KBD_EV_STATUS && L.ev[0].code == AM_PKT_STATUS_ATTACHED,
          "attach emits STATUS attached, the RP2040's first packet");
    /* 300 keystrokes: SEQ wraps 256, and the decoder sees NO false gaps
     * (a false gap would inject spurious BREAKs / release-alls). */
    L.n = 0; L.total = 0;
    for (int i = 0; i < 300; i++) {
        am_kbd_mcu_key(&g_mcu, 0x20u, true);
        am_kbd_mcu_key(&g_mcu, 0x20u, false);
    }
    CHECK(L.br.seq_gaps == 0u, "600 packets across a SEQ wrap: the decoder saw no false gap");
    CHECK(L.total == 600, "and all 600 events arrived (SEQ wraps 0xFF->0x00 cleanly)");
}

static void test_detached(void) {
    loop_t L; loop_init(&L);
    printf("detach reaches the decoder as STATUS detached:\n");
    am_kbd_mcu_key(&g_mcu, 0x40u, true);       /* hold a key */
    L.n = 0;
    am_kbd_mcu_detached(&g_mcu);
    /* the decoder's own detach handling release-alls; here we assert the
     * STATUS detached crossed. */
    int saw_detached = 0;
    for (int i = 0; i < L.n; i++)
        if (L.ev[i].kind == AM_KBD_EV_STATUS && L.ev[i].code == AM_PKT_STATUS_DETACHED) saw_detached = 1;
    CHECK(saw_detached, "STATUS detached crosses to the Pi, which then releases held keys");
}


/* ------------------------------------------------------------------ */
/* R0473: the pointing family, end to end through the Pi's decoder     */
/* ------------------------------------------------------------------ */
static void test_mouse_roundtrip(void) {
    static loop_t L; loop_init(&L);
    printf("R0473: a boot mouse report reaches the Pi as pointing events:\n");
    { const uint8_t rep[3] = { 0x00u, 20u, 0u };   /* 20 counts right */
      feed_mouse(&L, rep, 3); }
    CHECK(L.pn >= 1 && L.pev[0].kind == AM_PTR_EV_BTN && L.pev[0].code == 0u,
          "the FIRST report states its button word even when nothing is held - "
          "without that the Pi would be inferring rather than told");
    { int i, dx = 0;
      for (i = 0; i < L.pn; i++) if (L.pev[i].kind == AM_PTR_EV_DX) dx = (int8_t)L.pev[i].code;
      CHECK(dx == 4, "20 device counts at 1000 CPI become 4 Amiga counts "
                     "(20 * 200 / 1000) - decoded by the Pi's own bridge, not by the test"); }
    CHECK(L.n == 0, "and NOTHING reached the keyboard sinks - the two families "
                    "share a bridge, not a state");
}

static void test_short_and_long_reports(void) {
    static loop_t L; loop_init(&L);
    printf("R0473: 3-, 4- and 5-byte reports:\n");
    { const uint8_t three[3] = { 0x01u, 10u, 0u };  feed_mouse(&L, three, 3); }
    CHECK(L.pn >= 1, "a THREE-byte report is honoured - a parser demanding five "
                     "would silently drop most cheap mice");
    { int before = L.pn;
      const uint8_t five[5] = { 0x01u, 0u, 0u, 99u, 99u };   /* wheel+pan only */
      feed_mouse(&L, five, 5);
      CHECK(L.pn == before, "wheel and pan change NOTHING - the OCS port has no "
                            "scroll axis, so they are read past and discarded"); }
    { int before = L.pn;
      const uint8_t two[2] = { 0x00u, 5u };
      feed_mouse(&L, two, 2);
      CHECK(L.pn == before, "a TWO-byte report is ignored entirely - half a "
                            "sample is worse than none"); }
}

static void test_buttons_are_edges_and_come_first(void) {
    static loop_t L; loop_init(&L);
    printf("R0473: buttons are edges, and precede the motion of their report:\n");
    { const uint8_t a[3] = { 0x00u, 0u, 0u }; feed_mouse(&L, a, 3); }
    { int before = L.pn; const uint8_t b[3] = { 0x00u, 10u, 0u }; feed_mouse(&L, b, 3);
      { int i, btn = 0; for (i = before; i < L.pn; i++) if (L.pev[i].kind == AM_PTR_EV_BTN) btn = 1;
        CHECK(!btn, "an unchanged button word is NOT resent"); } }
    { int before = L.pn; const uint8_t c[3] = { 0x01u, 10u, 0u }; feed_mouse(&L, c, 3);
      CHECK(L.pn > before && L.pev[before].kind == AM_PTR_EV_BTN,
            "a changed one is sent, and BEFORE the motion of the same report - a "
            "click is a state at a position, so the state goes first"); }
    { const uint8_t d[3] = { 0x07u, 0u, 0u }; feed_mouse(&L, d, 3);
      CHECK(L.pev[L.pn-1].kind == AM_PTR_EV_BTN && L.pev[L.pn-1].code == 0x07u,
            "left, right and middle map straight through to bits 0, 1 and 2"); }
}

static void test_cpi_residual_and_scaling(void) {
    static loop_t L; loop_init(&L);
    int i, total;
    printf("R0473: the CPI conversion, its residual and its scaling:\n");

    for (i = 0; i < 1000; i++) {
        const uint8_t rep[3] = { 0x00u, 1u, 0u };    /* one count at a time */
        feed_mouse(&L, rep, 3);
    }
    total = (int)L.psum_dx;      /* the RUNNING sum; 200 events exceed the recorder */
    CHECK(total == 200, "1000 single counts at 1000 CPI deliver exactly 200 Amiga "
                        "counts - one inch, with NO DRIFT: the residual is what "
                        "makes slow motion work at all, since one count is 0.2 "
                        "Amiga counts and would otherwise truncate to zero");

    { static loop_t M; loop_init(&M); M.mouse.cpi = 400u;
      for (i = 0; i < 400; i++) { const uint8_t rep[3] = { 0x00u, 1u, 0u }; feed_mouse(&M, rep, 3); }
      CHECK((int)M.psum_dx == 200, "an inch at 400 CPI is also 200 Amiga counts - the "
                          "scale follows the device, which is the factor-of-200 defect "
                          "the fifth blind Gate 2 caught, made impossible to repeat"); }
    { static loop_t H; loop_init(&H); H.mouse.cpi = 1600u;
      for (i = 0; i < 1600; i++) { const uint8_t rep[3] = { 0x00u, 1u, 0u }; feed_mouse(&H, rep, 3); }
      CHECK((int)H.psum_dx == 200, "and an inch at 1600 CPI is 200 as well - three "
                          "resolutions, one inch, one answer"); }
}

static void test_anti_windup(void) {
    static loop_t L; loop_init(&L);
    int i;
    printf("R0473: the anti-windup cap:\n");
    for (i = 0; i < 200; i++) { const uint8_t rep[3] = { 0x00u, 127u, 0u }; feed_mouse(&L, rep, 3); }
    CHECK(L.mouse.acc_x <= 4 * 127 * (int32_t)L.mouse.cpi,
          "the residual never exceeds 4 * 127 * cpi - an unbounded accumulator is "
          "windup, and the pointer would coast after the hand stopped");
    CHECK(L.mouse.acc_x >= 0, "and it is not driven negative by the clamp");
}

static void test_mouse_unplug_does_not_touch_the_keyboard(void) {
    am_hid_mount_t kbd, mouse;
    printf("R0473: THE HAZARD - a mouse unplug must not release a held key:\n");
    am_hid_mount_init(&kbd);
    am_hid_mount_init(&mouse);
    CHECK(am_hid_mount_add(&kbd, 1u, 0u), "a keyboard interface gives the keyboard's attach edge");
    CHECK(am_hid_mount_add(&mouse, 2u, 0u), "a mouse interface gives the MOUSE's attach edge");
    CHECK(am_hid_mount_remove(&mouse, 2u, 0u),
          "unplugging the mouse gives the mouse's detach edge");
    CHECK(am_hid_mount_count(&kbd) == 1u,
          "and the KEYBOARD is still present - which is the whole reason the two "
          "use separate instances. One shared tracker would have made this unplug "
          "emit the keyboard's STATUS detached, and the Pi releases every held key "
          "on that: the R0424 defect, reintroduced");
}


/* ------------------------------------------------------------------ */
/* R0472: the descriptor walk and the pad extractor                    */
/* ------------------------------------------------------------------ */

/* A minimal gamepad: two buttons, six bits of padding, a 4-bit hat.
 * Every prefix byte below was built from the item encoding and checked
 * against the RI_* constants, not copied from an example. */
static const uint8_t k_pad_desc[] = {
    0x05, 0x01,             /* Usage Page (Generic Desktop)      */
    0x09, 0x05,             /* Usage (Gamepad)                   */
    0xA1, 0x01,             /* Collection (Application)          */
    0x05, 0x09,             /*   Usage Page (Button)             */
    0x19, 0x01,             /*   Usage Minimum (1)               */
    0x29, 0x02,             /*   Usage Maximum (2)               */
    0x15, 0x00,             /*   Logical Minimum (0)             */
    0x25, 0x01,             /*   Logical Maximum (1)             */
    0x75, 0x01,             /*   Report Size (1)                 */
    0x95, 0x02,             /*   Report Count (2)                */
    0x81, 0x02,             /*   Input (Data,Var,Abs)  bits 0-1  */
    0x75, 0x06,             /*   Report Size (6)                 */
    0x95, 0x01,             /*   Report Count (1)                */
    0x81, 0x03,             /*   Input (Const)  padding, bits 2-7 */
    0x05, 0x01,             /*   Usage Page (Generic Desktop)    */
    0x09, 0x39,             /*   Usage (Hat switch)              */
    0x15, 0x00,             /*   Logical Minimum (0)             */
    0x25, 0x07,             /*   Logical Maximum (7)             */
    0x75, 0x04,             /*   Report Size (4)                 */
    0x95, 0x01,             /*   Report Count (1)                */
    0x81, 0x02,             /*   Input (Data,Var,Abs)  bits 8-11 */
    0xC0                    /* End Collection                    */
};

/* The same, with a FOUR-BYTE item (prefix 0x27, size code 3) inserted
 * before the hat. A walk that advanced by the raw size field - as the
 * SDK's own parser does - would desynchronise here and never find the
 * hat at all. That is criterion D2, and it is the defect that would
 * otherwise ship looking perfectly healthy. */
static const uint8_t k_pad_desc_4byte[] = {
    0x05, 0x01,  0x09, 0x05,  0xA1, 0x01,
    0x05, 0x09,  0x19, 0x01,  0x29, 0x02,
    0x15, 0x00,  0x25, 0x01,  0x75, 0x01,  0x95, 0x02,  0x81, 0x02,
    0x75, 0x06,  0x95, 0x01,  0x81, 0x03,
    0x27, 0xFF, 0x00, 0x00, 0x00,        /* Logical Maximum, 4 bytes */
    0x05, 0x01,  0x09, 0x39,
    0x15, 0x00,  0x25, 0x07,  0x75, 0x04,  0x95, 0x01,  0x81, 0x02,
    0xC0
};

/* A hat based at ONE, which real devices do. Assuming a zero base would
 * rotate every direction by one - criterion D5. */
static const uint8_t k_pad_desc_hat_base1[] = {
    0x05, 0x01,  0x09, 0x05,  0xA1, 0x01,
    0x05, 0x09,  0x19, 0x01,  0x29, 0x02,
    0x15, 0x00,  0x25, 0x01,  0x75, 0x01,  0x95, 0x02,  0x81, 0x02,
    0x75, 0x06,  0x95, 0x01,  0x81, 0x03,
    0x05, 0x01,  0x09, 0x39,
    0x15, 0x01,  0x25, 0x08,  0x75, 0x04,  0x95, 0x01,  0x81, 0x02,
    0xC0
};

/* A keyboard-shaped descriptor: no hat, no buttons page. Must be refused. */
static const uint8_t k_not_a_pad[] = {
    0x05, 0x01,  0x09, 0x06,  0xA1, 0x01,
    0x05, 0x07,  0x19, 0xE0,  0x29, 0xE7,
    0x15, 0x00,  0x25, 0x01,  0x75, 0x01,  0x95, 0x08,  0x81, 0x02,
    0xC0
};

static void test_pad_descriptor_walk(void) {
    am_pad_map_t m;
    printf("R0472: the descriptor walk finds the hat and two buttons:\n");
    CHECK(am_hid_descriptor_walk(k_pad_desc, (uint16_t)sizeof(k_pad_desc), &m),
          "a minimal gamepad descriptor yields a usable map");
    CHECK(m.button[0].found && m.button[0].bit_offset == 0u && m.button[0].bit_size == 1u,
          "button 1 is one bit at offset 0");
    CHECK(m.button[1].found && m.button[1].bit_offset == 1u,
          "button 2 is the next bit - descriptor ORDER, which is the declared mapping");
    CHECK(m.hat.found && m.hat.bit_offset == 8u && m.hat.bit_size == 4u,
          "the hat is four bits at offset 8 - the six padding bits were counted, "
          "which is the only way a later field's position can be known");
    CHECK(m.hat_logical_min == 0 && m.hat_logical_max == 7,
          "and its logical range is READ from the descriptor");
}

static void test_pad_four_byte_item(void) {
    am_pad_map_t m;
    printf("R0472: D2 - a four-byte item must not desynchronise the walk:\n");
    CHECK(am_hid_descriptor_walk(k_pad_desc_4byte,
                                 (uint16_t)sizeof(k_pad_desc_4byte), &m),
          "a descriptor containing a 4-byte item still yields a usable map");
    CHECK(m.hat.found && m.hat.bit_offset == 8u,
          "and the hat is STILL at offset 8 - the size field encodes 0/1/2/4, the "
          "value 3 meaning four, and a walk advancing by the raw field (as the "
          "SDK's own parser does) would have lost the rest of the descriptor here");
}

static void test_pad_hat_base_one(void) {
    am_pad_map_t m;
    uint8_t rep[2];
    printf("R0472: D5 - a hat based at 1 is not a hat based at 0:\n");
    CHECK(am_hid_descriptor_walk(k_pad_desc_hat_base1,
                                 (uint16_t)sizeof(k_pad_desc_hat_base1), &m),
          "the 1..8 hat descriptor parses");
    CHECK(m.hat_logical_min == 1 && m.hat_logical_max == 8,
          "its range is read as 1..8");
    rep[0] = 0x00u; rep[1] = 0x01u;      /* hat == 1 == its minimum == UP */
    CHECK(am_pad_report_to_sw(&m, rep, 2) == AM_SW_FORWARD,
          "hat value 1 is FORWARD, because the minimum is subtracted - assuming a "
          "zero base would have rotated every direction by one, silently and only "
          "on some devices");
}

static void test_pad_hat_geometry(void) {
    am_pad_map_t m;
    uint8_t rep[2];
    static const uint8_t expect[8] = {
        AM_SW_FORWARD,
        AM_SW_FORWARD | AM_SW_RIGHT,
        AM_SW_RIGHT,
        AM_SW_BACK | AM_SW_RIGHT,
        AM_SW_BACK,
        AM_SW_BACK | AM_SW_LEFT,
        AM_SW_LEFT,
        AM_SW_FORWARD | AM_SW_LEFT
    };
    unsigned i;
    printf("R0472: D4/D6 - the eight hat positions, and the null:\n");
    (void)am_hid_descriptor_walk(k_pad_desc, (uint16_t)sizeof(k_pad_desc), &m);
    for (i = 0u; i < 8u; i++) {
        rep[0] = 0x00u; rep[1] = (uint8_t)i;
        CHECK(am_pad_report_to_sw(&m, rep, 2) == expect[i],
              i == 1u ? "a diagonal closes BOTH switches - what a real Amiga "
                        "joystick does, and what CC-35 governs on the Pi side"
                      : "each hat position closes its switches");
    }
    rep[0] = 0x00u; rep[1] = 0x0Fu;      /* 15: outside 0..7 */
    CHECK(am_pad_report_to_sw(&m, rep, 2) == 0u,
          "a value outside the logical range closes NOTHING - the null position, "
          "which a centred pad sends constantly");
}

static void test_pad_buttons_and_short_report(void) {
    am_pad_map_t m;
    uint8_t rep[2];
    printf("R0472: D7 - buttons, and a short report:\n");
    (void)am_hid_descriptor_walk(k_pad_desc, (uint16_t)sizeof(k_pad_desc), &m);
    rep[0] = 0x01u; rep[1] = 0x0Fu;
    CHECK((am_pad_report_to_sw(&m, rep, 2) & AM_SW_BUTTON1) != 0u,
          "button 1 closes fire 1");
    rep[0] = 0x02u;
    CHECK((am_pad_report_to_sw(&m, rep, 2) & AM_SW_BUTTON2) != 0u,
          "button 2 closes fire 2");
    rep[0] = 0x03u;
    CHECK(am_pad_report_to_sw(&m, rep, 1) == (AM_SW_BUTTON1 | AM_SW_BUTTON2),
          "a ONE-byte report still yields both buttons and no direction - a field "
          "beyond the report reads as zero rather than rejecting it whole");
}

static void test_pad_refused(void) {
    am_pad_map_t m;
    printf("R0472: D3 - a device that is not a pad is refused, never guessed:\n");
    CHECK(!am_hid_descriptor_walk(k_not_a_pad, (uint16_t)sizeof(k_not_a_pad), &m),
          "a keyboard-shaped descriptor yields ok == false");
    CHECK(!m.hat.found, "with no hat invented");
    CHECK(am_pad_report_to_sw(&m, k_not_a_pad, 4) == 0u,
          "and extraction from an unusable map closes nothing - a wrong guess "
          "would move a guest's joystick on its own");
}


/* R0472, C-PAD1 as extended 2026-10-03 - the Speedlink COMPETITION PRO
 * EXTRA USB's own report descriptor, read from the kernel's sysfs
 * report_descriptor on 2026-10-03 (0079:181c). 15 buttons, a 4-bit hat
 * that the stick never moves, four 8-bit axes X Y Z Rz, two simulation
 * controls, four output reports. Its input report is 9 bytes, no report
 * id: buttons bits 0-14, pad 15, hat 16-19, const 20-23, X 24-31,
 * Y 32-39, Z, Rz, accelerator, brake. */
static const uint8_t k_competition_pro[] = {
    0x05,0x01,0x09,0x05,0xa1,0x01,0x15,0x00,0x25,0x01,0x35,0x00,0x45,0x01,0x75,0x01,
    0x95,0x0f,0x05,0x09,0x19,0x01,0x29,0x0f,0x81,0x02,0x95,0x01,0x81,0x01,0x05,0x01,
    0x25,0x07,0x46,0x3b,0x01,0x75,0x04,0x95,0x01,0x65,0x14,0x09,0x39,0x81,0x42,0x65,
    0x00,0x95,0x01,0x81,0x01,0x26,0xff,0x00,0x46,0xff,0x00,0x09,0x30,0x09,0x31,0x09,
    0x32,0x09,0x35,0x75,0x08,0x95,0x04,0x81,0x02,0x05,0x02,0x15,0x00,0x26,0xff,0x00,
    0x09,0xc4,0x09,0xc5,0x95,0x02,0x75,0x08,0x81,0x02,0x05,0x08,0x09,0x43,0x15,0x00,
    0x26,0xff,0x00,0x35,0x00,0x46,0xff,0x00,0x75,0x08,0x95,0x01,0x91,0x82,0x09,0x44,
    0x91,0x82,0x09,0x45,0x91,0x82,0x09,0x46,0x91,0x82,0xc0
};

/* An X/Y stick with NO hat, two buttons: accepted only because of the
 * extension. */
static const uint8_t k_axes_only[] = {
    0x05, 0x01,  0x09, 0x04,  0xA1, 0x01,
    0x05, 0x09,  0x19, 0x01,  0x29, 0x02,
    0x15, 0x00,  0x25, 0x01,  0x75, 0x01,  0x95, 0x02,  0x81, 0x02,
    0x75, 0x06,  0x95, 0x01,  0x81, 0x03,
    0x05, 0x01,  0x09, 0x30,  0x09, 0x31,
    0x15, 0x00,  0x26, 0xFF, 0x00,  0x75, 0x08,  0x95, 0x02,  0x81, 0x02,
    0xC0
};

/* A SIGNED analogue X/Y pair, -127..127, to pin the sign extension. */
static const uint8_t k_axes_signed[] = {
    0x05, 0x01,  0x09, 0x04,  0xA1, 0x01,
    0x05, 0x09,  0x19, 0x01,  0x29, 0x02,
    0x15, 0x00,  0x25, 0x01,  0x75, 0x01,  0x95, 0x02,  0x81, 0x02,
    0x75, 0x06,  0x95, 0x01,  0x81, 0x03,
    0x05, 0x01,  0x09, 0x30,  0x09, 0x31,
    0x15, 0x81,  0x25, 0x7F,  0x75, 0x08,  0x95, 0x02,  0x81, 0x02,
    0xC0
};

static uint8_t cp_report(uint8_t *rep, uint16_t buttons, uint8_t hat, uint8_t x, uint8_t y)
{
    rep[0] = (uint8_t)(buttons & 0xFFu);
    rep[1] = (uint8_t)((buttons >> 8) & 0x7Fu);
    rep[2] = (uint8_t)(hat & 0x0Fu);
    rep[3] = x; rep[4] = y; rep[5] = 0x80u; rep[6] = 0x80u; rep[7] = 0u; rep[8] = 0u;
    return 9u;
}

static void test_pad_competition_pro(void) {
    am_pad_map_t m;
    uint8_t rep[9];
    printf("R0472 (C-PAD1 extended): the Competition Pro's own descriptor and reports:\n");
    CHECK(am_hid_descriptor_walk(k_competition_pro, (uint16_t)sizeof(k_competition_pro), &m),
          "the real 123-byte descriptor yields a usable map");
    CHECK(m.hat.found && m.hat.bit_offset == 16u && m.hat.bit_size == 4u,
          "its hat is found at bit 16 (fifteen buttons and one padding bit counted)");
    CHECK(m.axis_x.found && m.axis_x.bit_offset == 24u && m.axis_x.bit_size == 8u
          && m.axis_y.found && m.axis_y.bit_offset == 32u,
          "X is the byte at bit 24, Y the byte at bit 32");
    CHECK(m.x_logical_min == 0 && m.x_logical_max == 255 && m.y_logical_max == 255,
          "the axes' range 0..255 is read from the descriptor (the 2-byte 0x26 item)");
    CHECK(m.button[0].bit_offset == 0u && m.button[1].bit_offset == 1u,
          "buttons 1 and 2 by descriptor order are bits 0 and 1");
    (void)cp_report(rep, 0u, 0x0Fu, 0x80u, 0x80u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == 0u,
          "stick centred (128,128), hat null: nothing closed");
    (void)cp_report(rep, 0u, 0x0Fu, 0x80u, 0x00u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == AM_SW_FORWARD, "Y at 0 is forward - as the stick sends UP");
    (void)cp_report(rep, 0u, 0x0Fu, 0x80u, 0xFFu);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == AM_SW_BACK, "Y at 255 is back");
    (void)cp_report(rep, 0u, 0x0Fu, 0x00u, 0x80u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == AM_SW_LEFT, "X at 0 is left");
    (void)cp_report(rep, 0u, 0x0Fu, 0xFFu, 0x80u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == AM_SW_RIGHT, "X at 255 is right");
    (void)cp_report(rep, 0u, 0x0Fu, 0xFFu, 0x00u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == (AM_SW_FORWARD | AM_SW_RIGHT),
          "a diagonal closes both switches, as on a real Amiga joystick");
    (void)cp_report(rep, 0x0001u, 0x0Fu, 0x80u, 0x80u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == AM_SW_BUTTON1, "button 0 is fire 1");
    (void)cp_report(rep, 0x0002u, 0x0Fu, 0x80u, 0x80u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == AM_SW_BUTTON2, "button 1 is fire 2");
    (void)cp_report(rep, 0x0018u, 0x0Fu, 0x80u, 0x80u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == 0u,
          "buttons 3 and 4 (the pad's other two) close nothing: only the first two map");
    (void)cp_report(rep, 0u, 0x02u, 0x80u, 0x80u);
    CHECK(am_pad_report_to_sw(&m, rep, 9) == AM_SW_RIGHT,
          "the hat still works on a device that has one: hat and axes are ORed");
    CHECK(am_pad_report_to_sw(&m, rep, 3) == AM_SW_RIGHT,
          "a short report that stops before X and Y closes no axis switch - absent is not a value");
}

static void test_pad_axes_threshold(void) {
    am_pad_map_t m;
    uint8_t rep[3];
    printf("R0472 (C-PAD2): the quarter-travel threshold:\n");
    CHECK(am_hid_descriptor_walk(k_axes_only, (uint16_t)sizeof(k_axes_only), &m),
          "an X/Y stick with no hat and two buttons is ACCEPTED - the extension");
    CHECK(!m.hat.found && m.axis_x.found && m.axis_y.found, "with no hat invented");
    rep[0] = 0u; rep[2] = 0x80u;
    rep[1] = 63u;  CHECK(am_pad_report_to_sw(&m, rep, 3) == AM_SW_LEFT,  "X 63 = min + 255/4 (integer 63): pushed left");
    rep[1] = 64u;  CHECK(am_pad_report_to_sw(&m, rep, 3) == 0u,          "X 64: inside the dead centre half");
    rep[1] = 191u; CHECK(am_pad_report_to_sw(&m, rep, 3) == 0u,          "X 191: still centre");
    rep[1] = 192u; CHECK(am_pad_report_to_sw(&m, rep, 3) == AM_SW_RIGHT, "X 192 = max - 63: pushed right");
    CHECK(am_hid_descriptor_walk(k_axes_signed, (uint16_t)sizeof(k_axes_signed), &m)
          && m.x_logical_min == -127 && m.x_logical_max == 127,
          "a signed -127..127 pair parses with its range");
    rep[0] = 0u; rep[2] = 0x00u;
    rep[1] = 0x81u; CHECK(am_pad_report_to_sw(&m, rep, 3) == AM_SW_LEFT,
                          "raw 0x81 is -127 after sign extension: pushed left, not right");
    rep[1] = 0x00u; CHECK(am_pad_report_to_sw(&m, rep, 3) == 0u, "0 is centre on a signed axis");
    rep[1] = 0x7Fu; CHECK(am_pad_report_to_sw(&m, rep, 3) == AM_SW_RIGHT, "127 is right");
}

static void test_pad_reaches_the_pi(void) {
    static loop_t L; loop_init(&L);
    am_pad_map_t m;
    uint8_t rep[2];
    am_kbd_out_t out;
    printf("R0472: D8 - SW_STATE crosses to the Pi through the real decoder:\n");
    (void)am_hid_descriptor_walk(k_pad_desc, (uint16_t)sizeof(k_pad_desc), &m);
    rep[0] = 0x01u; rep[1] = 0x02u;      /* button 1 + hat RIGHT */
    out.type = AM_PKT_SW_STATE;
    out.arg  = am_pad_report_to_sw(&m, rep, 2);
    am_packetizer_send(&L.pk, out);
    CHECK(L.pn == 1 && L.pev[0].kind == AM_PTR_EV_SW,
          "the Pi's own bridge decodes it as a switch-device event");
    CHECK(L.pev[0].code == (AM_SW_RIGHT | AM_SW_BUTTON1),
          "carrying right + fire 1 - the whole chain, pad descriptor to Amiga port "
          "bits, with no hardware anywhere in it");
    CHECK(L.n == 0, "and the keyboard sinks saw nothing");
}

int main(void) {
    printf("R0424 host validation: the RP2040 firmware, R-d -> R-c loop\n\n");
    test_key_roundtrip();
    test_caps_lock_locking();
    test_reset_combo();
    test_reset_combo_from_a_keyboard_without_a_right_gui_key();
    test_status_and_seq();
    test_detached();
    test_mouse_roundtrip();
    test_short_and_long_reports();
    test_buttons_are_edges_and_come_first();
    test_cpi_residual_and_scaling();
    test_anti_windup();
    test_mouse_unplug_does_not_touch_the_keyboard();
    test_pad_descriptor_walk();
    test_pad_four_byte_item();
    test_pad_hat_base_one();
    test_pad_hat_geometry();
    test_pad_buttons_and_short_report();
    test_pad_competition_pro();
    test_pad_axes_threshold();
    test_pad_refused();
    test_pad_reaches_the_pi();
    if (g_failures == 0) { printf("\nALL TESTS PASSED\n"); return 0; }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
