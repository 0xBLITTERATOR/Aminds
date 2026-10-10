#!/usr/bin/env python3
"""R0536 (specs/barrier_instrument.md 6.4-6.6) - THE SITTING'S PASS RULE P1-P6 and the recorded tables, from the two K-BAR captures.

    python3 -I -B bar_sitting_rule.py logs/r0536_B1.log logs/r0536_B2.log

Validity only, pre-declared (spec 6.5): P1 release, P2 Part A complete, P3 coherence (chk=0), P4 the shadow is sound in every valid window,
P5 at least 8 of the 12 windows t=65..120 s valid in each boot (late == fields, throttled=0x00000000), P6 the grammar on each original.
Everything else is RECORDED, NOT JUDGED: the Part A lines, isar0/ctr decoded, per valid window and pooled the cpl per class, the A/A
difference delta_C = cpl_A - cpl_B (printed, never subtracted), C_1 and C_3 by ADR-0075 D7.4 (C_k = cpl_k - (cpl_A + cpl_B)/2 - xsv_k/lines_k)
with D7.5's disclosed ON-only lower bound cal x nbv_k / lines_k beside them, X per ON class, x_d, w_t, rl/rounds, lag, the spreads, and the
predictions Y1-Y6 of spec 6.6 marked confirmed or falsified with their numbers (a falsified prediction is a finding for Francesco, not a
failed sitting). No threshold on C or X, no attribution, no cross-image term.
Exit 0 if P1-P6 hold on both boots, 1 if one fails, 2 on usage.
"""
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
WINDOWS = list(range(65, 121, 5))                       # the status lines at t=65s ... t=120s: 12 windows
ORDER = [("rt-%s" % d, "1", str(c)) for c in (1, 2, 3) for d in ("mon", "spin", "dmb", "sev")] + \
        [("ping-mon", "1", "1"), ("ping-spin", "1", "1"), ("star-mon", "2", "12"), ("star-spin", "2", "12"),
         ("star-mon", "3", "123"), ("star-spin", "3", "123")]
B2 = re.compile(r"^\[BAR\] A (\S+) k=([123]) w=([123]+) n=(\d+) min=(\d+) p50=(\d+) p99=(\d+) max=(\d+) xd50=(\d+) xd99=(\d+) xdmax=(\d+) "
                r"chk=(\d+|-) to=(\d+)$")
ONF = ["nf", "cpl", "lines", "nbv", "xsv", "x50", "x99", "xmax", "lag", "to", "ms", "rd"]


def num(x):
    return None if x == "-" else int(x)


def parse(path):
    raw = open(path, "rb").read().decode("utf-8", errors="replace")
    lines = [l.rstrip("\r") for l in raw.split("\n")]
    banners = [i for i, l in enumerate(lines) if l.startswith("=== Aminds IMAGE:")]
    start = banners[-1] if banners else 0
    body = lines[start:]
    b = {"path": path, "banner": lines[start] if banners else "", "smp": [], "bar": [], "status": {}, "all_status": [], "body": body}
    for l in body:
        if l.startswith("[SMP] "):
            b["smp"].append(l)
        elif l.startswith("[BAR]"):
            b["bar"].append(l)
        elif l.startswith("[R0449 KS] t="):
            t = int(re.match(r"^\[R0449 KS\] t=(\d+)s", l).group(1))
            b["all_status"].append((t, l))
            b["status"][t] = l
    return b


def bar_field(l):
    m = re.search(r" bar: A=(\S+) B=(\S+) 1=(\S+) 3=(\S+) xd=(\S+) wt=(\S+) rl=(\d+)/(\d+) dead=0x([0-7])", l)
    if not m:
        return None
    f = {}
    for k, g in (("A", 1), ("B", 2), ("1", 3), ("3", 4)):
        v = m.group(g).split("/")
        f[k] = dict(zip(ONF, [num(x) for x in v]))
    f["xd"] = [int(x) for x in m.group(5).split("/")]
    f["wt"] = [int(x) for x in m.group(6).split("/")]
    f["rl"], f["rounds"], f["dead"] = int(m.group(7)), int(m.group(8)), int(m.group(9), 16)
    return f


def aw(l):
    mf = re.search(r" aw: fields=(\d+)", l)
    ml = re.search(r" late=(\d+)", l)
    mt = re.search(r" throttled=(0x[0-9A-Fa-f]{8})", l)
    return (int(mf.group(1)) if mf else None, int(ml.group(1)) if ml else None, mt.group(1) if mt else None)


def valid(l):
    f, la, th = aw(l)
    return f is not None and la == f and th == "0x00000000"


