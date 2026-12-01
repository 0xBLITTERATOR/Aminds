#!/usr/bin/env python3
"""R0576 Gate 3, the model cross-check (SPEC OP-12.2: "the script's decode is cross-checked at Gate 3 against the C piece on the corpus"; FPJ of OP-18.4: the reader's prediction
rows would be wrong if the script and the C piece disagreed).

Usage: python3 -I check_pad_model.py <pad_xcheck binary> <rdesc_check.py> [--fuzz N]     exit 0 when every line agrees

It feeds the SAME bytes and MPS to the C piece (am_hid_select + am_hid_select_project + the unedited walk, through pad_xcheck) and to docs/gate1/rdesc_check.py's predict()
(the independent Python model reviewed at Gate 2), and compares the whole predicted PADCLS line (verdict, app, rid, cand, extra, len, mps, f), and for DRIVEN the winning map and the
winning projection BYTE FOR BYTE. Inputs: the model's own fixtures, the two descriptors of the receiver typed from logs/r0574_s3b_f.log (rdesc records of slot 2 if 1 and if 2), the
MPS boundaries, and a seeded random fuzz of descriptors with several collections, Report IDs, Push/Pop, Delimiters, 4-byte usages and long counts.
DECLARED DIVERGENCE (Gate 3 finding G3-M1, docs/gate3_record.txt): an item of the RESERVED type 3 (prefix bits 3:2 = 11) is skipped by the C piece, as the unedited walk skips it
(am_hid_descriptor.c, `default: /* reserved type */`) and as SPEC OP-5.2 reads (Collection, End Collection and Input are Main items, type 0); the Python model's select() handles a type-3
item in its Main branch. The fuzz therefore never emits a type-3 item; the C piece's behaviour on one is pinned by a typed case of T-SEL, not by this comparison.
"""
import importlib.util
import random
import subprocess
import sys


def load_model(path):
    spec = importlib.util.spec_from_file_location("rdesc_check_model", path)
    m = importlib.util.module_from_spec(spec)
    sys.dont_write_bytecode = True
    spec.loader.exec_module(m)
    return m


def py_line(rc, d, mps):
    r = rc.predict(d, mps)[0]
    app = "none" if r["app"] is None else "%x:%x" % (r["app"][0], r["app"][1])
    s = "coll=0/%d verdict=%s app=%s rid=%d cand=%d extra=%d len=%d/%d mps=%d f=0x%02x" % (
        r["ncoll"], r["verdict"], app, r["rid"], r["ncand"], max(0, r["ncoll"] - 1), len(d), r["plen"], mps, r["f"])
    if r["verdict"] == "driven":
        m = r["map"]
        s += " map=%d,%d,%d/%d,%d,%d/%d,%d,%d,%d/%d,%d,%d,%d/%d,%d,%d/%d,%d,%d proj=" % (
            m["rid"], int(m["hat"]["found"]), m["hat"]["off"], m["hat"]["size"], m["hmin"], m["hmax"],
            int(m["x"]["found"]), m["x"]["off"], m["x"]["size"], m["xmin"], m["xmax"],
            int(m["y"]["found"]), m["y"]["off"], m["y"]["size"], m["ymin"], m["ymax"],
            int(m["b"][0]["found"]), m["b"][0]["off"], int(m["b"][1]["found"]), m["b"][1]["off"])
        sc = [0] * 256
        v, info = rc.select(d, mps, sc)
        s += rc.project(info, d, r["rid"]).hex()
    return s


H = bytes.fromhex
RECV_IF1 = H("050c0901a101850319002a3c031500263c03950175108100c005010980a101850205011981298315002501950375018102950175058101c005010906a101850105071500250119002977957875018102c005010902a10185060901a1000509150025011901290575019505810295038101050116018026ff7f093009317510950281061581257f0938750895018106050c0a380295018106c0c006ffff0901a10185050901150026ff00750895038102c0")
RECV_IF2 = H("06ffff0902a10109021580257f95407508b102c0")


def item(prefix, v, width):
    sc = {0: 0, 1: 1, 2: 2, 4: 3}[width]
    return bytes([prefix | sc]) + (v & ((1 << (8 * width)) - 1)).to_bytes(width, "little") if width else bytes([prefix])


