#!/usr/bin/env python3
"""R0538 Gate 3 - the PARITY CHECK (specs/go_no_go_computation.md section 7, "Gate 3 also runs", AC3/AC4): the four-capture run of go_no_go.py
against the section 2.6 / 4 / 5 / 9 values of the specification (the Gate 1 prototype's numbers, as the blind Gate 2 recomputed them), tolerance
5e-5 on G, bars and components, and against the harness's own --preview for the decisive window (1.648 / 76,432 / 20,018).

    python3 -I -B parity_go_no_go.py LOG1 LOG2 LOG3 LOG4

The VERDICT IS NOT ASSERTED in advance: no expected "GO" appears here. Exit 0 if every compared number agrees, 1 if one differs, 2 on usage.
This is a rehearsal's check; it writes no file and records nothing in any document.
"""
import importlib.util
import os
import re
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
TOL = 5e-5 + 1e-9                 # the specification's tolerance (the SPEC values are rounded to 4-5 decimals)
CYC = 0.06                        # cycle quantities the SPEC gives to 0.1 (or to the unit): half a unit of the last digit
spec = importlib.util.spec_from_file_location("go_no_go", os.path.join(HERE, "go_no_go.py"))
G = importlib.util.module_from_spec(spec)
spec.loader.exec_module(G)

SPEC_VALUES = [
    # (name, getter key, SPEC value, tolerance, SPEC reference)
    ("S", "S", 125938.1, CYC, "SPEC 9"),
    ("T4(max)", "T", 76431.5, CYC, "SPEC 9"),
    ("G", "G", 1.6477, TOL, "SPEC 4 V0 / 9"),
    ("bar S/96450", "bar", 1.3057, TOL, "SPEC 4 V0 / 9"),
    ("c1 boot-to-boot", "c1", 0.01930, TOL, "SPEC 2.6"),
    ("c2 A/A", "c2", 0.00301, TOL, "SPEC 2.6"),
    ("c3 C", "c3", 0.01939, TOL, "SPEC 2.6"),
    ("c4 x_d", "c4", 0.00369, TOL, "SPEC 2.6"),
    ("c5 cal", "c5", 0.00118, TOL, "SPEC 2.6"),
    ("c6 closure", "c6", 0.00288, TOL, "SPEC 2.6"),
    ("c7 grain", "c7", 0.00198, TOL, "SPEC 2.6"),
    ("c8 allowance", "c8", 0.09765, TOL, "SPEC 2.6"),
    ("delta_stat", "stat", 0.05142, TOL, "SPEC 2.6"),
    ("delta_quad", "quad", 0.02801, TOL, "SPEC 2.6"),
    ("delta", "delta", 0.14907, TOL, "SPEC 2.6"),
    ("G - delta", "gmd", 1.4986, TOL, "SPEC 9"),
    ("margin G - bar", "marg", 0.3420, TOL, "SPEC 4 V0"),
    ("slack 96450 - T", "slack", 20018.5, CYC, "SPEC 5 / 9"),
    ("slack % of T", "slack_T", 0.2619, 5e-5, "SPEC 5 (26.19 %)"),
    ("slack % of line", "slack_line", 0.2076, 5e-5, "SPEC 5 (20.76 %)"),
    ("C* break-even", "Cstar", 20625.0, 0.5, "SPEC 5"),
    ("s* beside-core", "sstar", 42844.0, 0.5, "SPEC 5"),
    ("T(8192)", "T8192", 76804.0, 0.5, "SPEC 5"),
]
V_TABLE = [  # SPEC 4: (id, G, bar, G - bar, G - delta - bar)
    ("V0", 1.6477, 1.3057, 0.3420, 0.1929), ("V1", 1.6558, 1.3057, 0.3501, 0.2010), ("V2", 1.5489, 1.3057, 0.2432, 0.0941),
    ("V3", 1.6477, 1.3333, 0.3144, 0.1653), ("V4", 1.5489, 1.3333, 0.2156, 0.0665), ("V5", 1.6514, 1.3057, 0.3457, 0.1966),
    ("V6", 1.6455, 1.3057, 0.3398, 0.1907), ("V7", 1.6406, 1.3057, 0.3348, 0.1858), ("V8", 1.6477, 1.3057, 0.3420, 0.3420),
    ("V9", 1.6477, 1.3057, 0.3420, 0.0000),
]
MARGINS = [20018.5, 20250.8, 20294.6, 22811.2, 24591.8]          # SPEC 9, the five smallest cycle margins
TITLE_ROWS = {"sota": (90, 1.6853, 1.2556), "wb13": (30, 1.6464, 1.1291)}   # blind Gate 2 / SPEC revision-2 table, M3


