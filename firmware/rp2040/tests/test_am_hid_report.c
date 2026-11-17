/*
 * test_am_hid_report.c - host acceptance for the HID boot report ->
 * Amiga key edge conversion (am_hid_report.c).
 *
 * This is the logic R0424 shipped as comments inside main.c, where
 * nothing could reach it. Moved into its own module, it is testable
 * exactly like the state machine and the packetizer, and these are the
 * cases that matter: the SET-to-EDGE conversion itself, the Ctrl fold
 * the Amiga's single Ctrl key forces, the rollover report that must not
 * be mistaken for "everything released", and the chord ordering that
 * Ctrl-Amiga-Amiga depends on.
 *
 * No hardware, no TinyUSB, no SDK.
 */
#include "am_hid_report.h"
#include "am_keymap.h"
#include <stdio.h>
#include <string.h>

static int g_failures = 0;
#define CHECK(cond, msg) do { \
    if (cond) { printf("  [PASS] %s\n", msg); } \
    else { printf("  [FAIL] %s\n", msg); g_failures++; } \
} while (0)

/* --- the recording sink ---------------------------------------------- */
typedef struct { uint8_t code; int down; } edge_t;
typedef struct { edge_t e[32]; int n; } rec_t;

static void on_key(void *ctx, uint8_t amiga_code, bool down)
{
    rec_t *r = (rec_t *)ctx;
    if (r->n < 32) { r->e[r->n].code = amiga_code; r->e[r->n].down = down ? 1 : 0; r->n++; }
}

static uint8_t g_map[256];

/* Feed one 8-byte boot report, returning what came out. */
static void feed(am_hid_report_t *st, rec_t *r,
                 uint8_t mods, uint8_t k0, uint8_t k1, uint8_t k2)
{
    uint8_t report[8];
    memset(report, 0, sizeof report);
    report[0] = mods;
    report[2] = k0; report[3] = k1; report[4] = k2;
    r->n = 0;
    am_hid_report_feed(st, report, (uint16_t)sizeof report, g_map, on_key, r, NULL);
}

/* HID usages used below (usage page 0x07). */
#define HID_A        0x04u
#define HID_B        0x05u
#define HID_CAPSLOCK 0x39u
#define HID_APPLICATION HID_USAGE_APPLICATION   /* the Menu key -> Right Amiga */

/* HID modifier bits, as MASKS. */
#define M_LCTRL  0x01u
#define M_LSHIFT 0x02u
#define M_LGUI   0x08u
#define M_RCTRL  0x10u
#define M_RGUI   0x80u

