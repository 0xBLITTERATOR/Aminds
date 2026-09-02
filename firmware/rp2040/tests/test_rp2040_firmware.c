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
    am_input_bridge_init(&L->br, dec_event, dec_reset, L);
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
    test_status_and_seq();
    test_detached();
    if (g_failures == 0) { printf("\nALL TESTS PASSED\n"); return 0; }
    printf("\n%d FAILURE(S)\n", g_failures);
    return 1;
}