def gen(R):
    """a random descriptor: 1-3 top-level collections of random kinds, bodies of every item kind the selection reads; never a reserved-type item (G3-M1).
    A third of the descriptors carry no Report ID item (so that an ID-less Input is not MALFORMED by C2-4 and more of them reach the walk); a few are the boundary shapes
    of TOORID (five IDs), PUSHDEEP (five nested Pushes) and LONG (a projection over 1,024 bytes by Pop expansion)."""
    noid = R.random() < .34
    shape = R.randrange(40)
    if shape == 0:
        return H("05 01 09 05 A1 01 75 08 95 01") + b"".join(bytes([0x85, i, 0x81, 0x02]) for i in range(1, R.choice([5, 6]) + 1)) + b"\xC0"
    if shape == 1:
        return b"\xA4" * R.choice([4, 5]) + H("05 01 09 05 A1 01 05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 25 01 75 01 95 02 81 02 C0") + b"\xB4" * 4
    if shape == 2:
        return H("05 01 09 05 A1 01") + b"\xA4\xB4" * R.choice([3, 40, 45]) + H("05 01 09 39 15 00 25 07 75 04 95 01 81 42 05 09 19 01 29 02 25 01 75 01 95 02 81 02 C0")
    def body(n, depth=0):
        out = b""
        for _ in range(n):
            k = R.randrange(20)
            w = R.choice([1, 1, 2, 4])
            if k == 0: out += item(0x04, R.choice([1, 9, 1, 9, 0xFF00, 0x0C]), R.choice([1, 2]))
            elif k == 1: out += item(0x14, R.choice([0, -1, -127, 1, 0x81, 0]), w)
            elif k == 2: out += item(0x24, R.choice([7, 8, 255, 0xFF, 127, 65535, 1, 0x80]), w)
            elif k == 3: out += item(0x74, R.choice([1, 4, 8, 16, 3, 0, 32, 300]), R.choice([1, 1, 2]))
            elif k == 4: out += item(0x94, R.choice([1, 2, 3, 8, 20, 255, 256, 0]), R.choice([1, 1, 2]))
            elif k == 5 and not noid: out += item(0x84, R.choice([1, 2, 3, 4, 5, 1, 2]), 1)
            elif k == 6: out += item(0x08, R.choice([0x30, 0x31, 0x39, 0x01, 0x32, 0x90]), R.choice([1, 1, 2]))
            elif k == 7: out += item(0x18, R.choice([1, 0x30]), 1) + (item(0x28, R.choice([2, 8, 0x31]), 1) if R.random() < .8 else b"")
            elif k in (8, 9, 10, 11): out += item(0x80, R.choice([0x02, 0x03, 0x42, 0x01, 0x06]), 1)
            elif k == 12: out += item(0x90 if R.random() < .5 else 0xB0, 0x02, 1)
            elif k == 13 and depth < 2: out += b"\xA4" + body(R.randrange(1, 5), depth + 1) + b"\xB4"
            elif k == 14: out += b"\xA9\x01" + item(0x08, R.choice([0x30, 0x31, 0x39]), 1) + item(0x08, R.choice([0x32, 0x35]), 1) + b"\xA9\x00"
            elif k == 15: out += item(0x08, R.choice([0x00010030, 0x00090001, 0x00010039]), 4)
            elif k == 16 and R.random() < .2: out += item(0x18, 1, 4)
            elif k == 17 and depth < 2: out += b"\xA1\x00" + body(R.randrange(1, 6), depth + 1) + b"\xC0"
            elif k == 18: out += b"\x05\x09\x19\x01\x29\x02\x15\x00\x25\x01\x75\x01\x95\x02\x81\x02"
            elif k == 19: out += b"\x05\x01\x09\x39\x15\x00\x25\x07\x75\x04\x95\x01\x81\x42"
        return out
    d = b""
    for _ in range(R.choice([1, 1, 1, 2, 2, 3])):
        kind = R.choice([4, 5, 5, 2, 6, 8])
        page = R.choice([1, 1, 1, 9])
        d += item(0x04, page, 1) + item(0x08, kind, 1) + b"\xA1\x01" + body(R.randrange(2, 22)) + b"\xC0"
    if R.random() < .05:
        d = d[:-1]                                    # unbalanced
    return d


def main(argv):
    if len(argv) < 3:
        print(__doc__)
        return 2
    xc, model = argv[1], argv[2]
    nfuzz = int(argv[argv.index("--fuzz") + 1]) if "--fuzz" in argv else 4000
    rc = load_model(model)
    cases = []
    for name in ("CPRO", "MOUSE", "D1", "TWOID", "XY255", "RC256", "UMAXMIN", "DELIM", "TWOCOLL", "SAMEID", "RC256B", "PAGE_A", "PAGE_B"):
        for mps in (8, 16, 64, 512):
            cases.append((name, getattr(rc, name), mps))
    for bits in (64, 72, 80, 504, 505, 512, 513):
        for rid in (0, 1):
            for mps in (8, 64, 512):
                cases.append(("gamepad(%d,%d)" % (bits, rid), rc.gamepad(bits, rid=rid), mps))
    cases.append(("RECV_IF1", RECV_IF1, 16))
    cases.append(("RECV_IF2", RECV_IF2, 8))
    R = random.Random(576)
    for t in range(nfuzz):
        d = gen(R)
        if len(d) <= 1100:
            cases.append(("fuzz%d" % t, d, R.choice([8, 16, 64, 64, 512])))
    p = subprocess.Popen([xc], stdin=subprocess.PIPE, stdout=subprocess.PIPE, text=True)
    out, _ = p.communicate("".join("%d %s\n" % (mps, d.hex()) for (_, d, mps) in cases))
    clines = out.splitlines()
    bad = 0
    verdicts = {}
    for (name, d, mps), cl in zip(cases, clines):
        pl = py_line(rc, d, mps)
        v = pl.split(" verdict=")[1].split()[0]
        verdicts[v] = verdicts.get(v, 0) + 1
        if cl != pl:
            bad += 1
            if bad <= 12:
                print("[FAIL] %s mps=%d bytes=%s\n   C:      %s\n   model:  %s" % (name, mps, d.hex(), cl, pl))
    ok = len(clines) == len(cases) and bad == 0
    print("model cross-check: %d descriptors (%d fixtures, receiver if1/if2, %d fuzz), %d differ; verdicts %s" % (
        len(cases), len(cases) - nfuzz, nfuzz, bad, " ".join("%s:%d" % kv for kv in sorted(verdicts.items()))))
    print("[PASS] the C piece equals the model on every line" if ok else "[FAIL] the C piece and the model disagree")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