def main():
    if len(sys.argv) != 3 or not all(os.path.isfile(p) for p in sys.argv[1:]):
        print(__doc__)
        sys.exit(2)
    boots = [parse(p) for p in sys.argv[1:]]
    P = {}
    why = {k: [] for k in ("P1", "P2", "P3", "P4", "P5", "P6")}
    for bi, b in enumerate(boots, 1):
        tag = "boot %d" % bi
        # P6
        r = subprocess.run(["bash", os.path.join(HERE, "check_log_grammar.sh"), b["path"]], capture_output=True, text=True)
        if r.returncode != 0:
            why["P6"].append("%s: check_log_grammar.sh fails: %s" % (tag, r.stdout.strip().splitlines()[0] if r.stdout.strip() else "rc %d" % r.returncode))
        cfg = b["banner"]
        for tok in ("kickstart=yes", "smp=on", "smp-bar=on", "disk=State of the Art (Spaceballs).adf"):
            if tok not in cfg:
                why["P6"].append("%s: the banner lacks '%s' (the capture is attributed by it)" % (tag, tok))
        # P1
        if not b["all_status"] or any(" smp=3/3 " not in l for _, l in b["all_status"]):
            why["P1"].append("%s: a status line without smp=3/3 (or none)" % tag)
        if any("WARNING smp:" in l for l in b["body"]) or any(l.startswith("[SMP] FATAL") for l in b["smp"]) or any("no arrival" in l for l in b["smp"]):
            why["P1"].append("%s: a WARNING smp:, a [SMP] FATAL or a no-arrival line" % tag)
        arr = [l for l in b["smp"] if re.match(r"^\[SMP\] core [123]: arrived ", l)]
        if len(arr) != 3:
            why["P1"].append("%s: %d [SMP] core lines 'arrived' (want 3)" % (tag, len(arr)))
        # P2, P3
        b1 = [l for l in b["bar"] if l.startswith("[BAR] A id ")]
        b2 = [B2.match(l) for l in b["bar"] if B2.match(l)]
        voids = [l for l in b["bar"] if " void reason=" in l]
        b5 = [l for l in b["bar"] if l.startswith("[BAR] B begin ")]
        if len(b1) != 1:
            why["P2"].append("%s: %d id lines" % (tag, len(b1)))
        if [(m.group(1), m.group(2), m.group(3)) for m in b2] != ORDER:
            why["P2"].append("%s: the variant lines are not the eighteen of spec 3.3 in order" % tag)
        if voids:
            why["P2"].append("%s: void line(s): %s" % (tag, voids[0]))
        for m in b2:
            n_, mn, p50, p99, mx, x50, x99, xmx, to = (int(m.group(i)) for i in (4, 5, 6, 7, 8, 9, 10, 11, 13))
            if n_ != 65536 or not (mn <= p50 <= p99 <= mx) or not (x50 <= x99 <= xmx) or to != 0:
                why["P2"].append("%s: %s w=%s: n=%d min/p50/p99/max %d/%d/%d/%d xd %d/%d/%d to=%d" % (tag, m.group(1), m.group(3), n_, mn, p50, p99, mx, x50, x99, xmx, to))
            if m.group(12) != "-" and int(m.group(12)) != 0:
                why["P3"].append("%s: %s w=%s chk=%s - a stale or torn data cell was read after the acquire" % (tag, m.group(1), m.group(3), m.group(12)))
        if sum(1 for m in b2 if m.group(12) != "-") != 16:
            why["P3"].append("%s: %d lines with a chk number (want 16)" % (tag, sum(1 for m in b2 if m.group(12) != "-")))
        if len(b5) != 1 or "workers=0x7 " not in b5[0]:
            why["P2"].append("%s: the B5 line is %s (want one, workers=0x7)" % (tag, b5))
        # P5, P4
        b["valid"] = [t for t in WINDOWS if t in b["status"] and valid(b["status"][t])]
        if len(b["valid"]) < 8:
            why["P5"].append("%s: %d of 12 windows valid (want >= 8): %s" % (tag, len(b["valid"]), b["valid"]))
        for t in b["valid"]:
            f = bar_field(b["status"][t])
            if f is None:
                why["P4"].append("%s t=%ds: no bar field" % (tag, t)); continue
            for k in ("1", "3"):
                c = f[k]
                if c["to"] != 0 or c["ms"] * 100 > c["rd"]:
                    why["P4"].append("%s t=%ds: class %s to=%d ms=%d rd=%d" % (tag, t, k, c["to"], c["ms"], c["rd"]))
            if f["dead"] != 0 or f["rounds"] == 0 or any(f[k]["nf"] < 40 for k in ("A", "B", "1", "3")):
                why["P4"].append("%s t=%ds: dead=0x%X rounds=%d nf=%s" % (tag, t, f["dead"], f["rounds"], [f[k]["nf"] for k in ("A", "B", "1", "3")]))
    for k in ("P1", "P2", "P3", "P4", "P5", "P6"):
        P[k] = not why[k]
        print("%s %s%s" % (k, "HOLDS" if P[k] else "FAILS", "" if P[k] else ": " + "; ".join(why[k][:6])))
    print()
    record(boots)
    sys.exit(0 if all(P.values()) else 1)


