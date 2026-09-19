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
    am_input_bridge_init(&L->br, dec_event, dec_reset, (am_input_on_pointing_fn)0, L);
    am_kbd_mcu_init(&g_mcu, st_emit, L);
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
    am_hid_report_feed(st, report, (uint16_t)sizeof report, map, on_key, ctx);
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

int main(void) {
    printf("R0424 host validation: the RP2040 firmware, R-d -> R-c loop\n\n");
    test_key_roundtrip();
    test_caps_lock_locking();
    test_reset_combo();
    test_reset_combo_from_a_keyboard_without_a_right_gui_key();
    test_status_and_seq();
    test_detached();
    if (g_failures == 0) { printf("\nALL TESTS PASSED\n"); return 0; }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