int main(void)
{
    am_hid_report_t st;
    rec_t r;
    uint8_t a_code, b_code, caps_code;

    printf("=== R0424 (R-d) - HID boot report to Amiga key edges ===\n\n");
    am_keymap_build(g_map, AM_KEYMAP_ISO);
    a_code    = g_map[HID_A];
    b_code    = g_map[HID_B];
    caps_code = g_map[HID_CAPSLOCK];

    printf("test_the_keymap_supplies_the_codes_these_cases_rest_on\n");
    CHECK(a_code != AM_KEY_NONE && b_code != AM_KEY_NONE,
          "HID A and B both have Amiga positions");
    CHECK(caps_code == AM_KEY_CAPSLOCK,
          "HID Caps Lock maps to the Amiga's 0x62");

    printf("\ntest_a_press_is_one_make_and_a_release_is_one_break\n");
    am_hid_report_init(&st);
    feed(&st, &r, 0u, HID_A, 0u, 0u);
    CHECK(r.n == 1 && r.e[0].code == a_code && r.e[0].down == 1,
          "pressing A emits exactly one MAKE for A");
    feed(&st, &r, 0u, HID_A, 0u, 0u);
    CHECK(r.n == 0, "the SAME report again emits nothing - a held key is not a repeat");
    feed(&st, &r, 0u, 0u, 0u, 0u);
    CHECK(r.n == 1 && r.e[0].code == a_code && r.e[0].down == 0,
          "releasing A emits exactly one BREAK for A");

    printf("\ntest_the_first_report_ever_seen_is_diffed_against_nothing_held\n");
    am_hid_report_init(&st);
    feed(&st, &r, 0u, HID_A, HID_B, 0u);
    CHECK(r.n == 2, "two keys already down in the first report emit two MAKEs");

    printf("\ntest_key_order_inside_the_report_is_not_significant\n");
    am_hid_report_init(&st);
    feed(&st, &r, 0u, HID_A, HID_B, 0u);
    feed(&st, &r, 0u, HID_B, HID_A, 0u);
    CHECK(r.n == 0,
          "*** the same two keys in the opposite slots is NOT four edges - "
          "the boot report carries a SET, and slot order is meaningless "
          "(HID 1.11 Appendix B.1). A positional diff would storm here");

    printf("\ntest_releases_are_emitted_before_presses\n");
    am_hid_report_init(&st);
    feed(&st, &r, 0u, HID_A, 0u, 0u);
    feed(&st, &r, 0u, HID_B, 0u, 0u);
    CHECK(r.n == 2 && r.e[0].code == a_code && r.e[0].down == 0
                   && r.e[1].code == b_code && r.e[1].down == 1,
          "swapping A for B releases A first, then presses B");

    printf("\ntest_the_two_hid_ctrl_bits_fold_onto_the_amiga_single_ctrl\n");
    am_hid_report_init(&st);
    feed(&st, &r, M_LCTRL, 0u, 0u, 0u);
    CHECK(r.n == 1 && r.e[0].code == AM_MOD_CTRL && r.e[0].down == 1,
          "Left Ctrl down is one Ctrl MAKE");
    feed(&st, &r, (uint8_t)(M_LCTRL | M_RCTRL), 0u, 0u, 0u);
    CHECK(r.n == 0, "adding Right Ctrl while Left is held emits NOTHING - one Amiga Ctrl");
    feed(&st, &r, M_RCTRL, 0u, 0u, 0u);
    CHECK(r.n == 0,
          "*** releasing Left while Right is still held emits NOTHING. "
          "Diffing the two bits separately would send a Ctrl BREAK while "
          "the user is still holding Ctrl");
    feed(&st, &r, 0u, 0u, 0u, 0u);
    CHECK(r.n == 1 && r.e[0].code == AM_MOD_CTRL && r.e[0].down == 0,
          "releasing the last Ctrl bit is the one Ctrl BREAK");

    printf("\ntest_the_qualifier_is_pressed_before_its_key_and_released_after\n");
    am_hid_report_init(&st);
    feed(&st, &r, M_LSHIFT, HID_A, 0u, 0u);
    CHECK(r.n == 2 && r.e[0].code == AM_MOD_LSHIFT && r.e[0].down == 1
                   && r.e[1].code == a_code && r.e[1].down == 1,
          "Shift+A in one report emits Shift MAKE then A MAKE, in that order");
    feed(&st, &r, 0u, 0u, 0u, 0u);
    CHECK(r.n == 2 && r.e[0].code == a_code && r.e[0].down == 0
                   && r.e[1].code == AM_MOD_LSHIFT && r.e[1].down == 0,
          "releasing both emits A BREAK then Shift BREAK - the qualifier outlives its key");

    printf("\ntest_ctrl_amiga_amiga_arrives_as_one_chord\n");
    am_hid_report_init(&st);
    feed(&st, &r, (uint8_t)(M_LCTRL | M_LGUI | M_RGUI), 0u, 0u, 0u);
    CHECK(r.n == 3, "the reset chord in one report is exactly three MAKEs");
    CHECK(r.n == 3 && r.e[0].down == 1 && r.e[1].down == 1 && r.e[2].down == 1,
          "all three are presses, none a release");
    {
        int saw_ctrl = 0, saw_l = 0, saw_r = 0, i;
        for (i = 0; i < r.n; i++) {
            if (r.e[i].code == AM_MOD_CTRL)   saw_ctrl = 1;
            if (r.e[i].code == AM_MOD_LAMIGA) saw_l = 1;
            if (r.e[i].code == AM_MOD_RAMIGA) saw_r = 1;
        }
        CHECK(saw_ctrl && saw_l && saw_r,
              "*** Ctrl, Left Amiga and Right Amiga all present - this is what "
              "am_kbd_state.c turns into the single RESET the Pi decodes");
    }

    printf("\ntest_the_chord_also_forms_when_right_amiga_comes_from_the_menu_key\n");
    /* The keyboard used for on-device validation has no right GUI key, so
     * modifier bit 7 is never set and the chord above cannot be typed on
     * it. Right Amiga arrives instead from the Application/Menu key, which
     * is an ordinary KEY SLOT - a different path through this module. */
    am_hid_report_init(&st);
    feed(&st, &r, (uint8_t)(M_LCTRL | M_LGUI), HID_APPLICATION, 0u, 0u);
    CHECK(r.n == 3, "Ctrl + Left Amiga + Menu is also exactly three MAKEs");
    {
        int saw_ctrl = 0, saw_l = 0, saw_r = 0, all_down = 1, i;
        for (i = 0; i < r.n; i++) {
            if (r.e[i].code == AM_MOD_CTRL)   saw_ctrl = 1;
            if (r.e[i].code == AM_MOD_LAMIGA) saw_l = 1;
            if (r.e[i].code == AM_MOD_RAMIGA) saw_r = 1;
            if (!r.e[i].down) all_down = 0;
        }
        CHECK(saw_ctrl && saw_l && saw_r && all_down,
              "*** the Menu key delivers Right Amiga 0x67 from a key slot, so "
              "the reset chord exists on a keyboard with no right GUI key");
    }
    CHECK(r.n == 3 && r.e[2].code == AM_MOD_RAMIGA,
          "and it arrives AFTER both modifiers - qualifiers precede the key "
          "slots they qualify, which is what makes this a chord and not a race");
    feed(&st, &r, 0u, 0u, 0u, 0u);
    CHECK(r.n == 3, "releasing all three emits three BREAKs, Menu included");

    printf("\ntest_a_rollover_report_is_not_evidence_that_keys_were_released\n");
    am_hid_report_init(&st);
    feed(&st, &r, 0u, HID_A, HID_B, 0u);
    feed(&st, &r, 0u, AM_HID_USAGE_ERR_ROLLOVER, AM_HID_USAGE_ERR_ROLLOVER,
         AM_HID_USAGE_ERR_ROLLOVER);
    CHECK(r.n == 0,
          "*** a rollover report emits NO key edges. It says 'I cannot tell "
          "you what is held', which is not the same statement as 'nothing "
          "is held' - releasing both keys here would be inventing an event");
    feed(&st, &r, 0u, HID_A, HID_B, 0u);
    CHECK(r.n == 0,
          "and the good report after it diffs against the keys still held, "
          "not against the rollover - so no phantom re-press");

    printf("\ntest_a_ctrl_release_during_a_rollover_is_still_seen\n");
    am_hid_report_init(&st);
    feed(&st, &r, M_LCTRL, HID_A, 0u, 0u);
    feed(&st, &r, 0u, AM_HID_USAGE_ERR_ROLLOVER, 0u, 0u);
    CHECK(r.n == 1 && r.e[0].code == AM_MOD_CTRL && r.e[0].down == 0,
          "the modifier byte stays trustworthy during a key jam, so Ctrl's "
          "BREAK is not lost");

    printf("\ntest_unmapped_and_reserved_usages_produce_nothing\n");
    am_hid_report_init(&st);
    feed(&st, &r, 0u, AM_HID_USAGE_ERR_POSTFAIL, AM_HID_USAGE_ERR_UNDEFINED, 0u);
    CHECK(r.n == 0, "POSTFail and ErrorUndefined are status, not keys");
    {
        unsigned u; int unmapped = -1;
        for (u = 4u; u < 256u; u++) {
            if (g_map[u] == AM_KEY_NONE) { unmapped = (int)u; break; }
        }
        am_hid_report_init(&st);
        feed(&st, &r, 0u, (uint8_t)unmapped, 0u, 0u);
        CHECK(unmapped >= 0 && r.n == 0,
              "a HID position with no Amiga equivalent emits nothing");
    }

    printf("\ntest_a_short_report_releases_what_it_no_longer_carries\n");
    am_hid_report_init(&st);
    feed(&st, &r, 0u, HID_A, 0u, 0u);
    {
        uint8_t shortr[3];
        shortr[0] = 0u; shortr[1] = 0u; shortr[2] = 0u;
        r.n = 0;
        am_hid_report_feed(&st, shortr, (uint16_t)sizeof shortr, g_map, on_key, &r, NULL);
        CHECK(r.n == 1 && r.e[0].code == a_code && r.e[0].down == 0,
              "a truncated report releases A rather than leaving it held forever");
    }

    printf("\ntest_null_arguments_are_refused_without_crashing\n");
    am_hid_report_init(&st);
    r.n = 0;
    am_hid_report_feed(&st, NULL, 8u, g_map, on_key, &r, NULL);
    am_hid_report_feed(NULL, (const uint8_t *)"\0\0\0\0\0\0\0", 8u, g_map, on_key, &r, NULL);
    am_hid_report_feed(&st, (const uint8_t *)"\0\0\0\0\0\0\0", 0u, g_map, on_key, &r, NULL);
    CHECK(r.n == 0, "NULL report, NULL state and zero length are all no-ops");

    printf("\n=== RESULT: %s ===\n",
           g_failures == 0 ? "ALL CHECKS PASSED" : "FAILURES PRESENT");
    return g_failures == 0 ? 0 : 1;
}
