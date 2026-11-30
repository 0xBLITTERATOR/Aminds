# Domanda 7 b: the worst interface that ONE call can walk in full: one joystick collection, 4 candidate Report IDs (the TOORID bound), each a 63-byte report (504 bits of fields, the 64-byte copy bound),
# written as many small Input items so that the descriptor is about 1,000 bytes (OP_DESC_MAX 1,024) and every projection is about as long; the first three candidates constant-only (STRUCT, a walk each), the fourth with
# hat and two buttons (DRIVEN). The unedited C walk is timed on this host (aarch64, -O2) as in the earlier probes: one walk per projection, and one walk over the raw descriptor as a stand-in for a linear pass.
import sys, subprocess
sys.dont_write_bytecode = True
sys.path.insert(0, "/home/francesco/aminds-build/r0576-7b-scratch")
import rc3 as rc
H = rc.H
HP = subprocess.Popen(["./harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def T(d, reps=20000):
    HP.stdin.write("T %s %d\n" % (d.hex(), reps)); HP.stdin.flush(); return HP.stdout.readline().strip()
def section(rid, last):
    s = H("85 %02X 75 01" % rid)
    if last:
        s += H("05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 15 00 25 01 75 01 95 02 81 02 75 01")
        bits = 504 - 4 - 2
    else:
        bits = 504
    n = 0
    while bits > 0:
        c = min(9, bits); s += bytes([0x95, c, 0x81, 0x03]); bits -= c; n += 1
    return s
d = H("05 01 09 05 A1 01") + b"".join(section(k + 1, k == 3) for k in range(4)) + b"\xC0"
print("descriptor bytes", len(d))
res = rc.predict(d, 64)
print([(r["verdict"], r["rid"], r["ncand"], r["plen"]) for r in res])
v, info = rc.select(d, 64)
print("select:", v, [(c[0], c[1], c[2], c[3]) for c in info["cands"]])
tot = 0.0; n = 0
for (rid, ref, bits, ln) in info["cands"]:
    p = rc.project(info, d, rid)
    line = T(p); tot += float(line.split()[2]); n += 1
    print("  candidate %d: projection %d bytes: %s" % (rid, len(p), line))
print("%d walks over the projections: %.2f us total on this host" % (n, tot))
print("one walk over the raw descriptor (a stand-in for one pass-1 or one projection pass):", T(d))
