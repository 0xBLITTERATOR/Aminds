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

/* ===========================================================================
 * THE REACHABILITY INVARIANT (R0430, 2026-09-03)
 *
 * Every check above asks whether the table says the right thing. None of
 * them asks the question the device answers: CAN A PC KEYBOARD ACTUALLY
 * PRODUCE THIS AMIGA KEY? Three could not, and each was found the
 * expensive way, on hardware:
 *
 *   0x67 Right Amiga - only from HID modifier bit 7 (Right GUI), a key the
 *        validation keyboard does not have. The reset combo was physically
 *        unreachable (R0424 on-device validation).
 *   0x5F HELP        - only from HID usage 0x75, which IS named "Keyboard
 *        Help" and is exactly why the entry looked right; no PC keyboard
 *        has that key or ever sends it.
 *   0x5A/0x5B KP ( ) - no HID source at all: the PC numpad's top row is
 *        NumLock / * - where the Amiga's is ( ) / *.
 *
 * The invariant below is the regression net for the whole class: every
 * A500 raw key code must be produced either by the modifier byte or by a
 * HID usage a real PC keyboard sends. A future edit that reaches for a
 * name-matching usage no keyboard has now fails here instead of on the
 * board.
 * ======================================================================== */

/* The A500 raw key code set (AHRM Appendix G / node019B-019C). The two
 * ISO-only positions are marked: on an ANSI keyboard the physical keys do
 * not exist, so their absence is correct, not a defect. */
typedef struct { uint8_t code; const char *name; int iso_only; } a500_key_t;
static const a500_key_t k_a500[] = {
    {0x00,"`",0},{0x01,"1",0},{0x02,"2",0},{0x03,"3",0},{0x04,"4",0},
    {0x05,"5",0},{0x06,"6",0},{0x07,"7",0},{0x08,"8",0},{0x09,"9",0},
    {0x0A,"0",0},{0x0B,"-",0},{0x0C,"=",0},{0x0D,"backslash",0},{0x0F,"KP0",0},
    {0x10,"Q",0},{0x11,"W",0},{0x12,"E",0},{0x13,"R",0},{0x14,"T",0},
    {0x15,"Y",0},{0x16,"U",0},{0x17,"I",0},{0x18,"O",0},{0x19,"P",0},
    {0x1A,"[",0},{0x1B,"]",0},{0x1D,"KP1",0},{0x1E,"KP2",0},{0x1F,"KP3",0},
    {0x20,"A",0},{0x21,"S",0},{0x22,"D",0},{0x23,"F",0},{0x24,"G",0},
    {0x25,"H",0},{0x26,"J",0},{0x27,"K",0},{0x28,"L",0},{0x29,";",0},
    {0x2A,"'",0},{0x2B,"non-US #",1},{0x2D,"KP4",0},{0x2E,"KP5",0},{0x2F,"KP6",0},
    {0x30,"non-US backslash",1},{0x31,"Z",0},{0x32,"X",0},{0x33,"C",0},
    {0x34,"V",0},{0x35,"B",0},{0x36,"N",0},{0x37,"M",0},{0x38,",",0},
    {0x39,".",0},{0x3A,"/",0},{0x3C,"KP.",0},{0x3D,"KP7",0},{0x3E,"KP8",0},
    {0x3F,"KP9",0},
    {0x40,"Space",0},{0x41,"Backspace",0},{0x42,"Tab",0},{0x43,"KP Enter",0},
    {0x44,"Return",0},{0x45,"Esc",0},{0x46,"Del",0},{0x4A,"KP -",0},
    {0x4C,"Up",0},{0x4D,"Down",0},{0x4E,"Right",0},{0x4F,"Left",0},
    {0x50,"F1",0},{0x51,"F2",0},{0x52,"F3",0},{0x53,"F4",0},{0x54,"F5",0},
    {0x55,"F6",0},{0x56,"F7",0},{0x57,"F8",0},{0x58,"F9",0},{0x59,"F10",0},
    {0x5A,"KP (",0},{0x5B,"KP )",0},{0x5C,"KP /",0},{0x5D,"KP *",0},
    {0x5E,"KP +",0},{0x5F,"HELP",0},
    {0x60,"LShift",0},{0x61,"RShift",0},{0x62,"CapsLock",0},{0x63,"Ctrl",0},
    {0x64,"LAlt",0},{0x65,"RAlt",0},{0x66,"LAmiga",0},{0x67,"RAmiga",0},
};