def main(argv):
    paths = argv[1:]
    if len(paths) != 4:
        sys.stderr.write(__doc__)
        return 2
    code, text, ev = G.real_run(paths)
    ctx, H = ev["ctx"], ev["H"]
    be = G.breakevens(ctx, H)
    rows, _wbar, _uT = G.variants(ctx, ev)
    got = {"S": ev["S"], "T": ev["T"], "G": ev["G"], "bar": ev["bar"], "stat": ev["stat"], "quad": ev["quad"], "delta": ev["delta"],
           "gmd": ev["G"] - ev["delta"], "marg": ev["G"] - ev["bar"], "slack": be["slack"], "slack_T": be["slack_T"], "slack_line": be["slack_line"],
           "Cstar": be["C"], "sstar": be["s"], "T8192": be["T_valid"]}
    for k in range(1, 9):
        got["c%d" % k] = ev["comp"][k]
    bad = 0

    def line(name, want, have, tol, ref):
        nonlocal bad
        ok = have is not None and abs(have - want) <= tol
        bad += 0 if ok else 1
        print("%-5s %-26s spec %12.5f tool %12.5f diff %+10.6f (tol %g) [%s]" % ("OK" if ok else "DIFF", name, want, have if have is not None else float("nan"),
                                                                              (have - want) if have is not None else float("nan"), tol, ref))
    print("== parity: go_no_go.py on the four captures against the SPEC (the verdict is not compared) ==")
    for name, key, want, tol, ref in SPEC_VALUES:
        line(name, want, got[key], tol, ref)
    print("-- section 4 variants (G, bar, G - bar, G - delta - bar)")
    for (vid, g, b, gb, gdb), (rid, _n, Gv, barv, dv) in zip(V_TABLE, rows):
        assert vid == rid
        have = (Gv, barv, Gv - barv, G.zero(Gv - dv - barv))
        for nm, w, h in zip(("G", "bar", "G-bar", "G-delta-bar"), (g, b, gb, gdb), have):
            line("%s %s" % (vid, nm), w, h, TOL, "SPEC 4")
    print("-- section 9: the five smallest cycle margins")
    for want, r in zip(MARGINS, sorted(ctx["recs"], key=lambda r: (r["mc"], r["t"], r["gi"]))[:5]):
        line("m_c %s t=%d" % (r["title"], r["t"]), want, r["mc"], CYC, "SPEC 9")
    print("-- the heaviest phase and the selectors")
    ok = (H["title"], H["t"]) == ("capricorn", 195) and ev["agree"]
    bad += 0 if ok else 1
    print("%-5s heaviest by cycles = %s t=%d, selectors %s (spec: Capricorn One t=195, both selectors)" % (
        "OK" if ok else "DIFF", H["title"], H["t"], "agree" if ev["agree"] else "DISAGREE"))
    print("-- per-title heaviest windows (SPEC revision 2, M3)")
    for t, (tt, gg, bb) in TITLE_ROWS.items():
        Ht = min(ctx["by_rec_title"][t], key=lambda r: (r["mc"], r["t"], r["gi"]))
        e = G.evaluate(ctx, Ht)
        okk = Ht["t"] == tt
        bad += 0 if okk else 1
        print("%-5s %s t=%d (spec t=%d)" % ("OK" if okk else "DIFF", t, Ht["t"], tt))
        line("%s G" % t, gg, e["G"], TOL, "blind Gate 2")
        line("%s bar" % t, bb, e["bar"], TOL, "blind Gate 2")
    print("-- the windows over the bar: 0 of 65, 22, 35 at g4 x max (SPEC 9)")
    for t, n in (("sota", 65), ("capricorn", 22), ("wb13", 35)):
        rs = ctx["by_rec_title"][t]
        over = sum(1 for r in rs if r["T"][4, "max"] > G.BAR_CYC)
        okk = over == 0 and len(rs) == n
        bad += 0 if okk else 1
        print("%-5s %s: %d of %d over the bar (spec 0 of %d)" % ("OK" if okk else "DIFF", t, over, len(rs), n))
    print("-- AC4: the harness's own --preview, decisive window (1.648 / 76,432 / 20,018)")
    pv = subprocess.run([sys.executable, "-I", "-B", G.HARNESS_PATH, "--preview"] + paths, capture_output=True, text=True).stdout
    pv = pv[pv.index("R0537's reading, not the decision"):]
    sec = pv[pv.index("--- boot 3: capricorn"):pv.index("--- boot 4: wb13")]
    blk = sec[sec.index("heaviest window by T^4(p99)"):]
    m = re.search(r"t=(\d+), cpl_OFF (\d+), S (\d+), 100/r ([\d.]+)", blk)
    g4 = re.search(r"g4  Ybar\s+\d+ rho\(p99\) [\d.]+\s+\d+ / [\d.]+ \|\s+\d+ / [\d.]+ \|\s+(\d+) / ([\d.]+)", blk)
    pt, pS, pbar, pT, pG = int(m.group(1)), int(m.group(3)), float(m.group(4)), int(g4.group(1)), float(g4.group(2))
    checks = [("preview t", float(pt), float(H["t"]), 0.0), ("preview S (rounded)", float(pS), ev["S"], 0.51), ("preview 100/r (3 decimals)", pbar, ev["bar"], 5.1e-4),
              ("preview T4(max) (rounded)", float(pT), ev["T"], 0.51), ("preview G4(max) (3 decimals)", pG, ev["G"], 5.1e-4),
              ("preview margin 96450 - T (rounded)", float(96450 - pT), be["slack"], 1.01)]
    for nm, w, h, tol in checks:
        line(nm, w, h, tol, "harness --preview")
    print("== parity: %s (%d differences) ==" % ("ALL AGREE" if not bad else "DIFFERENCES", bad))
    return 0 if not bad else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