def record(boots):
    print("=== RECORDED, NOT JUDGED ===")
    print("Part A (cycles after the calibrated bracket; ticks for x_d):")
    print("  %-10s %1s %-3s | %s" % ("variant", "k", "w", " | ".join("boot %d: min/p50/p99/max  xd50/xd99/xdmax chk to" % i for i in range(1, len(boots) + 1))))
    pa = []
    for b in boots:
        pa.append({(m.group(1), m.group(3)): m for m in (B2.match(l) for l in b["bar"]) if m})
    for nm, k, w in ORDER:
        cells = []
        for d in pa:
            m = d.get((nm, w))
            cells.append("%s/%s/%s/%s  %s/%s/%s %s %s" % tuple(m.group(i) for i in (5, 6, 7, 8, 9, 10, 11, 12, 13)) if m else "-")
        print("  %-10s %1s %-3s | %s" % (nm, k, w, " | ".join(cells)))
    for i, b in enumerate(boots, 1):
        idl = next((l for l in b["bar"] if l.startswith("[BAR] A id ")), None)
        if not idl:
            continue
        isar0 = int(re.search(r"isar0=0x([0-9A-F]{16})", idl).group(1), 16)
        ctr = int(re.search(r"ctr=0x([0-9A-F]{16})", idl).group(1), 16)
        cal = re.search(r"cal_min=(\d+) cal_p50=(\d+) cal_max=(\d+)", idl).groups()
        print("boot %d: isar0=0x%016X (Atomic[23:20]=%d CRC32[19:16]=%d SHA2[15:12]=%d SHA1[11:8]=%d AES[7:4]=%d); ctr=0x%016X (CWG[27:24]=%d "
              "ERG[23:20]=%d DminLine[19:16]=%d IminLine[3:0]=%d); cal min/p50/max %s/%s/%s" % (
                  i, isar0, (isar0 >> 20) & 15, (isar0 >> 16) & 15, (isar0 >> 12) & 15, (isar0 >> 8) & 15, (isar0 >> 4) & 15,
                  ctr, (ctr >> 24) & 15, (ctr >> 20) & 15, (ctr >> 16) & 15, ctr & 15, *cal))
    print()
    print("Per valid window: cpl per class (A B 1 3), delta_C = cpl_A - cpl_B, C_k = cpl_k - (cpl_A+cpl_B)/2 - xsv_k/lines_k, the ON-only lower "
          "bound cal*nbv_k/lines_k, X p50/p99/max, mean X per boundary, x_d, w_t, rl/rounds, lag")
    pooled = {}
    for i, b in enumerate(boots, 1):
        cal = None
        b5 = next((l for l in b["bar"] if l.startswith("[BAR] B begin ")), None)
        if b5:
            cal = int(re.search(r" cal=(\d+)", b5).group(1))
        acc = {k: [0, 0, 0, 0] for k in ("A", "B", "1", "3")}          # sum cpl*lines, lines, xsv, nbv
        cs = {"1": [], "3": [], "d": []}
        for t in b.get("valid", []):
            f = bar_field(b["status"][t])
            if f is None or any(f[k]["cpl"] is None for k in ("A", "B", "1", "3")):
                print("  boot %d t=%3ds: incomplete window" % (i, t)); continue
            ca, cb = f["A"]["cpl"], f["B"]["cpl"]
            row = "  boot %d t=%3ds: cpl %d %d %d %d  dC=%+d" % (i, t, ca, cb, f["1"]["cpl"], f["3"]["cpl"], ca - cb)
            cs["d"].append(ca - cb)
            for k in ("1", "3"):
                c = f[k]
                ck = c["cpl"] - (ca + cb) / 2.0 - c["xsv"] / c["lines"]
                cs[k].append(ck)
                lb = (cal * c["nbv"] / c["lines"]) if cal is not None else float("nan")
                row += "  C_%s=%.1f (>= %.1f own)  X%s %d/%d/%d  X/b=%.1f lag=%d" % (k, ck, lb, k, c["x50"], c["x99"], c["xmax"],
                                                                                 c["xsv"] / c["nbv"] if c["nbv"] else 0.0, c["lag"])
            row += "  xd %s  wt %s  rl %d/%d=%.2f" % ("/".join(map(str, f["xd"])), "/".join(map(str, f["wt"])), f["rl"], f["rounds"],
                                                     f["rl"] / f["rounds"] if f["rounds"] else 0.0)
            print(row)
            for k in ("A", "B", "1", "3"):
                a = acc[k]
                a[0] += f[k]["cpl"] * f[k]["lines"]; a[1] += f[k]["lines"]
                if k in ("1", "3"):
                    a[2] += f[k]["xsv"]; a[3] += f[k]["nbv"]
        if acc["A"][1] and acc["B"][1]:
            pc = {k: acc[k][0] / acc[k][1] for k in acc if acc[k][1]}
            line = "  boot %d pooled (cpl weighted by lines; printed cpl is an integer quotient): cpl %.1f %.1f %.1f %.1f  dC=%+.1f" % (
                i, pc["A"], pc["B"], pc.get("1", 0), pc.get("3", 0), pc["A"] - pc["B"])
            for k in ("1", "3"):
                if acc[k][1]:
                    line += "  C_%s=%.1f" % (k, pc[k] - (pc["A"] + pc["B"]) / 2 - acc[k][2] / acc[k][1])
            print(line)
            for k in ("1", "3", "d"):
                if cs[k]:
                    print("  boot %d spread of %s across windows: min %.1f max %.1f" % (i, "C_" + k if k != "d" else "dC", min(cs[k]), max(cs[k])))
            pooled[i] = pc
    print()
    print("Predictions (spec 6.6) - recorded; a falsified one is a finding for Francesco:")
    for i, b in enumerate(boots, 1):
        d = {(m.group(1), m.group(3)): m for m in (B2.match(l) for l in b["bar"]) if m}
        g = lambda nm, w, idx: int(d[(nm, w)].group(idx)) if (nm, w) in d else None
        y1 = [g(nm, w, 6) for nm, w in (("ping-spin", "1"), ("rt-spin", "1"), ("rt-spin", "2"), ("rt-spin", "3"))]
        print("  boot %d Y1 ping-spin/rt-spin k=1 p50 in 60-300: %s %s" % (i, y1, "confirmed" if all(v is not None and 60 <= v <= 300 for v in y1) else "falsified"))
        p50s = [int(m.group(6)) for m in d.values()]
        print("  boot %d Y2 every p50 under 1507: max p50 %s %s" % (i, max(p50s) if p50s else None, "confirmed" if p50s and max(p50s) < 1507 else "falsified"))
        y3 = []
        for c in ("1", "2", "3"):
            s, m_ = d.get(("rt-sev", c)), d.get(("rt-mon", c))
            if s and m_:
                y3.append((int(s.group(7)) - int(s.group(6)) > int(m_.group(7)) - int(m_.group(6))) and int(s.group(6)) >= int(m_.group(6)))
        print("  boot %d Y3 rt-sev p99-p50 > rt-mon's and rt-sev p50 >= rt-mon p50 (cores 1-3): %s %s" % (i, y3, "confirmed" if y3 and all(y3) else "falsified"))
        s3 = g("star-mon", "123", 6)
        rm = [g("rt-mon", c, 6) for c in ("1", "2", "3")]
        print("  boot %d Y4 star-mon k=3 p50 %s above rt-mon k=1 p50 %s: %s" % (i, s3, rm, "confirmed" if s3 is not None and all(v is not None and s3 > v for v in rm) else "falsified"))
        idl = next((l for l in b["bar"] if l.startswith("[BAR] A id ")), None)
        if idl:
            isar0 = int(re.search(r"isar0=0x([0-9A-F]{16})", idl).group(1), 16)
            ctr = int(re.search(r"ctr=0x([0-9A-F]{16})", idl).group(1), 16)
            ok = ((isar0 >> 20) & 15) == 0 and ((ctr >> 20) & 15) == 4 and ((ctr >> 24) & 15) == 4
            print("  boot %d Y5 Atomic=0, ERG=CWG=4: %d, %d, %d %s" % (i, (isar0 >> 20) & 15, (ctr >> 20) & 15, (ctr >> 24) & 15, "confirmed" if ok else "falsified"))
        x50 = [bar_field(b["status"][t])["1"]["x50"] for t in b.get("valid", []) if bar_field(b["status"][t])]
        print("  boot %d Y6 X per boundary k=1, p50 under 1157 in every valid window: %s %s" % (i, x50, "confirmed" if x50 and max(x50) < 1157 else "falsified"))


if __name__ == "__main__":
    main()
