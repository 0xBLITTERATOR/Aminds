# R0576 Gate 2 attempt 3: GENERATIVE-TRUTH fuzz. Descriptors are generated with a KNOWN layout (offsets, sizes, intended ranges) per joystick
# collection, wrapped in Push/Pop, interleaved foreign-ID Inputs, re-declared IDs, Delimiter sets, agreeing 4-byte usages, foreign top-level
# collections of random lengths and W8-shaped maxima of widths 1/2/4. For every DRIVEN record of rc3.predict the map is compared with the
# truth; every interface with a DRIVEN record is checked for: all its Input reports <= mps, distinct slot IDs. Determinism: predict twice.
import sys, random
sys.dont_write_bytecode = True
sys.path.insert(0, "/home/francesco/aminds-build/r0576-7b-scratch")
import rc3 as rc
H = rc.H
R = random.Random(int(sys.argv[1]) if len(sys.argv) > 1 else 3576)
N = int(sys.argv[2]) if len(sys.argv) > 2 else 20000

def it(prefix, v, w):
    sc = {0: 0, 1: 1, 2: 2, 4: 3}[w]
    return bytes([prefix | sc]) + ((v & ((1 << (8 * w)) - 1)).to_bytes(w, "little") if w else b"")

class Coll:
    def __init__(s, rid):
        s.rid = rid; s.b = bytearray(); s.cur = {}; s.truth = {"hat": None, "x": None, "y": None, "b": []}; s.ids = set()
    def add_bits(s, r, n):
        o = s.cur.get(r, 0); s.cur[r] = o + n; return o

def max_item(intended, size):
    """a Logical Maximum item for an intended unsigned maximum, sometimes W8-shaped. returns bytes and the value the Pi SHOULD hold."""
    opts = []
    if intended <= 0x7F: opts.append((it(0x24, intended, 1), intended))
    if intended <= 0xFF: opts.append((it(0x24, intended, 1), intended))          # W8 shape when >= 0x80: the Pi must read it unsigned
    if intended <= 0x7FFF: opts.append((it(0x24, intended, 2), intended))
    if intended <= 0xFFFF: opts.append((it(0x24, intended, 2), intended))
    opts.append((it(0x24, intended, 4), intended))
    return R.choice(opts)

def gen_field(c, kind, glob):
    """append one field of kind to collection c under its rid; glob tracks what Globals are 'in force' (we always re-declare what we need)."""
    r = c.rid
    if kind == "hat":
        lo = R.choice([0, 1]); hi = lo + 7
        c.b += H("05 01 09 39") + it(0x14, lo, 1) + it(0x24, hi, 1) + H("75 04 95 01 81 42")
        off = c.add_bits(r, 4)
        if c.truth["hat"] is None: c.truth["hat"] = (off, 4, lo, hi)
    elif kind == "xy":
        size = R.choice([8, 8, 16, 4])
        if R.random() < 0.25 and size in (8, 16):        # signed
            m = (1 << (size - 1)) - 1
            mn_b, mn = it(0x14, -m, 1 if size == 8 else 2), -m
            mx_b, mx = it(0x24, m, 1 if size == 8 else 2), m
        else:
            intended = R.choice([(1 << size) - 1, (1 << size) - 1, 127 if size >= 8 else 15, 255 if size >= 8 else 15])
            mn_b, mn = it(0x14, 0, R.choice([1, 2])), 0
            mx_b, mx = max_item(intended, size)
        sep = R.random() < 0.3
        ext = R.random() < 0.2
        ux = (H("0B 30 00 01 00") if ext else H("09 30"))
        delim = R.random() < 0.15
        if delim:
            ux = H("A9 01") + ux + H("09 32 A9 00")
        pushwrap = R.random() < 0.3
        pre = H("05 01") + mn_b + mx_b + it(0x74, size, 1)
        if pushwrap:
            # declare the globals, Push, scribble other globals inside, Pop, then the field relying on the RESTORED globals
            c.b += pre + H("A4") + H("15 81 25 7F 75 03 26 00 10") + H("B4")
            pre = b""
        if sep:
            c.b += pre + ux + H("95 01 81 02") + H("09 31 95 01 81 02")
        else:
            c.b += pre + ux + H("09 31 95 02 81 02")
        ox = c.add_bits(r, size); oy = c.add_bits(r, size)
        if c.truth["x"] is None: c.truth["x"] = (ox, size, mn, mx)
        if c.truth["y"] is None: c.truth["y"] = (oy, size, mn, mx)
    elif kind == "btn":
        n = R.choice([2, 2, 4, 8, 12])
        c.b += H("05 09 19 01") + it(0x28, n, 1) + H("15 00 25 01 75 01") + it(0x94, n, 1) + H("81 02")
        o = c.add_bits(r, n)
        for k in range(n):
            if len(c.truth["b"]) < 2: c.truth["b"].append((o + k, 1))
    elif kind == "pad":
        n = R.choice([1, 3, 4, 8, 16])
        c.b += H("75 01") + it(0x94, n, 1) + H("81 01")
        c.add_bits(r, n)
    elif kind == "vend":
        n = R.choice([1, 2, 4, 8])
        c.b += H("06 00 FF 09 01 75 08") + it(0x94, n, 1) + H("81 02")
        c.add_bits(r, 8 * n)

