# R0576 Gate 2 attempt 3 scratch probes: the four mechanisms of revision 3, on a COPY of rdesc_check.py (rc3.py, sha256 6d3eeab0...)
# and the unedited C walk + decoder (./harness built from the worktree's src/hal/usbhid, sha256 7cf62b45..., 666d92b1...).
import sys, subprocess
sys.dont_write_bytecode = True
sys.path.insert(0, "/home/francesco/aminds-build/r0576-resp3-scratch")
import rc3 as rc
H = rc.H
HP = subprocess.Popen(["./harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def C(cmd, n=1):
    HP.stdin.write(cmd + "\n"); HP.stdin.flush()
    return [HP.stdout.readline().strip() for _ in range(n)]
def proj(d, coll=0, mps=64, ci=0):
    v, info = rc.select(d, coll, mps); assert v == "ok", v
    return rc.project(info, d, info["cands"][ci][0])
def show(name, d, mps=64):
    print("==", name, "(%d bytes, mps %d)" % (len(d), mps))
    for r in rc.predict(d, mps):
        extra = ""
        if r.get("map"):
            m = r["map"]; extra = " x=[%d..%d] y=[%d..%d] h=[%d..%d]" % (m["xmin"], m["xmax"], m["ymin"], m["ymax"], m["hmin"], m["hmax"])
        print("   ", rc.pad_line(1, 1, r, len(d), mps) + extra)
def dec(name, d, rep, coll=0, mps=64):
    p = proj(d, coll, mps)
    m, sw = C("D %s %s" % (p.hex(), rep.replace(" ", "")), 2)
    print("    %s: report %s -> %s   [%s]" % (name, rep, sw, m))
BT2 = "05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01"
GPT = "05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 95 01 81 01"

print("######## (b) W8 repair: width, signedness, Push/Pop, Logical vs Physical")
# b1: 8-bit field, maximum written in TWO bytes FF FF (the item's width unsigned = 65,535 > the field's 255)
b1 = H("05 01 09 05 A1 01 09 30 09 31 15 00 26 FF FF 75 08 95 02 81 02 " + BT2 + " C0")
show("b1 8-bit X/Y, `15 00 26 FF FF`", b1)
print("    bare walk (Pico):", C("D %s %s" % (b1.hex(), "808000"), 2)[1], "at centre")
dec("Pi centre", b1, "80 80 00"); dec("Pi full right/back", b1, "FF FF 00"); dec("Pi full left/fwd", b1, "00 00 00")
# b2: 4-bit hat written with `25 FF`? no: a 4-bit X/Y with `25 FF` (255 > 15)
b2 = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 04 95 02 81 02 " + BT2 + " C0")
show("b2 4-bit X/Y, `15 00 25 FF`", b2)
print("    bare walk (Pico):", C("D %s %s" % (b2.hex(), "8800"), 2)[1], "at centre 8,8")
dec("Pi centre 8,8", b2, "88 00"); dec("Pi full 15,15", b2, "FF 00")
# b3: Push/Pop carrying the width: `25 FF` (w1) pushed, `26 FF 03` inside, Pop, then the X/Y relying on the restored max
b3 = H("05 01 09 05 A1 01 15 00 25 FF 75 08 A4 26 FF 03 75 10 05 01 09 32 95 01 81 02 B4 05 01 09 30 09 31 95 02 81 02 " + BT2 + " C0")
show("b3 Push(25 FF) ... 26 FF 03 ... Pop, X/Y after the Pop", b3)
print("    projection:", proj(b3).hex())
dec("Pi centre", b3, "0000 80 80 00"); dec("Pi extreme", b3, "0000 FF FF 00")
# b4: Logical Maximum BEFORE Logical Minimum, and a minimum that changes to negative after a repair
b4 = H("05 01 09 05 A1 01 25 FF 15 00 09 30 75 08 95 01 81 02 15 81 09 31 81 02 " + BT2 + " C0")
show("b4 `25 FF 15 00` X, then `15 81` Y (max still the `25 FF`)", b4)
print("    projection:", proj(b4).hex())
# b5: Physical extents W8-shaped, Logical fine: no repair, no effect
b5 = H("05 01 09 05 A1 01 09 30 09 31 15 00 26 FF 00 35 00 45 FF 75 08 95 02 81 02 " + BT2 + " C0")
show("b5 Physical `35 00 45 FF`, Logical `15 00 26 FF 00`", b5)
print("    projection == identity-shaped?", proj(b5)[25:] == b5[4:])
# b6: 4-byte maximum 0xFFFFFFFF with min 0 (width 4: not repaired)
b6 = H("05 01 09 05 A1 01 09 30 09 31 15 00 27 FF FF FF FF 75 08 95 02 81 02 " + BT2 + " C0")
show("b6 `27 FF FF FF FF` (width 4)", b6)
# b7: repair then the snapshot at a Pop restores a non-W8 max, then an Input: no stale repaired value
b7 = H("05 01 09 05 A1 01 15 00 25 7F 75 08 A4 25 FF 05 01 09 32 95 01 81 02 B4 09 30 09 31 95 02 81 02 " + BT2 + " C0")
show("b7 Push(25 7F) 25 FF Z Pop X/Y", b7)
# b8: a hat written `15 00 25 FF`?? no: hat 4-bit with `15 01 25 08` and an X/Y with `25 FF` in between, the hat after (maximum restored by an item)
b8 = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 08 95 02 81 02 09 39 25 07 75 04 95 01 81 42 75 04 95 01 81 01 " + BT2 + " C0")
show("b8 X/Y `25 FF` then a hat `25 07`", b8)
print("    projection:", proj(b8).hex())

print("######## (a) the report-length table: IDs 0..255, no ID, outside collections, boundaries")
GP = lambda rid: H("05 01 09 05 A1 01 85 %02X " % rid + GPT + " " + BT2 + " C0")
VEN = lambda rid, n: H("06 00 FF 09 01 A1 01 85 %02X 09 01 15 00 26 FF 00 75 08 95 %02X 81 02 C0" % (rid, n))
show("a1 gamepad ID 255", GP(255))
show("a2 gamepad ID 1 + vendor ID 255 of 63 data bytes (64 with ID)", GP(1) + VEN(255, 63))
show("a3 gamepad ID 1 + vendor ID 255 of 64 data bytes (65 with ID)", GP(1) + VEN(255, 64))
show("a4 `85 FF` then `86 00 01` (ID 256)", H("05 01 09 05 A1 01 85 FF 86 00 01 ") + H(GPT + " " + BT2 + " C0"))
# Inputs outside any collection (depth 0) with the gamepad's ID: shared?
a5 = GP(1) + H("85 01 75 08 95 05 81 01")
show("a5 a depth-0 Input of ID 1 after the gamepad collection", a5)
a6 = GP(1) + H("85 02 75 08 95 46 81 01")
show("a6 a depth-0 Input of ID 2 of 70 bytes (no collection)", a6)
# no IDs: the single report sums all Inputs (nested non-app collection included)
a7 = H("05 01 09 05 A1 01 " + GPT + " " + BT2 + " A1 02 75 08 95 3D 81 01 C0 C0")
show("a7 no IDs, a nested Logical collection of 61 bytes: report 64 bytes", a7)
a8 = H("05 01 09 05 A1 01 " + GPT + " " + BT2 + " A1 02 75 08 95 3E 81 01 C0 C0")
show("a8 the same, 62 bytes: report 65", a8)
# a report exactly MPS at mps 8 with ID
show("a9 gamepad ID 1 + vendor ID 2 of 7 data bytes at mps 8", GP(1) + VEN(2, 7), 8)
show("a10 gamepad ID 1 + vendor ID 2 of 8 data bytes at mps 8", GP(1) + VEN(2, 8), 8)
# saturation with sizes 0xFFFFFFFF on ID 0 entry (no-ID descriptor)
show("a11 no-ID gamepad + a no-ID vendor collection of Size/Count 0xFFFFFFFF", H("05 01 09 05 A1 01 " + GPT + " " + BT2 + " C0 06 00 FF 09 01 A1 01 77 FF FF FF FF 97 FF FF FF FF 81 02 C0"))
# Feature/Output reports long: not counted (they do not travel on the interrupt IN pipe)
show("a12 gamepad ID 1 + a Feature report ID 2 of 200 bytes", GP(1) + H("06 00 FF 09 01 A1 01 85 02 09 01 75 08 96 C8 00 B1 02 C0"))

print("######## (c) the budget: an 8-joystick adapter, with and without a status report per joystick")
ad = b"".join(GP(k + 1) for k in range(8))
show("c1 8 joysticks, one ID each", ad)
ad2 = b"".join(H("05 01 09 04 A1 01 85 %02X 06 00 FF 09 01 75 08 95 02 81 02 85 %02X " % (2 * k + 1, 2 * k + 2) + GPT + " " + BT2 + " C0") for k in range(8))
show("c2 8 joysticks, each a 2-byte vendor status report (own ID) BEFORE its joystick report", ad2)
ad3 = b"".join(H("05 01 09 04 A1 01 85 %02X " % (2 * k + 1) + GPT + " " + BT2 + " 85 %02X 06 00 FF 09 01 75 08 95 02 81 02 C0" % (2 * k + 2)) for k in range(8))
show("c3 the same with the status report AFTER the joystick report", ad3)
ad4 = b"".join(GP(k + 1) for k in range(9))
show("c4 9 joysticks", ad4)

print("######## (d) refusal classes")
show("d1 coll 0 TOORID, coll 1 good", H("05 01 09 05 A1 01 85 01 81 02 85 02 81 02 85 03 81 02 85 04 81 02 85 05 81 02 C0") + GP(6))
show("d2 coll 0 good, a vendor coll with Report ID 0 item after it", GP(1) + H("06 00 FF 09 01 A1 01 85 00 C0"))
show("d3 coll 0 good, a vendor coll with a long item after it", GP(1) + H("06 00 FF 09 01 A1 01 FE 01 00 00 C0"))
show("d4 coll 0 good, coll 1 with an unclosed Delimiter", GP(1) + H("05 01 09 05 A1 01 85 02 A9 01 09 30 " + GPT + " C0"))
show("d5 coll 0 good, coll 1 FIELDBIG, coll 2 good", GP(1) + H("05 01 09 05 A1 01 85 02 75 01 96 00 01 81 01 " + GPT + " " + BT2 + " C0") + GP(3))
show("d6 Mouse w/o ID only (NOTJOY with app)", rc.MOUSE)
show("d7 a top-level collection with no Usage", H("05 01 A1 01 " + GPT + " " + BT2 + " C0"))
show("d8 descriptor-level MULTIPKT where coll 0 has TOORID", H("05 01 09 05 A1 01 85 01 81 02 85 02 81 02 85 03 81 02 85 04 81 02 85 05 81 02 C0") + VEN(9, 100))