/*
 * Does a real PC keyboard have a key for this HID usage, and send it?
 * 0x04-0x64 is the whole physical keyboard through "Non-US backslash",
 * plus 0x65 Application/Menu. Everything at 0x66 and above - Power, F13-F24,
 * Execute, HELP, Menu, Select, Stop, Again, Undo, Cut, Copy, Paste, Find,
 * the Mute/Volume trio, the international and LANG usages - names keys that
 * exist on terminals, Sun/Mac boards or nothing at all, and a PC keyboard
 * neither has nor sends them. This predicate is the whole point of the
 * invariant, so it is stated conservatively: only what is certainly there.
 */
static int hid_usage_exists_on_a_pc_keyboard(unsigned usage) {
    return (usage >= 0x04u && usage <= 0x65u);
}

/*
 * Is this modifier BIT backed by a key every PC keyboard has? Seven of the
 * eight are: both Ctrls, both Shifts, both Alts (AltGr is the right Alt)
 * and the left GUI. **Bit 7, Right GUI, is not** - a large class of PC
 * keyboards puts AltGr, Fn, Menu, Ctrl right of the space bar and has no
 * right Windows key at all, which is precisely the keyboard R0424 was
 * validated on and precisely why the reset combo could not be typed. So the
 * invariant refuses to count bit 7 as a source: any Amiga key that needs to
 * be typable must also have a KEY-SLOT position. Without this line the
 * invariant would have declared Right Amiga reachable and missed the defect
 * it exists to prevent.
 */
static int hid_modifier_bit_exists_on_a_pc_keyboard(unsigned bit) {
    return bit < 7u;
}

/* Reachable = produced by a guaranteed modifier bit, or by a HID position a
 * PC keyboard actually has. */
static int amiga_code_is_reachable(const uint8_t map[256], uint8_t code) {
    unsigned u;
    for (u = 0; u < 8u; u++)
        if (hid_modifier_bit_exists_on_a_pc_keyboard(u)
                && am_keymap_modifier((uint8_t)u) == code) return 1;
    for (u = 0; u < 256u; u++)
        if (map[u] == code && hid_usage_exists_on_a_pc_keyboard(u)) return 1;
    return 0;
}

static int check_reachability(const uint8_t map[256], int iso) {
    unsigned i; int failures = 0;
    for (i = 0; i < sizeof(k_a500)/sizeof(k_a500[0]); i++) {
        if (k_a500[i].iso_only && !iso) continue;   /* key absent by design */
        if (!amiga_code_is_reachable(map, k_a500[i].code)) {
            printf("FAIL: %s: A500 key 0x%02X (%s) cannot be produced by any "
                   "key a PC keyboard actually has\n",
                   iso ? "ISO" : "ANSI", k_a500[i].code, k_a500[i].name);
            failures++;
        }
    }
    return failures;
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

    // ---- 9. REACHABILITY: every A500 key must exist on a PC keyboard -------
    {
        uint8_t iso_map[256], ansi_map[256];
        am_keymap_build(iso_map, AM_KEYMAP_ISO);
        am_keymap_build(ansi_map, AM_KEYMAP_ANSI);
        g_failures += check_reachability(iso_map, 1);
        g_failures += check_reachability(ansi_map, 0);
        // and the three that were actually unreachable, named individually
        CHECK(map[0x4D] == 0x5F, "End must carry Amiga HELP 0x5F\n");
        CHECK(map[0x49] == 0x5A, "Insert must carry Amiga KP ( 0x5A\n");
        CHECK(map[0x4A] == 0x5B, "Home must carry Amiga KP ) 0x5B\n");
        CHECK(map[HID_USAGE_APPLICATION] == AM_MOD_RAMIGA,
              "Menu must carry Right Amiga 0x67\n");
        CHECK(!hid_usage_exists_on_a_pc_keyboard(0x75u),
              "the predicate must reject HID 0x75 - the trap this invariant "
              "exists to catch\n");
    }

    printf(g_failures ? "\n%d FAILURE(S)\n" : "\nAll keymap tests passed.\n",
           g_failures);
    return g_failures ? 1 : 0;
}
