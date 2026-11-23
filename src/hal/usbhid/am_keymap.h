// ============================================================================
// Project : Aminds - USB Keyboard Adapter
// File    : am_keymap.h
// Role    : HID Usage ID -> Amiga raw key code translation
// ============================================================================
//
// DESIGN NOTE (this replaces the multi-language override machinery)
// ----------------------------------------------------------------
// The Amiga keyboard transmits POSITIONAL raw key codes, never characters.
// Language localisation is performed by the Amiga itself through the keymap
// library (Setmap / devs:keymaps). An adapter that tries to "apply an Italian
// layout" is therefore solving a problem that does not exist at this layer,
// and can only ever produce wrong results.
//
// The correct job of this module is exactly one mapping:
//     USB HID physical position  ->  Amiga raw key position
// which is language-independent. The only real variability is ANSI vs ISO
// physical form factor (two extra keys), handled by AM_KEYMAP_ISO.
//
// Unmapped positions use AM_KEY_NONE (0xFF), NOT 0 -- because 0x00 is the
// valid Amiga raw code for the backtick/grave key.
// ============================================================================

#ifndef AM_KEYMAP_H
#define AM_KEYMAP_H

#include <stdint.h>
#include <stdbool.h>

#define AM_KEY_NONE          0xFFu   // sentinel: no Amiga equivalent
#define AM_KEY_UP_FLAG       0x80u   // bit 7: 0 = key down, 1 = key up

// --- Amiga raw key codes referenced by the firmware -------------------------
#define AM_KEY_GRAVE         0x00u
#define AM_KEY_CAPSLOCK      0x62u
#define AM_KEY_HELP          0x5Fu

// Modifiers (Appendix G / Keymap Library, raw codes 0x60-0x67)
#define AM_MOD_LSHIFT        0x60u
#define AM_MOD_RSHIFT        0x61u
#define AM_MOD_CTRL          0x63u   // the Amiga has exactly ONE Ctrl key
#define AM_MOD_LALT          0x64u
#define AM_MOD_RALT          0x65u
#define AM_MOD_LAMIGA        0x66u
#define AM_MOD_RAMIGA        0x67u

// --- Special codes (8-bit, no up/down flag) ---------------------------------
#define AM_SPECIAL_RESET_WARN   0x78u  // Ctrl-Amiga-Amiga pressed
#define AM_SPECIAL_LOST_SYNC    0xF9u  // last code bad, next is a retransmit
#define AM_SPECIAL_BUF_OVERFLOW 0xFAu  // keyboard output buffer overflow
#define AM_SPECIAL_SELFTEST_BAD 0xFCu  // self-test failed
#define AM_SPECIAL_POWERUP_BEG  0xFDu  // initiate power-up key stream
#define AM_SPECIAL_POWERUP_END  0xFEu  // terminate power-up key stream

// HID usage IDs the firmware treats specially
#define HID_USAGE_CAPSLOCK   0x39u
#define HID_USAGE_SCROLLLOCK 0x47u
#define HID_USAGE_APPLICATION 0x65u  // Menu key -> Right Amiga; see am_keymap.c

typedef enum {
    AM_KEYMAP_ANSI = 0,
    AM_KEYMAP_ISO,
    AM_KEYMAP_COUNT
} am_keymap_variant_t;

// Builds the 256-entry lookup table. Every entry not explicitly defined is
// initialised to AM_KEY_NONE.
void        am_keymap_build(uint8_t map[256], am_keymap_variant_t variant);
const char* am_keymap_variant_name(am_keymap_variant_t variant);

// HID modifier bit (0..7, per the boot-protocol modifier byte) -> Amiga code.
// Note: HID bit 4 (Right Ctrl) maps to AM_MOD_CTRL, the same code as bit 0,
// because the Amiga has no right Ctrl. The caller MUST de-duplicate.
//
// A SECOND alias exists since 2026-09-03 and is NOT folded: HID bit 7 (Right
// GUI) and the Application/Menu key (usage 0x65, in the key-slot table) both
// produce AM_MOD_RAMIGA, so that keyboards without a right GUI key can still
// reach the reset combo. The two live in different halves of the report and
// am_hid_report.c diffs them independently, so on a keyboard that has BOTH,
// holding both and releasing one emits a Right Amiga BREAK while the other is
// still down. Deliberately left unfolded: the fold would have to cross the
// modifier/key-slot boundary and would disturb the qualifier-before-key edge
// ordering the chord depends on, to repair a case that cannot arise on a
// keyboard with only one of the two keys. Residual R0424-KM-2.
uint8_t     am_keymap_modifier(uint8_t hid_modifier_bit);

// Self-check used by the unit test / boot assertion: verifies that no two
// distinct HID positions map to the same Amiga code. Returns true if clean.
bool        am_keymap_validate(const uint8_t map[256]);

#endif // AM_KEYMAP_H
