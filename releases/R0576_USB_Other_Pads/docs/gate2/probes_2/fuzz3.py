# I. differential fuzz: rdesc_check.walk() against the unedited C walk, on raw descriptors and on the script's projections; and the identity property (OP-5.5) on C.
import importlib.util, subprocess, random
spec = importlib.util.spec_from_file_location("rc", "/home/francesco/aminds-build/r0576-gate0-wt/releases/R0576_USB_Other_Pads/docs/gate1/rdesc_check.py")
rc = importlib.util.module_from_spec(spec); spec.loader.exec_module(rc)
HP = subprocess.Popen(["/home/francesco/aminds-build/r0576-resp2-scratch/harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def cwalk(d):
    HP.stdin.write("W %s\n" % (d.hex() or "")); HP.stdin.flush(); return HP.stdout.readline().strip()
def fmt(m):
    f = lambda k: "%d@%d/%d" % (int(m[k]["found"]), m[k]["off"], m[k]["size"])
    return "ok=%d rid=%d hat=%s[%d,%d] x=%s[%d,%d] y=%s[%d,%d] b0=%d@%d/%d b1=%d@%d/%d" % (int(m["ok"]), m["rid"], f("hat"), m["hmin"], m["hmax"], f("x"), m["xmin"], m["xmax"], f("y"), m["ymin"], m["ymax"],
        int(m["b"][0]["found"]), m["b"][0]["off"], m["b"][0]["size"], int(m["b"][1]["found"]), m["b"][1]["off"], m["b"][1]["size"])
def item(prefix, v, width):
    sc = {0: 0, 1: 1, 2: 2, 4: 3}[width]
    return bytes([prefix | sc]) + (v & ((1 << (8 * width)) - 1)).to_bytes(width, "little") if width else bytes([prefix])
import sys
SEED = int(sys.argv[1]) if len(sys.argv) > 1 else 576
N = int(sys.argv[2]) if len(sys.argv) > 2 else 3000
R = random.Random(SEED)
def body(n, rid=True, pushpop=True, delim=True):
    out = b""
    for _ in range(n):
        k = R.randrange(14)
        w = R.choice([1, 1, 2, 4])
        if k == 0: out += item(0x04, R.choice([1, 9, 1, 9, 0xFF00]), R.choice([1, 2]))
        elif k == 1: out += item(0x14, R.choice([0, -1, -127, 1, 0x81]), w)
        elif k == 2: out += item(0x24, R.choice([7, 8, 255, 0xFF, 127, 65535, 1]), w)
        elif k == 3: out += item(0x74, R.choice([1, 4, 8, 16, 3]), 1)
        elif k == 4: out += item(0x94, R.choice([1, 2, 3, 8, 20, 255]), 1)
        elif k == 5 and rid: out += item(0x84, R.choice([1, 2, 3]), 1)
        elif k == 6: out += item(0x08, R.choice([0x30, 0x31, 0x39, 0x01, 0x32]), R.choice([1, 1, 2]))
        elif k == 7: out += item(0x18, R.choice([1, 0x30]), 1) + (item(0x28, R.choice([2, 8, 0x31]), 1) if R.random() < .8 else b"")
        elif k in (8, 9, 10): out += item(0x80, R.choice([0x02, 0x03, 0x42, 0x01, 0x06]), 1)
        elif k == 11: out += item(0x90 if R.random() < .5 else 0xB0, 0x02, 1)
        elif k == 12 and pushpop: out += b"\xA4" + body(R.randrange(1, 5), rid, False, delim) + b"\xB4"
        elif k == 13 and delim: out += b"\xA9\x01" + item(0x08, R.choice([0x30, 0x31, 0x39]), 1) + item(0x08, R.choice([0x32, 0x35]), 1) + b"\xA9\x00"
    return out
def w8_shaped(d):
    """independent scan of a descriptor WITHOUT Push/Pop: is there an Input item read under lmin >= 0 and a negative lmax written in 1 or 2 bytes (the W8 shape)?"""
    i, lmin, lmax, w = 0, 0, 0, 4
    while i < len(d):
        p = d[i]; n = 4 if (p & 3) == 3 else (p & 3); dat = d[i + 1:i + 1 + n]; i += 1 + n
        if p & 0xFC == 0x14: lmin = rc.item_data_signed(dat)
        elif p & 0xFC == 0x24: lmax, w = rc.item_data_signed(dat), n
        elif p & 0xFC == 0x80 and lmin >= 0 and lmax < 0 and w < 4: return True
    return False
n_w8 = w8_bad = 0
mism_raw = mism_proj = ident_bad = n_proj = n_ident = 0
examples = []
for t in range(N):
    simple = t % 3 == 0
    d = bytes.fromhex("05010905A101") + body(R.randrange(3, 25), rid=not simple, pushpop=not simple, delim=not simple) + b"\xC0"
    if len(d) > 1024: continue
    a, b = fmt(rc.walk(d)), cwalk(d)
    if a != b:
        mism_raw += 1; examples.append(("raw", d.hex(), a, b))
    v, info = rc.select(d, 0, 64)
    if v == "ok":
        for (r, ref, bits, length) in info["cands"]:
            if ref: continue
            p = rc.project(info, d, r)
            if p is None: continue
            n_proj += 1
            a, b = fmt(rc.walk(p)), cwalk(p)
            if a != b:
                mism_proj += 1; examples.append(("proj", p.hex(), a, b))
            if simple and len(info["cands"]) == 1:
                if w8_shaped(d):
                    # the one named repair (C2-3): the projection's maximum is the item-width unsigned value, never negative, and nothing else of the map differs
                    n_w8 += 1
                    mp = rc.walk(p); mo = rc.walk(d)
                    for f, lo, hi in (("hat", "hmin", "hmax"), ("x", "xmin", "xmax"), ("y", "ymin", "ymax")):
                        if mp[lo] >= 0 and mp[hi] < 0 and mp[f]["found"]: w8_bad += 1; examples.append(("w8", d.hex(), fmt(mp), fmt(mo)))
                    continue
                n_ident += 1
                if cwalk(d) != b:
                    ident_bad += 1; examples.append(("ident", d.hex(), cwalk(d), b))
print("seed", SEED, "descriptors", N, "W8-shaped single-collection cases", n_w8, "W8 repairs not applied", w8_bad)
print("raw mismatches:", mism_raw, " projection mismatches:", mism_proj, "of", n_proj, " identity failures:", ident_bad, "of", n_ident)
for e in examples[:4]: print(e)
