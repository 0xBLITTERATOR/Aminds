# R0576 Gate 2 attempt 2 scratch probes. Loads the release's rdesc_check.py by path (read-only) and drives ./harness (the unedited C walk + decoder).
import importlib.util, subprocess, sys
import sys; sys.dont_write_bytecode=True; sys.path.insert(0,"/home/francesco/aminds-build/r0576-7b-scratch"); import rc3 as rc

H = rc.H
HP = subprocess.Popen(["./harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def C(cmd, nlines=1):
    HP.stdin.write(cmd + "\n"); HP.stdin.flush()
    return [HP.stdout.readline().strip() for _ in range(nlines)]
def proj_of(d, coll=0, mps=64, cand_index=0):
    v, info = rc.select(d, mps)
    assert v == "ok", v
    r = info["cands"][cand_index][0]
    return rc.project(info, d, r)
def show(name, d, mps=64):
    print("==", name, "len", len(d))
    for r in rc.predict(d, mps):
        print("  script:", rc.pad_line(1, 1, r, len(d), mps))

GP_TAIL = "05 01 09 39 15 00 25 07 75 04 95 01 81 42 75 04 95 01 81 01"   # hat (4) + 4 pad
# A. EXTUSAGE bound at the Usage item, not at the Main item
A = H("05 01 09 05 A1 01 " + GP_TAIL + " 05 01 0B 30 00 01 00 05 09 15 00 26 FF 00 75 08 95 01 81 02 19 01 29 01 25 01 75 01 95 01 81 02 75 07 95 01 81 01 C0")
show("A extended GD X followed by Usage Page 9 before its Input", A)

# B. ID-less Input in ANOTHER collection, joystick with ID 1
MOUSE_NOID = rc.MOUSE
GP1 = H("05 01 09 05 A1 01 85 01 " + GP_TAIL + " 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 01 95 06 81 01 C0")
B = MOUSE_NOID + GP1
show("B mouse with no Report ID, then a gamepad with ID 1", B)

# C. A foreign Input report (ID 2, 100 bytes) longer than MPS on the same interface
VEND = H("06 00 FF 09 01 A1 01 85 02 09 01 15 00 26 FF 00 75 08 95 64 81 02 C0")
Cd = GP1 + VEND
show("C gamepad ID 1 (3 bytes) + vendor Input ID 2 (101 bytes) on MPS 64", Cd, 64)

# D. W8 repair by FIELD size when the item is narrower than the field
D = H("05 01 09 05 A1 01 09 30 09 31 15 00 25 FF 75 10 95 02 81 02 05 09 19 01 29 02 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0")
show("D 16-bit X/Y with 15 00 25 FF", D)

# E. Delimiter before a non-Application collection
E = H("05 01 09 05 A1 01 A9 01 09 01 09 02 A9 00 A1 00 " + GP_TAIL + " 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0 C0")
show("E Delimiter set before a Physical collection (SPEC OP-4.1/OP-1.5: MALFORMED)", E)

# F. A projection longer than 1,024 bytes (Pop expanded to 25 bytes)
F = H("05 01 09 05 A1 01 " + "A4 B4 " * 45 + GP_TAIL + " 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0")
show("F 45 Push/Pop pairs inside the collection", F)

# G. Collection 0 refused (EXTUSAGE), collection 1 a good pad
G = H("05 01 09 05 A1 01 85 01 1B 01 00 09 00 2B 02 00 09 00 " + GP_TAIL + " 75 01 95 02 81 02 C0") + H("05 01 09 04 A1 01 85 02 " + GP_TAIL + " 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 06 95 01 81 01 C0")
show("G two joystick collections, the first EXTUSAGE", G)
