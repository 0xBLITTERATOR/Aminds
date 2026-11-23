// ============================================================================
// Project : Aminds - USB Keyboard Adapter
// File    : am_keymap.c
// Role    : HID Usage ID -> Amiga raw key code translation table
//
// Source of truth: Amiga ROM Kernel Reference Manual, Keymap Library,
// "Keyboard Layout" raw key code table (A500/A2000/A3000).
// ============================================================================

#include <string.h>
#include "am_keymap.h"

typedef struct { uint8_t hid; uint8_t amiga; } am_pair_t;

// --- Positional map common to ANSI and ISO ---------------------------------
static const am_pair_t k_common[] = {
    // Letters (HID 0x04-0x1D) -- note the home row: D=0x22, F=0x23 ... L=0x28
    {0x04, 0x20}, {0x05, 0x35}, {0x06, 0x33}, {0x07, 0x22},   // A B C D
    {0x08, 0x12}, {0x09, 0x23}, {0x0A, 0x24}, {0x0B, 0x25},   // E F G H
    {0x0C, 0x17}, {0x0D, 0x26}, {0x0E, 0x27}, {0x0F, 0x28},   // I J K L
    {0x10, 0x37}, {0x11, 0x36}, {0x12, 0x18}, {0x13, 0x19},   // M N O P
    {0x14, 0x10}, {0x15, 0x13}, {0x16, 0x21}, {0x17, 0x14},   // Q R S T
    {0x18, 0x16}, {0x19, 0x34}, {0x1A, 0x11}, {0x1B, 0x32},   // U V W X
    {0x1C, 0x15}, {0x1D, 0x31},                               // Y Z

    // Digit row
    {0x1E, 0x01}, {0x1F, 0x02}, {0x20, 0x03}, {0x21, 0x04},   // 1 2 3 4
    {0x22, 0x05}, {0x23, 0x06}, {0x24, 0x07}, {0x25, 0x08},   // 5 6 7 8
    {0x26, 0x09}, {0x27, 0x0A},                               // 9 0

    // Control / punctuation
    {0x28, 0x44},   // Return
    {0x29, 0x45},   // Esc
    {0x2A, 0x41},   // Backspace
    {0x2B, 0x42},   // Tab
    {0x2C, 0x40},   // Space
    {0x2D, 0x0B},   // -
    {0x2E, 0x0C},   // =
    {0x2F, 0x1A},   // [
    {0x30, 0x1B},   // ]
    {0x31, 0x0D},   // backslash
    {0x33, 0x29},   // ;
    {0x34, 0x2A},   // '
    {0x35, 0x00},   // ` (grave) -- valid code 0x00, hence the 0xFF sentinel
    {0x36, 0x38},   // ,
    {0x37, 0x39},   // .
    {0x38, 0x3A},   // /
    {0x39, 0x62},   // Caps Lock (handled as a toggle, see firmware)

    // Function keys: the Amiga has F1-F10 only (0x50-0x59). F11/F12 unmapped.
    {0x3A, 0x50}, {0x3B, 0x51}, {0x3C, 0x52}, {0x3D, 0x53}, {0x3E, 0x54},
    {0x3F, 0x55}, {0x40, 0x56}, {0x41, 0x57}, {0x42, 0x58}, {0x43, 0x59},

    {0x4C, 0x46},   // Delete

    // THE KEYS A PC KEYBOARD HAS NO POSITION FOR (R0430, 2026-09-03).
    // Three A500 keys have no PC counterpart at all, and the table used to
    // reach for the HID usages that share their NAME. That does not work:
    // HID 0x75 IS "Keyboard Help", but no PC keyboard has a Help key and no
    // PC keyboard ever sends it, so Amiga HELP was unreachable exactly as
    // Right Amiga was; the numpad's ( and ) had no HID source at all,
    // because the PC numpad's top row is NumLock / * - where the Amiga's is
    // ( ) / *. The assignments below are Francesco's, made against the
    // keyboard actually in use (R0430 Gate 1); they are ADAPTER positions,
    // not Amiga ground truth, and the reachability invariant in
    // test_am_keymap now fails if any A500 code loses its PC source again.
    // Note there is no second entry for HID 0x75: am_keymap_validate
    // forbids two HID positions carrying one Amiga code, so HELP MOVES to
    // End rather than gaining an alias.
    {0x4D, 0x5F},   // End    -> Amiga HELP  (was HID 0x75, unreachable)
    {0x49, 0x5A},   // Insert -> Amiga KP (
    {0x4A, 0x5B},   // Home   -> Amiga KP )

    // RIGHT AMIGA ON A PC KEYBOARD (2026-09-03, on-device validation).
    // The Amiga's Right Amiga key is reached from HID modifier bit 7
    // (Right GUI) -- see k_modifiers below -- but a large class of PC
    // keyboards has no right GUI key at all: the block right of the space
    // bar is AltGr, Fn, Menu, Ctrl. On those the Ctrl-Amiga-Amiga reset
    // combo is not merely awkward, it is UNREACHABLE, which is exactly how
    // it failed on Francesco's keyboard: Ctrl (0x63) and Left Amiga (0x66)
    // arrived, Right Amiga (0x67) never did, and the RESET packet was never
    // emitted. The Menu / Application key is given the position because it
    // is the only key in that block that has NO Amiga equivalent (AltGr is
    // the Amiga's Right Alt 0x65 and Italian typing needs it; Fn never
    // reaches the host at all) and because it sits in the same region of
    // the bottom row. This is an ADAPTER accommodation for a PC form
    // factor, not a claim about Amiga hardware: the A500 has no Menu key,
    // and nothing downstream of this table can tell which physical key
    // produced 0x67.
    {0x65, AM_MOD_RAMIGA},   // Application / Menu -> Right Amiga

    // Cursor keys
    {0x4F, 0x4E},   // Right
    {0x50, 0x4F},   // Left
    {0x51, 0x4D},   // Down
    {0x52, 0x4C},   // Up

    // Numeric pad -- the Amiga codes are scattered, not contiguous
    {0x54, 0x5C},   // KP /
    {0x55, 0x5D},   // KP *
    {0x56, 0x4A},   // KP -
    {0x57, 0x5E},   // KP +
    {0x58, 0x43},   // KP Enter
    {0x59, 0x1D}, {0x5A, 0x1E}, {0x5B, 0x1F},   // KP 1 2 3
    {0x5C, 0x2D}, {0x5D, 0x2E}, {0x5E, 0x2F},   // KP 4 5 6
    {0x5F, 0x3D}, {0x60, 0x3E}, {0x61, 0x3F},   // KP 7 8 9
    {0x62, 0x0F},   // KP 0
    {0x63, 0x3C},   // KP .
};

