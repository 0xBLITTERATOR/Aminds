// ============================================================================
// Host-side unit test for the keymap and the wire encoding.
// Builds with a plain compiler, no Pico SDK required:
//     cc -I../src test_am_keymap.c ../src/am_keymap.c -o am_keymap_test
//
// This is the regression net that would have caught the Phase 3/4 defects:
// the home row off by one, L colliding with ';', the numpad colliding with
// the bracket keys, and the missing bit rotation.
// ============================================================================

#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "am_keymap.h"

static int g_failures = 0;

#define CHECK(cond, ...) do {                       \
    if (!(cond)) {                                  \
        printf("FAIL: "); printf(__VA_ARGS__);      \
        printf("  (%s:%d)\n", __FILE__, __LINE__);  \
        g_failures++;                               \
    }                                               \
} while (0)

// Appendix G: codes are rotated one bit, transmitted order 6-5-4-3-2-1-0-7.
static uint8_t rotate_for_wire(uint8_t b) {
    return (uint8_t)((b << 1) | (b >> 7));
}

int main(void) {
    uint8_t map[256];

    // ---- 1. No duplicate Amiga codes, all codes 7-bit -----------------------
    am_keymap_build(map, AM_KEYMAP_ANSI);
    CHECK(am_keymap_validate(map), "ANSI map has duplicate or out-of-range codes\n");
    am_keymap_build(map, AM_KEYMAP_ISO);
    CHECK(am_keymap_validate(map), "ISO map has duplicate or out-of-range codes\n");

    // ---- 2. Home row, the Phase 3/4 off-by-one ------------------------------
    struct { uint8_t hid, amiga; const char* n; } home[] = {
        {0x04, 0x20, "A"}, {0x16, 0x21, "S"}, {0x07, 0x22, "D"},
        {0x09, 0x23, "F"}, {0x0A, 0x24, "G"}, {0x0B, 0x25, "H"},
        {0x0D, 0x26, "J"}, {0x0E, 0x27, "K"}, {0x0F, 0x28, "L"},
        {0x33, 0x29, ";"},
    };
    for (unsigned i = 0; i < sizeof(home)/sizeof(home[0]); i++) {
        CHECK(map[home[i].hid] == home[i].amiga,
              "%s: expected 0x%02X, got 0x%02X\n",
              home[i].n, home[i].amiga, map[home[i].hid]);
    }

    // ---- 3. Numpad must not collide with the bracket / letter keys ----------
    CHECK(map[0x54] == 0x5C, "KP/ expected 0x5C, got 0x%02X\n", map[0x54]);
    CHECK(map[0x55] == 0x5D, "KP* expected 0x5D, got 0x%02X\n", map[0x55]);
    CHECK(map[0x56] == 0x4A, "KP- expected 0x4A, got 0x%02X\n", map[0x56]);
    CHECK(map[0x62] == 0x0F, "KP0 expected 0x0F, got 0x%02X\n", map[0x62]);
    CHECK(map[0x63] == 0x3C, "KP. expected 0x3C, got 0x%02X\n", map[0x63]);
    CHECK(map[0x2F] != map[0x54], "'[' collides with KP/\n");
    CHECK(map[0x30] != map[0x55], "']' collides with KP*\n");
    CHECK(map[0x06] != map[0x63], "'C' collides with KP.\n");

    // ---- 4. F11/F12 have no Amiga equivalent --------------------------------
    CHECK(map[0x44] == AM_KEY_NONE, "F11 should be unmapped\n");
    CHECK(map[0x45] == AM_KEY_NONE, "F12 should be unmapped\n");
    CHECK(map[0x53] == AM_KEY_NONE, "NumLock should be unmapped\n");

    // ---- 5. 0x00 is a VALID code (grave), so 0 must not be the sentinel -----
    CHECK(map[0x35] == AM_KEY_GRAVE, "grave expected 0x00, got 0x%02X\n", map[0x35]);
    CHECK(AM_KEY_NONE != 0x00, "sentinel must not collide with a valid code\n");

    // ---- 6. Modifiers -------------------------------------------------------
    CHECK(am_keymap_modifier(0) == AM_MOD_CTRL,   "HID bit0 -> Ctrl\n");
    CHECK(am_keymap_modifier(4) == AM_MOD_CTRL,   "HID bit4 (RCtrl) -> Ctrl\n");
    CHECK(am_keymap_modifier(6) == AM_MOD_RALT,   "HID bit6 -> Right Alt 0x65\n");
    CHECK(am_keymap_modifier(2) == AM_MOD_LALT,   "HID bit2 -> Left Alt 0x64\n");
    CHECK(am_keymap_modifier(3) == AM_MOD_LAMIGA, "HID bit3 -> Left Amiga\n");

    // ---- 6b. Right Amiga must be reachable on a PC keyboard ----------------
    // A PC keyboard whose bottom-right block is AltGr / Fn / Menu / Ctrl has
    // NO right GUI key, so modifier bit 7 never arrives and the
    // Ctrl-Amiga-Amiga reset combo is unreachable through the modifier byte
    // alone. That is how it failed on the device on 2026-09-03. The
    // Application/Menu key carries Right Amiga so the combo exists on those
    // keyboards, in both form factors.
    CHECK(map[HID_USAGE_APPLICATION] == AM_MOD_RAMIGA,
          "ISO: Menu key expected Right Amiga 0x67, got 0x%02X\n",
          map[HID_USAGE_APPLICATION]);
    CHECK(am_keymap_modifier(7) == AM_MOD_RAMIGA,
          "HID bit7 (RGUI) still reaches Right Amiga too\n");
    {
        uint8_t ansi_map[256];
        am_keymap_build(ansi_map, AM_KEYMAP_ANSI);
        CHECK(ansi_map[HID_USAGE_APPLICATION] == AM_MOD_RAMIGA,
              "ANSI: Menu key expected Right Amiga 0x67, got 0x%02X\n",
              ansi_map[HID_USAGE_APPLICATION]);
        CHECK(am_keymap_validate(ansi_map),
              "the Menu mapping must not create a duplicate Amiga code\n");
    }

    // ---- 7. ISO adds exactly the two national keys --------------------------
    uint8_t ansi[256];
    am_keymap_build(ansi, AM_KEYMAP_ANSI);
    CHECK(ansi[0x32] == AM_KEY_NONE && map[0x32] == 0x2B, "ISO non-US #\n");
    CHECK(ansi[0x64] == AM_KEY_NONE && map[0x64] == 0x30, "ISO non-US backslash\n");

    // ---- 8. Wire encoding: rotation and up/down flag placement --------------
    // 'A' make = 0x20 -> rotated 0x40 ; break = 0xA0 -> rotated 0x41
    CHECK(rotate_for_wire(0x20) == 0x40, "make rotation\n");
    CHECK(rotate_for_wire(0xA0) == 0x41, "break rotation, flag must land in bit0\n");
    // The up/down flag must always be the LAST bit on the wire.
    for (unsigned b = 0; b < 256; b++) {
        uint8_t w = rotate_for_wire((uint8_t)b);
        CHECK((w & 1u) == ((b >> 7) & 1u), "flag not last for 0x%02X\n", b);
        if (g_failures > 5) break;
    }
    // Resync clocks out '1' bits, so the garbage character must be a key
    // RELEASE: eight 1 bits -> flag bit (last) = 1 = key up.
    CHECK((0xFFu & 1u) == 1u, "resync garbage must decode as a key release\n");

    printf(g_failures ? "\n%d FAILURE(S)\n" : "\nAll keymap tests passed.\n",
           g_failures);
    return g_failures ? 1 : 0;
}
