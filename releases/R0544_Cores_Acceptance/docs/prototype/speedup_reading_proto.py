#!/usr/bin/env python3
"""R0544 Gate 1 PROTOTYPE (non-normative; specs/cores_acceptance.md 2 is the specification). Reads ADR-0079 D7.5 for the shipped cores image (C) against R0540's Reference (R)
captures, plus the day-to-day control (R0540's F arm = P against R0543's S arm = S). Reuses R0540's reference_sitting_rule.py by path (import), changes nothing in it.
    python3 -I -B speedup_reading_proto.py CAPTURE x12      (roles from the BANNERS: r0540-bench-r = R, r0540-bench-f = P, r0543-bench-s = S, r0543-bench-f = C)
Prototype limits, stated: the status-line grammar checkers are NOT run (the specification runs R0540's on R and P, R0543's two on C and S); no --selftest; no identity proof.
"""
import importlib.util, os, sys
from fractions import Fraction
sys.dont_write_bytecode = True
R40 = os.environ.get("R0544_R40", "/home/francesco/projects/Aminds/releases/R0540_Cores_Allocation/tests/host/reference_sitting_rule.py")
spec = importlib.util.spec_from_file_location("r40", R40); m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
ROLE = {"r0540-bench-r": "R", "r0540-bench-f": "P", "r0543-bench-s": "S", "r0543-bench-f": "C"}
TOL_MED, TOL_MAX, MIN_CTL = 1, 2, 5          # A1's declared numbers (ADR-0083 D1.4): median |d| <= 1 point, every window |d| <= 2 points, at least 5 both-exact windows

def main(paths):
    caps = [m.parse_capture(p) for p in paths]
    by = {}
    for c in caps:
        role, title = ROLE.get(c["name"]), m.title_of(c["disk"])
        assert role and title, (c["path"], c["name"], c["disk"])
        by.setdefault(title, {}).setdefault(role, []).append(c)
    W = {}
    for k, name, _, stop in m.TITLES:
        for r in "RPSC":
            assert len(by[k][r]) == 1, (k, r)
            W[(k, r)] = m.windows_of(by[k][r][0], stop)
    print("=== R0544 speedup reading (PROTOTYPE): R = R0540's Reference, C = R0543's shipped cores image ===")
    amb = []
    for k, name, _, stop in m.TITLES:
        R, C = W[(k, "R")], W[(k, "C")]
        s = m.summarise(k, R, C)
        print("\n--- %s (%s, stop t=%ds): common windows %d; R exact %d, C exact %d, both exact %d, floor (R exact, C paced) %d" % (name, k, stop, len(s["ts"]), len(s["exR"]), len(s["exF"]), len(s["both"]), len(s["floor"])))
        print("    t     ratio R/C  late/fields R  late/fields C  class R/C      T_R   speedup")
        for t in s["ts"]:
            a, b = s["P"][t]; r = s["rows"][t]
            if r["cR"] == "exact" or r["cF"] == "exact" or k == "capricorn" and 185 <= t <= 205:
                print("    t=%-4d %3d/%-3d %6d/%-6d  %6d/%-6d  %s/%s  %7s  %s" % (t, a["ratio"], b["ratio"], a["late"], a["fields"], b["late"], b["fields"], r["cR"], r["cF"], "-" if r["T_R"] is None else r["T_R"], r["label"]))
        npaced = sum(1 for t in s["ts"] if s["rows"][t]["cR"] == "paced")
        print("    R paced (no speedup printed) in %d of %d common windows; ratio_C median %s min %s max %s; C exact in %d window(s)" % (npaced, len(s["ts"]), m.num(s["medF"]), s["minF"], s["maxF"], len(s["exF"])))
        if s["exF"]:
            amb.append("A2 %s: C exact in %d window(s) %s" % (k, len(s["exF"]), s["exF"][:6]))
        if k == "sota":
            print("    HEADLINE: floors in the R-exact windows: " + (", ".join("t=%d %s" % (t, m.dec(s["rows"][t]["speedup"], 3)) for t in s["floor"]) or "none") + "; no figure in the other %d" % npaced)
        elif k == "capricorn":
            tw = [t for t in s["ts"] if 185 <= t <= 200]
            ok = tw and all(s["rows"][t]["cR"] == "exact" and s["rows"][t]["cF"] == "paced" for t in tw)
            if ok:
                mR = Fraction(sum(s["P"][t][0]["ratio"] for t in tw), len(tw)); mC = Fraction(sum(s["P"][t][1]["ratio"] for t in tw), len(tw))
                per = [s["rows"][t]["speedup"] for t in tw]
                print("    HEADLINE (heavy phase t=185-200, %d windows, R exact and C paced in each): mean ratio R %s, C %s; FLOOR = mean_C / mean_R = %s (per-window floors %s; their median %s)" % (
                    len(tw), m.dec(mR, 2), m.dec(mC, 2), m.dec(mC / mR, 3), ", ".join(m.dec(x, 3) for x in per), m.dec(m.median(per), 3)))
            else:
                print("    HEADLINE (heavy phase): not every window t=185-200 is R exact and C paced: no heavy-phase floor")
        else:
            print("    HEADLINE: " + ("no speedup figure: R paced in every common window" if not s["exR"] else "floors in %d window(s)" % len(s["floor"])))
    print("\n--- day-to-day control (ADR-0083 D1.4): P = R0540's F arm (the shipped image of 2026-10-11) against S = R0543's S arm (main before the flip, 2026-10-14), windows where BOTH are exact ---")
    print("    title      both-exact windows   median(S-P)   min    max   verdict")
    for k, name, _, stop in m.TITLES:
        P, S = W[(k, "P")], W[(k, "S")]
        ts = [t for t in sorted(P) if t in S and m.klass(P[t]) == "exact" and m.klass(S[t]) == "exact"]
        d = [S[t]["ratio"] - P[t]["ratio"] for t in ts]
        if len(ts) < MIN_CTL:
            v = "INDETERMINATE (%d < %d windows)" % (len(ts), MIN_CTL); amb.append("A1 %s: %s" % (k, v))
        else:
            med = m.median(d)
            good = abs(med) <= TOL_MED and max(abs(x) for x in d) <= TOL_MAX
            v = "holds (|median| <= %d, every |d| <= %d)" % (TOL_MED, TOL_MAX) if good else "FAILS"
            if not good: amb.append("A1 %s: control fails (median %s, max |d| %d)" % (k, med, max(abs(x) for x in d)))
        print("    %-10s %5d                %-12s  %4s %4s   %s" % (k, len(ts), "-" if not d else m.num(m.median(d)) if isinstance(m.median(d), Fraction) else m.median(d), min(d) if d else "-", max(d) if d else "-", v))
        if k == "capricorn":
            tw = [t for t in ts if 185 <= t <= 200]
            print("      heavy phase t=185-200, (t, P, S): %s" % [(t, P[t]["ratio"], S[t]["ratio"]) for t in tw])
    print("\nREADING: " + ("UNAMBIGUOUS (A1 and A2 do not fire)" if not amb else "AMBIGUOUS: " + "; ".join(amb)))
    return 0 if not amb else 4

if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
