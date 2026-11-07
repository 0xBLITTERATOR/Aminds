#!/usr/bin/env python3
"""R0552 Gate 0 (research, Roadmap §6): the K-image reading of Spooky Town - which core is late, and by how much.

Usage:  k_spooky_reading.py <capture> [<capture> ...]     (one K boot per capture, Spooky Town to t >= 375)
        k_spooky_reading.py --selftest                     (the known-input check on R0542's committed sitting (c) capture)

The rule (declared in docs/gate0_research.md section 5 before any capture exists; recorded, not judged):
  - the [CK] grammar and the window validity are R0542's (ADR-0081 D14), read by R0542's own functions (read_k, window), reused by
    import: a window is VALID iff late == fields, throttled = 0, at least 80 counted intervals of each class, cross-check <= 1e-3;
  - for every VALID window it prints, in PMCCNTR cycles per line at 1.5 GHz:
      T_P   core 0's line with Denise on core 1 (the shipped schedule)
      W_P   core 0's waits on core 1 inside T_P (fq + wrap + merge ticks of the P class, converted by the class's own cyc/ticks)
      O_P   = T_P - W_P, core 0's own work (the bus process, Paula, the rest)
      D_1   core 1's busy cycles per replay (one replay = one line's record)
      T_S   core 0's line with Denise inline (the serial class), for context
    and the share of B = 96,450 (the tripwire's bar, ADR-0077 D4: one PAL line of real time on this A72) that each takes;
  - a window's label: "core 0 over" iff O_P > B; "core 1 over" iff D_1 > B; "waits" iff W_P / T_P >= 5 %; otherwise "within";
  - nothing here is a verdict on a release; the figures go to the Gate 0 record.
"""
import os, sys
sys.dont_write_bytecode = True   # the import below must not leave __pycache__ in R0542's tree
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, "../../../.."))
sys.path.insert(0, os.path.join(ROOT, "releases/R0542_Denise_Core1_Board/tests/host"))
import cores_sitting_rule as k   # noqa: E402  (R0542's reader: read_k, window, T_BAR)

B = k.T_BAR
WAIT_SHARE = Fraction(5, 100)


def figures(w):
    P, one = w["P"], w["1"]
    g = lambda m, i: int(m.group(i))
    lines, cyc, ticks = g(P, 4), g(P, 5), g(P, 6)
    wait_ticks = g(P, 12) + g(P, 14) + g(P, 16)
    W = Fraction(wait_ticks * cyc, ticks * lines) if ticks and lines else None
    rp, bc = int(one.group(2)), one.group(4)
    D1 = Fraction(int(bc), rp) if (bc != "-" and rp and one.group(10) == "ok") else None
    TP, TS = w["TP"], w["TS"]
    O = TP - W if (TP is not None and W is not None) else None
    labels = []
    if O is not None and O > B:
        labels.append("core 0 over")
    if D1 is not None and D1 > B:
        labels.append("core 1 over")
    if W is not None and TP and W / TP >= WAIT_SHARE:
        labels.append("waits")
    return {"TP": TP, "W": W, "O": O, "D1": D1, "TS": TS, "labels": labels or ["within"]}


def pct(x):
    return "-" if x is None else "%5.1f%%" % (100 * float(x) / B)


def read(cap, out=print):
    b = k.read_k(cap)
    out("capture %s: image %s; grammar %s; last status t=%s; FATAL %d; WARNING %d" % (
        os.path.basename(cap), b["name"], "PASS" if b["grammar"] else "FAIL (" + b["grammar_why"] + ")", b["last_t"], len(b["fatal"]), len(b["warn"])))
    out("   t   valid  T_P      W_P     O_P      D_1      T_S       O_P/B   D_1/B   W_P/T_P  label")
    rows = []
    for tt in sorted({t for (t, c) in b["ck"]}):
        w = k.window(b, tt)
        if w is None:
            out("%4d   (a line of the window is missing)" % tt)
            continue
        f = figures(w)
        f["t"], f["valid"] = tt, w["valid"]
        rows.append(f)
        fm = lambda x: "-" if x is None else "%7.0f" % float(x)
        out("%4d   %-5s %s  %s  %s  %s  %s   %s  %s  %s   %s%s" % (
            tt, "yes" if w["valid"] else "no", fm(f["TP"]), fm(f["W"]), fm(f["O"]), fm(f["D1"]), fm(f["TS"]),
            pct(f["O"]), pct(f["D1"]), ("%5.1f%%" % (100 * float(f["W"] / f["TP"]))) if f["W"] is not None and f["TP"] else "    -",
            ", ".join(f["labels"]), "" if w["valid"] else "   [" + "; ".join(w["why"]) + "]"))
    return b, rows


def selftest():
    cap = os.path.join(ROOT, "releases/R0542_Denise_Core1_Board/tests/target/sitting_c/c1-k-capricorn.log")
    lines = []
    _, rows = read(cap, out=lines.append)
    r185 = next(r for r in rows if r["t"] == 185)
    ok = True
    # R0542's own reading of this capture (rule_c.out): T_P = 80591.63, T_S = 127311.5, 47176 busy cycles per replay, valid
    checks = [("t=185 valid", r185["valid"]),
              ("t=185 T_P = 80591.63 (R0542 rule_c.out)", abs(float(r185["TP"]) - 80591.63) < 0.01),
              ("t=185 T_S = 127311.5 (R0542 rule_c.out)", abs(float(r185["TS"]) - 127311.5) < 0.1),
              ("t=185 D_1 = 47176 busy cycles per replay (R0542 rule_c.out)", round(float(r185["D1"])) == 47176),
              ("t=185 W_P > 0 (ww = 109/2695 ticks)", r185["W"] is not None and r185["W"] > 0),
              ("t=185 label within (Capricorn One meets the bar)", r185["labels"] == ["within"])]
    for name, c in checks:
        print("[%s] %s" % ("PASS" if c else "FAIL", name))
        ok = ok and c
    return 0 if ok else 1


if __name__ == "__main__":
    if len(sys.argv) == 2 and sys.argv[1] == "--selftest":
        sys.exit(selftest())
    if len(sys.argv) < 2:
        print(__doc__)
        sys.exit(2)
    for c in sys.argv[1:]:
        read(c)