def gen_joy(rid, foreign_ids, mps):
    c = Coll(rid)
    c.b += H("05 01") + bytes([0x09, R.choice([4, 5])]) + H("A1 01")
    if rid: c.b += bytes([0x85, rid])
    kinds = R.sample(["hat", "xy", "btn"], 3) if R.random() < .8 else R.sample(["hat", "btn"], 2)
    if R.random() < 0.5: kinds.insert(R.randrange(len(kinds) + 1), "pad")
    for k in kinds:
        if rid and foreign_ids and R.random() < 0.25:     # a foreign-ID Input inside the collection, then back to our ID (W2/W4)
            f = R.choice(foreign_ids)
            c.b += bytes([0x85, f]) + H("06 00 FF 09 01 75 08") + it(0x94, R.choice([1, 2, 3]), 1) + H("81 02") + bytes([0x85, rid])
            c.ids.add(f)
        gen_field(c, k, None)
    if R.random() < 0.3:
        gen_field(c, R.choice(["xy", "btn", "hat"]), None)  # a second X/Y or hat: the walk keeps the FIRST
    c.b += H("C0")
    return c

stats = {"n": 0, "drv": 0, "mis": 0, "big": 0, "nondet": 0, "dup": 0, "refused_valid": {}}
examples = []
for t in range(N):
    mps = R.choice([8, 16, 32, 64, 64, 64, 512])
    nj = R.choice([1, 1, 1, 2, 3])
    use_ids = nj > 1 or R.random() < 0.5
    ids = R.sample(range(1, 256), 12) if use_ids else []
    joy_ids = ids[:nj] if use_ids else [0]
    foreign = ids[nj:nj + 3] if use_ids else []
    d = b""; colls = []
    if use_ids and R.random() < 0.4:                       # a foreign top-level collection before
        f = R.choice(foreign) if foreign else 200
        d += H("06 00 FF 09 01 A1 01") + bytes([0x85, f]) + H("75 08") + it(0x94, R.choice([1, 7, 15, 62, 63, 64, 100]), 1) + H("81 02 C0")
    for k in range(nj):
        c = gen_joy(joy_ids[k], foreign, mps); colls.append(c); d += bytes(c.b)
    if use_ids and R.random() < 0.4:
        f = R.choice(foreign) if foreign else 201
        d += H("05 0C 09 01 A1 01") + bytes([0x85, f]) + H("75 10") + it(0x94, R.choice([1, 2, 30, 40]), 1) + H("81 00 C0")
    if len(d) > 1024: continue
    stats["n"] += 1
    res = rc.predict(d, mps)
    if res != rc.predict(d, mps): stats["nondet"] += 1
    # true report lengths, per ID, of the WHOLE descriptor (independent: from the walk-free tally of our generator would miss the foreign colls;
    # use a tiny independent tally here)
    its = rc.short_items(d); rid = 0; bits = {}; size = count = 0; stack = []
    for (_, ty, tag, sc, data) in its:
        v = rc.item_data(data)
        if ty == 1 and tag == 7: size = v
        elif ty == 1 and tag == 9: count = v
        elif ty == 1 and tag == 8: rid = v
        elif ty == 1 and tag == 10: stack.append((size, count, rid))
        elif ty == 1 and tag == 11: size, count, rid = stack.pop()
        elif ty == 0 and tag == 8: bits[rid] = bits.get(rid, 0) + size * count
    lens = {r: (1 if r else 0) + (b + 7) // 8 for r, b in bits.items()}
    driven = [x for x in res if x["verdict"] == "driven"]
    if driven:
        if max(lens.values()) > mps:
            stats["big"] += 1; examples.append(("report>mps but driven", d.hex(), mps, lens))
        rids = [x["rid"] for x in driven]
        if len(set(rids)) != len(rids) or (len(rids) > 1 and 0 in rids):
            stats["dup"] += 1; examples.append(("dup ids", d.hex(), rids))
    for x in res:
        c = colls[x["coll"]] if x["coll"] < len(colls) else None
        if x["verdict"] == "driven":
            stats["drv"] += 1
            m = x["map"]; tr = c.truth
            if x["rid"] != c.rid:
                stats["mis"] += 1; examples.append(("wrong rid", d.hex(), x["rid"], c.rid)); continue
            bad = []
            if tr["hat"]:
                if not m["hat"]["found"] or (m["hat"]["off"], m["hat"]["size"], m["hmin"], m["hmax"]) != tr["hat"]: bad.append(("hat", m["hat"], m["hmin"], m["hmax"], tr["hat"]))
            elif m["hat"]["found"]: bad.append(("hat spurious",))
            for a, lo, hi in (("x", "xmin", "xmax"), ("y", "ymin", "ymax")):
                if tr[a]:
                    if not m[a]["found"] or (m[a]["off"], m[a]["size"], m[lo], m[hi]) != tr[a]: bad.append((a, m[a], m[lo], m[hi], tr[a]))
                elif m[a]["found"]: bad.append((a + " spurious",))
            for k in range(2):
                if k < len(tr["b"]):
                    if not m["b"][k]["found"] or (m["b"][k]["off"], m["b"][k]["size"]) != tr["b"][k]: bad.append(("b%d" % k, m["b"][k], tr["b"][k]))
            if bad:
                stats["mis"] += 1
                if len(examples) < 30: examples.append(("MISREAD", d.hex(), mps, x["coll"], bad))
        elif c is not None:
            stats["refused_valid"][x["verdict"]] = stats["refused_valid"].get(x["verdict"], 0) + 1
print(stats)
for e in examples[:12]:
    print(e)
