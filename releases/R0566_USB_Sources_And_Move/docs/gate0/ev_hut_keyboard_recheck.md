EV_HUT_KEYBOARD_RECHECK - HID Usage Tables 1.7, Keyboard/Keypad Page (0x07),
against the keymap that moves (R0566 Gate 0)
==========================================================================

Source: hut1_7.pdf, sha256 65e85bd8...8df5 (sources_r0566.md item 2), section 10,
PDF pp.90-95 (printed 89-94). Unit checked: firmware/rp2040/src/am_keymap.c at
832efd1f (the base of r0566-gate0), tables k_common and k_iso_only, and
k_modifiers.

Method: tools/hut_check.py (python3 -I) parses every row "XX <name> Sel|DV" of
the HUT table between the page's heading and "E8-FFFF Reserved" (218 rows,
0x01-0xE7), then lists every {HID, Amiga} pair of am_keymap.c with the HUT
name of its HID usage. The HID side only is checked here: the Amiga side (the
raw codes) is the AHRM's and is checked by test_am_keymap (node019B,
node019C; CMakeLists.txt's comment at the target).

Result: 90 pairs; every HID usage the table maps EXISTS in HUT 1.7's keyboard
page, and its HUT name is the key the table's comment names (A..Z, 1..0,
Return, ESCAPE, DELETE (Backspace), Tab, Spacebar, the punctuation, Caps Lock,
F1..F10, Delete Forward, the arrows, the keypad, Non-US # and Non-US \). The
three ADAPTER positions are recorded as such in the source (End 0x4D -> Amiga
HELP, Insert 0x49 -> KP (, Home 0x4A -> KP ), Application 0x65 -> Right
Amiga): their HUT names are End, Insert, Home and "Keyboard Application" (HUT
footnote 11: "Windows key for Windows 95, and Compose"), as the source says.
No discrepancy.

The special usages (am_keymap.h:55-58, am_hostmap.h:22):
  0x39 Keyboard Caps Lock: HUT footnote 6, "Implemented as a non-locking key;
       sent as member of an array." So the lock is the host's to keep, which
       is what am_kbd_state does (ADR-0034 D3.5), and HID 1.11 F.3's "shall not
       maintain CAPS LOCK ... LED states without explicit Set_Report (Output)"
       (research E6) is the LED's half of the same fact (his Q8 a). HUT 0x82
       "Keyboard Locking Caps Lock" (footnote 12, "Implemented as a locking
       key ... Available for legacy support") is NOT mapped, correctly.
  0x47 Keyboard Scroll Lock (footnote 6, non-locking).
  0x65 Keyboard Application.
  0x45 Keyboard F12 (am_hostmap: F12 -> HOST MENU, ADR-0086 D1.1).
Modifier order: k_modifiers is LCtrl LShift LAlt LGUI RCtrl RShift RAlt RGUI,
which is HUT 0xE0..0xE7 in order (E0 LeftControl, E1 LeftShift, E2 LeftAlt,
E3 Left GUI, E4 RightControl, E5 RightShift, E6 RightAlt, E7 Right GUI), the
boot report's modifier byte bit n = usage 0xE0 + n (HID 1.11 Appendix B,
research E5).

