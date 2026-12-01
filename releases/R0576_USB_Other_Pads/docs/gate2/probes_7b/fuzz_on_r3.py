# I. differential fuzz: rdesc_check.walk() against the unedited C walk, on raw descriptors and on the script's projections; and the identity property (OP-5.5) on C.
import importlib.util, subprocess, random
import sys; sys.dont_write_bytecode=True; sys.path.insert(0,"/home/francesco/aminds-build/r0576-7b-scratch"); import rc3 as rc

HP = subprocess.Popen(["./harness"], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
def cwalk(d):
    HP.stdin.write("W %s\n" % (d.hex() or "")); HP.stdin.flush(); return HP.stdout.readline().strip()
def fmt(m):
    f = lambda k: "%d@%d/%d" % (int(m[k]["found"]), m[k]["off"], m[k]["size"])
    return "ok=%d rid=%d hat=%s[%d,%d] x=%s[%d,%d] y=%s[%d,%d] b0=%d@%d/%d b1=%d@%d/%d" % (int(m["ok"]), m["rid"], f("hat"), m["hmin"], m["hmax"], f("x"), m["xmin"], m["xmax"], f("y"), m["ymin"], m["ymax"],
        int(m["b"][0]["found"]), m["b"][0]["off"], m["b"][0]["size"], int(m["b"][1]["found"]), m["b"][1]["off"], m["b"][1]["size"])
def item(prefix, v, width):
    sc = {0: 0, 1: 1, 2: 2, 4: 3}[width]
    return bytes([prefix | sc]) + (v & ((1 << (8 * width)) - 1)).to_bytes(width, "little") if width else bytes([prefix])
R = random.Random(576)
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
mism_raw = mism_proj = ident_bad = n_proj = n_ident = 0
examples = []
for t in range(3000):
    simple = t % 3 == 0
    d = bytes.fromhex("05010905A101") + body(R.randrange(3, 25), rid=not simple, pushpop=not simple, delim=not simple) + b"\xC0"
    if len(d) > 1024: continue
    a, b = fmt(rc.walk(d)), cwalk(d)
    if a != b:
        mism_raw += 1; examples.append(("raw", d.hex(), a, b))
    v, info = rc.select(d, 64)
    if v == "ok":
        for (r, ref, bits, length) in info["cands"]:
            if ref: continue
            p = rc.project(info, d, r); n_proj += 1
            a, b = fmt(rc.walk(p)), cwalk(p)
            if a != b:
                mism_proj += 1; examples.append(("proj", p.hex(), a, b))
            if simple and len(info["cands"]) == 1:
                n_ident += 1
                if cwalk(d) != b:
                    ident_bad += 1; examples.append(("ident", d.hex(), cwalk(d), b))
print("raw mismatches:", mism_raw, " projection mismatches:", mism_proj, "of", n_proj, " identity failures:", ident_bad, "of", n_ident)
for e in examples[:4]: print(e)
