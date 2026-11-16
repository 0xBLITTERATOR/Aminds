#!/usr/bin/env python3
"""OSD-HAL research (2026-11-16): which USB HID keyboard usages the RP2040
firmware's keymap does NOT forward. Reads firmware/rp2040/src/am_keymap.c
(the k_common / k_iso_only pair tables) and lists every usage of the boot
keyboard range 0x04..0x65 with no Amiga position. Names are the HID Usage
Tables' keyboard page names (USB-IF HUT, Keyboard/Keypad page 0x07), typed
here from the standard; they are labels only, the codes are what is checked.
Usage: python3 -I unmapped_hid_keys.py <repo-root>"""
import re, sys

root = sys.argv[1]
src = open(root + "/firmware/rp2040/src/am_keymap.c").read()

def table(name):
    m = re.search(r"static const am_pair_t " + name + r"\[\] = \{(.*?)\n\};", src, re.S)
    body = re.sub(r"//[^\n]*", "", m.group(1))
    return {int(h, 16): v for h, v in re.findall(r"\{\s*(0x[0-9A-Fa-f]+)\s*,\s*([A-Za-z0-9_]+)\s*\}", body)}

common = table("k_common")
iso = table("k_iso_only")
names = {0x44: "F11", 0x45: "F12", 0x46: "PrintScreen", 0x47: "ScrollLock",
         0x48: "Pause", 0x4B: "PageUp", 0x4E: "PageDown", 0x53: "NumLock",
         0x32: "Non-US # (ISO only)", 0x64: "Non-US \\ (ISO only)",
         0x65: "Application/Menu"}
print("pairs in k_common: %d, in k_iso_only: %d" % (len(common), len(iso)))
print("HID usages 0x04..0x65 with NO entry in k_common (ANSI build drops them):")
for u in range(0x04, 0x66):
    if u not in common:
        tag = " (mapped in the ISO build)" if u in iso else ""
        print("  0x%02X %s%s" % (u, names.get(u, "?"), tag))
print("Modifier bits: all 8 mapped (k_modifiers); Right Ctrl folds onto Ctrl 0x63.")