// --- ISO-only physical keys ------------------------------------------------
// 0x2B and 0x30 exist only on national (ISO) Amiga keyboards.
static const am_pair_t k_iso_only[] = {
    {0x32, 0x2B},   // HID "Non-US # and ~"        -> Amiga 0x2B
    {0x64, 0x30},   // HID "Non-US backslash and |"-> Amiga 0x30
};

// HID modifier bit order: LCtrl LShift LAlt LGUI RCtrl RShift RAlt RGUI
static const uint8_t k_modifiers[8] = {
    AM_MOD_CTRL,  AM_MOD_LSHIFT, AM_MOD_LALT, AM_MOD_LAMIGA,
    AM_MOD_CTRL,  AM_MOD_RSHIFT, AM_MOD_RALT, AM_MOD_RAMIGA
};

void am_keymap_build(uint8_t map[256], am_keymap_variant_t variant) {
    memset(map, AM_KEY_NONE, 256);

    for (unsigned i = 0; i < sizeof(k_common) / sizeof(k_common[0]); i++) {
        map[k_common[i].hid] = k_common[i].amiga;
    }
    if (variant == AM_KEYMAP_ISO) {
        for (unsigned i = 0; i < sizeof(k_iso_only) / sizeof(k_iso_only[0]); i++) {
            map[k_iso_only[i].hid] = k_iso_only[i].amiga;
        }
    }
}

const char* am_keymap_variant_name(am_keymap_variant_t variant) {
    switch (variant) {
        case AM_KEYMAP_ANSI: return "ANSI";
        case AM_KEYMAP_ISO:  return "ISO";
        default:             return "?";
    }
}

uint8_t am_keymap_modifier(uint8_t hid_modifier_bit) {
    return (hid_modifier_bit < 8) ? k_modifiers[hid_modifier_bit] : AM_KEY_NONE;
}

bool am_keymap_validate(const uint8_t map[256]) {
    uint8_t seen[128];
    memset(seen, 0, sizeof(seen));
    for (unsigned i = 0; i < 256; i++) {
        uint8_t code = map[i];
        if (code == AM_KEY_NONE) continue;
        if (code >= 0x80) return false;        // raw key codes are 7-bit
        if (seen[code]) return false;          // duplicate Amiga code
        seen[code] = 1;
    }
    return true;
}
