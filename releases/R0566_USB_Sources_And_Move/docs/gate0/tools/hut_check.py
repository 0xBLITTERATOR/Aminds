# R0566 Gate 0: every HID usage am_keymap.c maps, with its HUT 1.7 name (page 0x07), for the re-check.
import re, sys
src = open(sys.argv[1]).read()
hut = open(sys.argv[2], errors="replace").read()
# HUT table rows "XX Keyboard ..." between the keyboard page start and E8-FFFF
start = hut.index("10Keyboard/Keypad Page(0x07)"); end = hut.index("E8-FFFF Reserved", start)
names = {}
for line in hut[start:end].splitlines():
    m = re.match(r"^([0-9A-F]{2}) (.*?)( Sel| DV)\b", line)
    if m: names[int(m.group(1), 16)] = m.group(2).strip()
pairs = re.findall(r"\{0x([0-9A-Fa-f]{2}),\s*(0x[0-9A-Fa-f]{2}|AM_MOD_\w+)\}", src)
for h, a in pairs:
    h = int(h, 16)
    print("HID 0x%02X -> %-14s HUT 1.7: %s" % (h, a, names.get(h, "<NOT IN THE TABLE>")))
print(len(pairs), "pairs;", len(names), "HUT rows parsed (0x01-0xE7)")
for u in (0x39, 0x47, 0x65, 0x45):
    print("special 0x%02X: %s" % (u, names.get(u)))
