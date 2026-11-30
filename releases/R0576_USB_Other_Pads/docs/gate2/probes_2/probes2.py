# R0576 Gate 2 attempt 2, response: the reviewer's probes A-H (blind_review_2.md, probes_output.txt) run through revision 2 of rdesc_check.py (BEFORE) and revision 3 (AFTER).
# The C walk and decoder are the UNEDITED src/hal/usbhid units (harness.c, built from this worktree; sha256 7cf62b45... and 666d92b1...).
import importlib.util, subprocess, sys
def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m); return m
OLD = load("rc2", "/home/francesco/aminds-build/r0576-resp2-scratch/rdesc_check_rev2.py")
NEW = load("rc3", "/home/francesco/aminds-build/r0576-gate0-wt/releases/R0576_USB_Other_Pads/docs/gate1/rdesc_check.py")
H = NEW.H
HP = subprocess.Popen(["./harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def C(cmd, n=1):
    HP.stdin.write(cmd + "\n"); HP.stdin.flush(); return [HP.stdout.readline().strip() for _ in range(n)]
def proj(rc, d, coll=0, mps=64, ci=0):
    v, info = rc.select(d, coll, mps); assert v == "ok", v
    return rc.project(info, d, info["cands"][ci][0])
def lines(rc, d, mps=64):
    return ["    " + rc.pad_line(1, 1, r, len(d), mps) for r in rc.predict(d, mps)]
def show(title, d, mps=64):
    print("== " + title + "  (descriptor %d bytes, MPS %d)" % (len(d), mps))
    print("  BEFORE (revision 2):"); [print(x) for x in lines(OLD, d, mps)]
    print("  AFTER  (revision 3):"); [print(x) for x in lines(NEW, d, mps)]
GP_TAIL = "05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 95 01 81 01"
BTN2 = "05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01"
# ---------------------------------------------------------------- C2-1
A = H("05 01 09 05 A1 01 " + GP_TAIL + " 05 01 0B 30 00 01 00 05 09 15 00 26 FF 00 75 08 95 01 81 02 19 01 29 01 25 01 75 01 95 01 81 02 75 07 95 01 81 01 C0")
show("C2-1 probe A: an extended Generic Desktop X, then Usage Page 9 before its Input", A)
print("  BEFORE consequence (C walk on revision 2's projection, at-rest report hat=null X=0x80 button=0): %s" % C("D %s %s" % (proj(OLD, A).hex(), "088000".replace(" ", "")), 2)[1])
print("  AFTER consequence: refused EXTUSAGE: no slot is taken, no report is decoded: nothing can be misread")
A2 = H("05 01 09 05 A1 01 " + GP_TAIL + " 0B 01 00 09 00 05 09 15 00 25 01 75 01 95 01 81 02 19 02 29 02 95 01 81 02 75 06 95 01 81 01 C0")
show("C2-1 mirror: a 4-byte Usage of page 9 under page 1, Usage Page 9 declared before the Input (the pages AGREE at the Input)", A2)
print("  AFTER consequence (button 1 pressed, report 08 01): %s" % C("D %s %s" % (proj(NEW, A2).hex(), "0801"), 2)[1])
# ---------------------------------------------------------------- C2-2
GP1 = H("05 01 09 05 A1 01 85 01 " + GP_TAIL + " " + BTN2 + " C0")
VEND = H("06 00 FF 09 01 A1 01 85 02 09 01 15 00 26 FF 00 75 08 95 64 81 02 C0")
Cd = GP1 + VEND
show("C2-2 probe C: a gamepad (ID 1, 3 bytes) and a vendor Input report ID 2 of 101 bytes", Cd)
print("  BEFORE consequence (second packet of report 2 = 01 30 00.., dispatched by its first byte to slot 1): %s" % C("D %s %s" % (proj(OLD, Cd).hex(), "0130" + "00" * 34), 2)[1])
print("  AFTER consequence: the whole interface is refused MULTIPKT (rid=2 names the long report): no slot, no dispatch")
show("C2-2 boundary: a vendor report of 64 bytes (ID + 63) at MPS 64 fits one packet: accepted", GP1 + H("06 00 FF 09 01 A1 01 85 02 09 01 15 00 26 FF 00 75 08 95 3F 81 02 C0"))
show("C2-2 boundary +1: a vendor report of 65 bytes (ID + 64): refused", GP1 + H("06 00 FF 09 01 A1 01 85 02 09 01 15 00 26 FF 00 75 08 95 40 81 02 C0"))
show("C2-2 saturation: a vendor report of Report Size 0xFFFFFFFF x Count 0xFFFFFFFF (no overflow, refused MULTIPKT)", GP1 + H("06 00 FF 09 01 A1 01 85 02 09 01 77 FF FF FF FF 97 FF FF FF FF 81 02 C0"))
# ---------------------------------------------------------------- C2-3
D = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 10 95 02 81 02 05 09 19 01 29 02 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0")
show("C2-3 probe D: 16-bit X and Y with Logical Maximum written `25 FF` (one byte)", D)
print("  BEFORE (walk + OP-5.4 step 5 fixmap, harness F mode), X=Y=0x0080 (centre of 0..255):", C("F %s %s" % (proj(OLD, D).hex(), "8000800000"), 2)[1])
print("  BEFORE, X=Y=0x00FF:", C("F %s %s" % (proj(OLD, D).hex(), "FF00FF0000"), 2)[1])
pj = proj(NEW, D)
print("  AFTER projection holds an explicit 4-byte Logical Maximum before the Input: %s" % ("27 ff 00 00 00" in " ".join("%02x" % b for b in pj)))
print("  AFTER (unedited walk, no fixmap) map and X=Y=0x0080:", " | ".join(C("D %s %s" % (pj.hex(), "8000800000"), 2)))
print("  AFTER, X=Y=0x00FF (full right and back):", C("D %s %s" % (pj.hex(), "FF00FF0000"), 2)[1])
D8 = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 80 75 08 95 02 81 02 05 09 19 01 29 02 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0")
p8 = proj(NEW, D8)
print("C2-3 8-bit field with `25 80`: AFTER map:", C("D %s %s" % (p8.hex(), "808000"), 2)[0], " (expected x=[0..128]); X=Y=0x80 (the top):", C("D %s %s" % (p8.hex(), "808000"), 2)[1])
# ---------------------------------------------------------------- C2-4
MOUSE = NEW.MOUSE
B = MOUSE + GP1
show("C2-4 probe B: the HID B.2 mouse (no Report ID) followed by a gamepad with Report ID 1", B)
print("  BEFORE consequence (a MOUSE report 01 05 00 through the gamepad slot): %s" % C("D %s %s" % (proj(OLD, B).hex(), "010500"), 2)[1])
print("  AFTER consequence: the interface is refused MALFORMED: no slot, no dispatch")
# ---------------------------------------------------------------- C2-5
G = H("05 01 09 05 A1 01 85 01 1B 01 00 09 00 2B 02 00 09 00 " + GP_TAIL + " 75 01 95 02 81 02 C0") + H("05 01 09 04 A1 01 85 02 " + GP_TAIL + " " + BTN2 + " C0")
show("C2-5 probe G: collection 0 has a 4-byte Usage Minimum (EXTUSAGE), collection 1 is a good pad", G)
G2 = H("05 01 09 04 A1 01 85 02 " + GP_TAIL + " " + BTN2 + " C0") + G[:len(G) - len(H("05 01 09 04 A1 01 85 02 " + GP_TAIL + " " + BTN2 + " C0"))]
show("C2-5 the reverse order: a good pad first, then the EXTUSAGE collection", G2)
GU = H("05 01 09 04 A1 01 85 01 " + GP_TAIL + " " + BTN2 + " C0 05 01 09 04 A1 01 85 02 " + GP_TAIL + " " + BTN2)
show("C2-5 a DESCRIPTOR-level fault after a good collection (the last Collection is never closed): ends the interface", GU)
GS = H("05 01 09 05 A1 01 85 01 " + GP_TAIL + " " + BTN2 + " C0 05 01 09 04 A1 01 85 01 " + GP_TAIL + " " + BTN2 + " C0 05 01 09 04 A1 01 85 03 " + GP_TAIL + " " + BTN2 + " C0")
show("C2-5 two collections that share Report ID 1 (collection-level MALFORMED for both), a third independent one is driven", GS)
# ---------------------------------------------------------------- C2-6
d = b""
rid = 1
for k in range(8):
    c = H("05 01 09 04 A1 01 75 01")
    for j in range(4):
        c += bytes([0x85, rid]) + H("95 FC 81 03 81 03")
        rid += 1
    d += c + b"\xC0"
show("C2-6 probe H: 8 joystick collections, each of 4 Report IDs of 504 constant bits (all STRUCT if walked)", d)
for tag, rc in (("BEFORE", OLD), ("AFTER", NEW)):
    n = sum(1 for r in rc.predict(d, 64) if r["verdict"] in ("struct",)) 
    print("  %s: collections walked to a STRUCT verdict: %d" % (tag, n))
print("  walks run (projections made) AFTER = OP_WALK_MAX = %d; field iterations at most %d x 504 = %d (BEFORE: 32 walks, %d iterations)" % (NEW.OP_WALK_MAX, NEW.OP_WALK_MAX, NEW.OP_WALK_MAX * 504, 32 * 504))
# ---------------------------------------------------------------- C2-8
E = H("05 01 09 05 A1 01 A9 01 09 01 09 02 A9 00 A1 00 " + GP_TAIL + " " + BTN2 + " C0 C0")
show("C2-8 b probe E: a Delimiter set before a PHYSICAL collection (HID l.2135 forbids it only on an Application collection)", E)
E2 = H("A9 01 09 05 09 04 A9 00 05 01 A1 01 " + GP_TAIL + " " + BTN2 + " C0")
show("C2-8 b: a Delimiter set before the APPLICATION collection's usage (refused by both)", E2)
F = H("05 01 09 05 A1 01 " + "A4 B4 " * 45 + GP_TAIL + " " + BTN2 + " C0")
show("C2-8 a probe F: 45 Push/Pop pairs inside the collection (each Pop expands to 25 bytes)", F)
for tag, rc in (("BEFORE", OLD), ("AFTER", NEW)):
    v, info = rc.select(F, 0, 64); p = rc.project(info, F, 0)
    print("  %s: projection length %s" % (tag, "None (over the 1,024-byte cap: LONG)" if p is None else len(p)))
# ---------------------------------------------------------------- C2-9
DP = H("05 01 09 05 A1 01 05 01 09 90 09 91 09 92 09 93 15 00 25 01 75 01 95 04 81 02 " + BTN2 + " C0")
show("C2-9 a gamepad whose cross is the four HUT D-pad usages 0x90-0x93 (unchanged by design: Domanda 9)", DP)