The full listing (tools/hut_check.py's output, verbatim):
HID 0x04 -> 0x20           HUT 1.7: Keyboard a and A2
HID 0x05 -> 0x35           HUT 1.7: Keyboard b and B
HID 0x06 -> 0x33           HUT 1.7: Keyboard c and C2
HID 0x07 -> 0x22           HUT 1.7: Keyboard d and D
HID 0x08 -> 0x12           HUT 1.7: Keyboard e and E
HID 0x09 -> 0x23           HUT 1.7: Keyboard f and F
HID 0x0A -> 0x24           HUT 1.7: Keyboard g and G
HID 0x0B -> 0x25           HUT 1.7: Keyboard h and H
HID 0x0C -> 0x17           HUT 1.7: Keyboard i and I
HID 0x0D -> 0x26           HUT 1.7: Keyboard j and J
HID 0x0E -> 0x27           HUT 1.7: Keyboard k and K
HID 0x0F -> 0x28           HUT 1.7: Keyboard l and L
HID 0x10 -> 0x37           HUT 1.7: Keyboard m and M2
HID 0x11 -> 0x36           HUT 1.7: Keyboard n and N
HID 0x12 -> 0x18           HUT 1.7: Keyboard o and O2
HID 0x13 -> 0x19           HUT 1.7: Keyboard p and P2
HID 0x14 -> 0x10           HUT 1.7: Keyboard q and Q2
HID 0x15 -> 0x13           HUT 1.7: Keyboard r and R
HID 0x16 -> 0x21           HUT 1.7: Keyboard s and S
HID 0x17 -> 0x14           HUT 1.7: Keyboard t and T
HID 0x18 -> 0x16           HUT 1.7: Keyboard u and U
HID 0x19 -> 0x34           HUT 1.7: Keyboard v and V
HID 0x1A -> 0x11           HUT 1.7: Keyboard w and W2
HID 0x1B -> 0x32           HUT 1.7: Keyboard x and X2
HID 0x1C -> 0x15           HUT 1.7: Keyboard y and Y2
HID 0x1D -> 0x31           HUT 1.7: Keyboard z and Z2
HID 0x1E -> 0x01           HUT 1.7: Keyboard 1 and !2
HID 0x1F -> 0x02           HUT 1.7: Keyboard 2 and @2
HID 0x20 -> 0x03           HUT 1.7: Keyboard 3 and #2
HID 0x21 -> 0x04           HUT 1.7: Keyboard 4 and $2
HID 0x22 -> 0x05           HUT 1.7: Keyboard 5 and %2
HID 0x23 -> 0x06           HUT 1.7: Keyboard 6 and∧2
HID 0x24 -> 0x07           HUT 1.7: Keyboard 7 and &2
HID 0x25 -> 0x08           HUT 1.7: Keyboard 8 and *2
HID 0x26 -> 0x09           HUT 1.7: Keyboard 9 and (2
HID 0x27 -> 0x0A           HUT 1.7: Keyboard 0 and )2
HID 0x28 -> 0x44           HUT 1.7: Keyboard Return (ENTER)3
HID 0x29 -> 0x45           HUT 1.7: Keyboard ESCAPE
HID 0x2A -> 0x41           HUT 1.7: Keyboard DELETE (Backspace)4
HID 0x2B -> 0x42           HUT 1.7: Keyboard Tab
HID 0x2C -> 0x40           HUT 1.7: Keyboard Spacebar
HID 0x2D -> 0x0B           HUT 1.7: Keyboard - and (underscore)2
HID 0x2E -> 0x0C           HUT 1.7: Keyboard = and +2
HID 0x2F -> 0x1A           HUT 1.7: Keyboard [ and {2
HID 0x30 -> 0x1B           HUT 1.7: Keyboard ] and }2
HID 0x31 -> 0x0D           HUT 1.7: Keyboard \and |
HID 0x33 -> 0x29           HUT 1.7: Keyboard ; and :2
HID 0x34 -> 0x2A           HUT 1.7: Keyboard‘and“ 2
HID 0x35 -> 0x00           HUT 1.7: Keyboard Grave Accent and Tilde2
HID 0x36 -> 0x38           HUT 1.7: Keyboard , and <2
HID 0x37 -> 0x39           HUT 1.7: Keyboard . and >2
HID 0x38 -> 0x3A           HUT 1.7: Keyboard / and ?2
HID 0x39 -> 0x62           HUT 1.7: Keyboard Caps Lock6
HID 0x3A -> 0x50           HUT 1.7: Keyboard F1
HID 0x3B -> 0x51           HUT 1.7: Keyboard F2
HID 0x3C -> 0x52           HUT 1.7: Keyboard F3
HID 0x3D -> 0x53           HUT 1.7: Keyboard F4
HID 0x3E -> 0x54           HUT 1.7: Keyboard F5
HID 0x3F -> 0x55           HUT 1.7: Keyboard F6
HID 0x40 -> 0x56           HUT 1.7: Keyboard F7
HID 0x41 -> 0x57           HUT 1.7: Keyboard F8
HID 0x42 -> 0x58           HUT 1.7: Keyboard F9
HID 0x43 -> 0x59           HUT 1.7: Keyboard F10
HID 0x4C -> 0x46           HUT 1.7: Keyboard Delete Forward7,8
HID 0x4D -> 0x5F           HUT 1.7: Keyboard End7
HID 0x49 -> 0x5A           HUT 1.7: Keyboard Insert7
HID 0x4A -> 0x5B           HUT 1.7: Keyboard Home7
HID 0x65 -> AM_MOD_RAMIGA  HUT 1.7: Keyboard Application11
HID 0x4F -> 0x4E           HUT 1.7: Keyboard RightArrow7
HID 0x50 -> 0x4F           HUT 1.7: Keyboard LeftArrow7
HID 0x51 -> 0x4D           HUT 1.7: Keyboard DownArrow7
HID 0x52 -> 0x4C           HUT 1.7: Keyboard UpArrow7
HID 0x54 -> 0x5C           HUT 1.7: Keypad /7
HID 0x55 -> 0x5D           HUT 1.7: Keypad *
HID 0x56 -> 0x4A           HUT 1.7: Keypad -
HID 0x57 -> 0x5E           HUT 1.7: Keypad +
HID 0x58 -> 0x43           HUT 1.7: Keypad ENTER3
HID 0x59 -> 0x1D           HUT 1.7: Keypad 1 and End
HID 0x5A -> 0x1E           HUT 1.7: Keypad 2 and Down Arrow
HID 0x5B -> 0x1F           HUT 1.7: Keypad 3 and PageDn
HID 0x5C -> 0x2D           HUT 1.7: Keypad 4 and Left Arrow
HID 0x5D -> 0x2E           HUT 1.7: Keypad 5
HID 0x5E -> 0x2F           HUT 1.7: Keypad 6 and Right Arrow
HID 0x5F -> 0x3D           HUT 1.7: Keypad 7 and Home
HID 0x60 -> 0x3E           HUT 1.7: Keypad 8 and Up Arrow
HID 0x61 -> 0x3F           HUT 1.7: Keypad 9 and PageUp
HID 0x62 -> 0x0F           HUT 1.7: Keypad 0 and Insert
HID 0x63 -> 0x3C           HUT 1.7: Keypad . and Delete
HID 0x32 -> 0x2B           HUT 1.7: Keyboard Non-US # and ˜5
HID 0x64 -> 0x30           HUT 1.7: Keyboard Non-US \and |9,10
90 pairs; 218 HUT rows parsed (0x01-0xE7)
special 0x39: Keyboard Caps Lock6
special 0x47: Keyboard Scroll Lock6
special 0x65: Keyboard Application11
special 0x45: Keyboard F12
